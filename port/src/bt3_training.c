/* Training-mode judgment harness for BT3, modeled on Sparking ZERO's Battle
 * Practice. See docs/systems/training.md for the baseline and the SZ->BT3
 * mapping, and port/include/bt3_training.h for the API and the hook points the
 * integration must wire.
 *
 * Keep this file in the port's game-source compile/lowering pipeline. Do not
 * compile it as a host-ABI plugin. The pure functions (Bt3Training_AcceptInput,
 * Bt3Training_EvaluateResult) touch no game memory and are exercised by
 * port/tests/training/test_training.c; the rest reads the fighter's own fields
 * at their PS2 offsets, the way bt3_zcounter2.c does. */
#include <stdint.h>
#include <string.h>
#include "bt3_training.h"

/* The game's per-frame input record sits at chr+0x938 (include/battle/btl_input.h:
 * 16 bytes: tag[4], player, unk5, stickX, stickY, buttons u32 at +0x08, commands
 * u32 at +0x0C). The action block is at chr+0x948 ({current, request, prev,
 * queue[4]}); chr+0x964 counts frames in the action. Evade levels are at
 * +0x1068 / +0xE00 / +0xE04 (bt3_zcounter2.c reads the same three). The active
 * member index is at chr+0x994; each team member is at chr+0x9A4 + n*0xA4 with
 * its health at +0x00 (include/battle/btl_char_member.h). */
enum {
    OFF_INPUT_BUTTONS = 0x940,
    OFF_INPUT_COMMANDS = 0x944, /* BtlInputRecord.commands (record 0x938 + 0x0C) */
    OFF_ACTION        = 0x948,
    OFF_FRAMES_IN_ACT = 0x964,
    OFF_ACTIVE_MEMBER = 0x994,
    OFF_MEMBERS       = 0x9A4,
    OFF_MEMBER_HEALTH = 0x40,  /* BtlMember.gauge (member+0x40) .health (gauge+0x00) */
    OFF_EVADE_A       = 0x1068,
    OFF_EVADE_B       = 0xE00,
    OFF_EVADE_C       = 0xE04,
    OFF_ANIM          = 0x974, /* fighter animation id (BtlAnim_GetId) */
    MEMBER_SLOTS      = 5      /* BTL_MEMBER_SLOTS, include/battle/btl_char_member.h:12 */
};

/* Gauges (include/battle/btl_char_member.h): one blast stock is 100000, one
 * health bar is 10000. Auto-recover refills a fraction of a stock per frame. */
enum { BT3_BLAST_STOCK = 100000, BT3_RECOVER_PER_FRAME = 2000 };

/* The R-item subset of SZ's EBattlePracticeAcceptedInputsType. sz_name is the
 * enum member; cond is the BtlInput_TestAction id from include/battle/btl_char_ctl.h
 * (-1 when the mapping is not yet verified); the note says what is left to wire.
 * This table is reference data for the drill UI and the hook wiring; the pure
 * acceptance path works off button edges, not condition ids. */
struct Bt3TrainingInputDef {
    const char *sz_name;
    uint32_t primitive;
    int cond;
    const char *note;
};
static const struct Bt3TrainingInputDef kInputTable[] = {
    { "NormalMove",     BT3_TRAIN_MOVE,   -1, "any direction held (stick / d-pad; conditions 4, 5)" },
    { "Step",           BT3_TRAIN_STEP,   25, "dash press + direction (conditions 25..28) -> steps 0x1B..0x1E" },
    { "Jump",           BT3_TRAIN_ASCEND, 8,  "P ASCEND (conditions 8, 9)" },
    { "MoveUp",         BT3_TRAIN_ASCEND, -1, "H ASCEND" },
    { "MoveDown",       BT3_TRAIN_DESCEND,-1, "H DESCEND" },
    { "RushAttack",     BT3_TRAIN_RUSH,   79, "P RUSH" },
    { "SmashAttack",    BT3_TRAIN_RUSH,   -1, "rush held / smash; verify the hold timing" },
    { "RushKidan",      BT3_TRAIN_BLAST,  80, "P BLAST (ki blast projectile)" },
    { "SmashKidan",     BT3_TRAIN_BLAST,  -1, "held BLAST (smash ki blast); verify" },
    { "Throw",          BT3_TRAIN_NONE,   -1, "verify BT3 throw input" },
    { "RushInAttack",   BT3_TRAIN_NONE,   -1, "rush-in variant; verify" },
    { "Skill",          BT3_TRAIN_SKILL,  113, "H CHARGE + P GUARD (conditions 113, 114) -> Blast 1" },
    { "UltimateBlast",  BT3_TRAIN_ULTIM,  108, "H CHARGE + P BLAST (conditions 108..110); the direction picks the slot" },
    { "Guard",          BT3_TRAIN_GUARD,  33, "C-P GUARD_H; action 0x38 guard" },
    { "GuardUp",        BT3_TRAIN_GUARD,  36, "C-H GUARD_H and H UP; guard up" },
    { "GuardDown",      BT3_TRAIN_GUARD,  37, "C-H GUARD_H and H DOWN; guard down" },
    { "Charge",         BT3_TRAIN_CHARGE, 19, "H CHARGE; action 0x37 ki charge" },
    { "Blast",          BT3_TRAIN_BLAST,  80, "P BLAST; ki blast 0xAE..0xB3" },
    { "ShortDash",      BT3_TRAIN_DASH,   7,  "!H CHARGE and P DASH; dash" },
    { "StepInSway",     BT3_TRAIN_NONE,   25, "step inputs 25..28 -> 0x1B..0x1E; needs dir+timing" },
    { "VanishingAttack",BT3_TRAIN_VANISH, 29, "guard press + dir -> vanishing step 0x20..0x23" },
    { "VanishingAssault",BT3_TRAIN_VANISH,29, "vanishing step into an attack" },
    { "SuperCounter",   BT3_TRAIN_GUARD,  33, "timed guard during an attack; window in config" },
    { "ZCounter",       BT3_TRAIN_GUARD,  33, "timed guard; the ported Z-Counter family (R-02..R-04)" },
    { "FastAvoidance",  BT3_TRAIN_NONE,   -1, "evade levels + flags 0x56/0x57; verify input" },
    { "RevengeCounter", BT3_TRAIN_NONE,   -1, "verify BT3 input" },
    { "Repel",          BT3_TRAIN_NONE,   -1, "verify BT3 input" },
    { "ThrowEscape",    BT3_TRAIN_NONE,   -1, "verify BT3 input" },
    { "Change",         BT3_TRAIN_SWITCH, -1, "member switch: the BTLC_SWITCH command (rush + held direction)" },
    { "Transform",      BT3_TRAIN_NONE,   -1, "verify BT3 input" },
    { "DragonDash",     BT3_TRAIN_DRAGONDASH, 20, "hold CHARGE + dash (conditions 20, 21 = DASH_CHARGE)" },
    { "ZBurstDash",     BT3_TRAIN_NONE,   92, "double dash + charge (condition 92 DASH_TAP2); verify" },
    { "Soar",           BT3_TRAIN_ASCEND, -1, "flight up (H ASCEND)" },
    { "Swoop",          BT3_TRAIN_DESCEND,-1, "flight down (H DESCEND)" },
    { "SmashPassive",   BT3_TRAIN_NONE,   -1, "SZ passive; no input" },
    { "WallPassive",    BT3_TRAIN_NONE,   -1, "SZ passive; no input" },
    { "DragonDashPassive", BT3_TRAIN_NONE,-1, "SZ passive; no input" },
    { "MoveStandup",    BT3_TRAIN_NONE,   -1, "get up from down; verify BT3 recovery" },
    { "RushFLK",        BT3_TRAIN_NONE,   -1, "rush variant (Flying Kicks); character-specific" },
    { "RushSCN",        BT3_TRAIN_NONE,   -1, "rush variant; character-specific" },
    { "RushHFN",        BT3_TRAIN_NONE,   -1, "rush variant; character-specific" },
    { "RushRHNR",       BT3_TRAIN_NONE,   -1, "rush variant; character-specific" },
    { "RushLFN",        BT3_TRAIN_NONE,   -1, "rush variant; character-specific" },
    { "RushGSN",        BT3_TRAIN_NONE,   -1, "rush variant; character-specific" },
    { "PowerSmash",     BT3_TRAIN_SMASH,  -1, "hold rush; verify the charge timing" },
    { "JustSmash",      BT3_TRAIN_NONE,   -1, "timed smash; verify" },
    { "FullPowerSmash", BT3_TRAIN_SMASH,  -1, "fully charged smash; verify" },
    { "DragonDashAttack", BT3_TRAIN_NONE, -1, "attack during dragon dash; verify" },
    { "DragonHoming",   BT3_TRAIN_NONE,   -1, "chase follow-up; verify" },
    { "DragonSmash",    BT3_TRAIN_NONE,   -1, "follow-up; verify" },
    { "BurstSmash",     BT3_TRAIN_NONE,   -1, "follow-up; verify" },
    { "LightningAttack",BT3_TRAIN_NONE,   -1, "follow-up (Circle); verify" },
    { "ChaseChange",    BT3_TRAIN_NONE,   -1, "change target in a chase; verify" },
    { "Ascertain",      BT3_TRAIN_NONE,   -1, "Perception (new mechanic; battle logic)" },
    { "SuperAscertain", BT3_TRAIN_NONE,   -1, "Super Perception (new mechanic; battle logic)" },
    { "SparkingRush",   BT3_TRAIN_NONE,   -1, "Sparking-only rush; unlock" },
    { "HyperSmash",     BT3_TRAIN_NONE,   -1, "Sparking smash; unlock" },
    { "HighSpeedMove",  BT3_TRAIN_NONE,   -1, "Sparking movement; unlock" },
    { "SuperHighSpeedMove", BT3_TRAIN_NONE,-1, "Sparking movement; unlock" },
    { "BlastCombo",     BT3_TRAIN_NONE,   -1, "Sparking blast string; unlock" },
    { "SparkingCombo",  BT3_TRAIN_NONE,   -1, "Sparking-only combo; unlock" },
    { "BurstMeteor",    BT3_TRAIN_NONE,   -1, "Triangle+Square after Z-burst; verify" },
    { "DashAttack",     BT3_TRAIN_NONE,   -1, "dash attack (BT3 0x47..0x6F?); verify" },
    { "DashRising",     BT3_TRAIN_NONE,   -1, "dash attack variant; verify" },
    { "DashBlow",       BT3_TRAIN_NONE,   -1, "dash attack variant; verify" },
    { "DownThrow",      BT3_TRAIN_NONE,   -1, "ground throw; verify" },
    { "ParrySmash",     BT3_TRAIN_NONE,   -1, "smash parry; verify" }
};

static struct {
    uint32_t magic;
    uint32_t active;
    struct Bt3TrainingConfig config;
    uint32_t prev_buttons;   /* last frame's BTLB_* word, for edge detection */
    uint32_t judgments;      /* mask of BT3_JUDGE_* raised this drill */
    uint32_t fired_latched;  /* target input accepted (latched) */
    int frames;              /* elapsed frames this drill */
    int result;              /* 0 in progress, 1 success, 2 fail (latched) */
    int prev_health;         /* player health last frame, for DamageReceived */
    int incoming_frame;      /* frame the dummy's last attack began, -1 none */
    int timing_ok;           /* a timing input landed inside the window */
    int avoid_pending;       /* an Avoid observation is waiting to be folded in */
    int hit_pending;         /* a Hit observation is waiting to be folded in */
    int guard_crash_pending; /* a GuardCrash observation is waiting to be folded in */
    int prev_anim;           /* last frame's animation id, for SectionChanged */
} state;

static uint32_t read_u32(const void *p, size_t o) {
    uint32_t v;
    memcpy(&v, (const uint8_t *)p + o, sizeof v);
    return v;
}
static int32_t read_s32(const void *p, size_t o) { return (int32_t)read_u32(p, o); }

/* The active member's health for a fighter, via its active member index. The
 * member entry is at fighter+0x9A4 + n*0xA4 and its gauge at entry+0x40, with
 * health at gauge+0x00 (include/battle/btl_char_member.h). Returns 0 when the
 * fighter or member slot is unusable. */
static int member_health(const void *fighter) {
    int active, base;
    if (!fighter) return 0;
    active = read_s32(fighter, OFF_ACTIVE_MEMBER);
    if (active < 0 || active >= MEMBER_SLOTS) return 0;
    base = OFF_MEMBERS + active * 0xA4;
    return read_s32(fighter, (size_t)base + OFF_MEMBER_HEALTH);
}

/* True when the fighter is evading / vanished right now. */
static int is_evasion_active(const void *fighter) {
    if (!fighter) return 0;
    if (read_s32(fighter, OFF_EVADE_A) > 0) return 1;
    if (read_s32(fighter, OFF_EVADE_B) > 0 || read_s32(fighter, OFF_EVADE_C) > 0) return 1;
    return 0;
}

/* --- Pure logic (exported for the standalone test) -------------------------- */

uint32_t Bt3Training_AcceptInput(uint32_t prev_buttons, uint32_t cur_buttons) {
    uint32_t fired = BT3_TRAIN_NONE;
    uint32_t press = cur_buttons & ~prev_buttons; /* newly down this frame */

    if (press & 0x00000001u) fired |= BT3_TRAIN_GUARD;   /* BTLB_GUARD */
    if (press & 0x00000004u) fired |= BT3_TRAIN_BLAST;   /* BTLB_BLAST */
    if (press & 0x00000002u) fired |= BT3_TRAIN_DASH;    /* BTLB_DASH */
    if (press & 0x00000200u) fired |= BT3_TRAIN_CHARGE;  /* BTLB_CHARGE */
    if (press & 0x00000008u) fired |= BT3_TRAIN_RUSH;    /* BTLB_RUSH */
    if (cur_buttons & 0x00000010u) fired |= BT3_TRAIN_UP;    /* BTLB_UP held */
    if (cur_buttons & 0x00000020u) fired |= BT3_TRAIN_DOWN;  /* BTLB_DOWN held */
    if (cur_buttons & 0x00000040u) fired |= BT3_TRAIN_LEFT;  /* BTLB_LEFT held */
    if (cur_buttons & 0x00000080u) fired |= BT3_TRAIN_RIGHT; /* BTLB_RIGHT held */
    /* A vanishing step is a guard press with a direction held this frame. */
    if ((fired & BT3_TRAIN_GUARD) &&
        (cur_buttons & 0x000000F0u)) fired |= BT3_TRAIN_VANISH;
    /* Held movement/shoulders (conditions read from the button word). */
    if (cur_buttons & 0x000000F0u) fired |= BT3_TRAIN_MOVE;    /* any direction held (NormalMove) */
    if (cur_buttons & 0x00000008u) fired |= BT3_TRAIN_SMASH;   /* BTLB_RUSH held (smash) */
    if (cur_buttons & 0x00000800u) fired |= BT3_TRAIN_ASCEND;  /* BTLB_ASCEND held */
    if (cur_buttons & 0x00001000u) fired |= BT3_TRAIN_DESCEND; /* BTLB_DESCEND held */
    /* Step: dash pressed while a direction is held (ShortDash is the dash press alone). */
    if ((press & 0x00000002u) && (cur_buttons & 0x000000F0u)) fired |= BT3_TRAIN_STEP;
    return fired;
}

uint32_t Bt3Training_AcceptCommand(uint32_t commands) {
    uint32_t fired = BT3_TRAIN_NONE;

    /* A member switch is a command, not a button: rush + the held direction the game's prompt asks
       for, built into BTLC_SWITCH (include/battle/btl_input.h; BtlInput_TestSwitch). */
    if (commands & 0x00001000u) fired |= BT3_TRAIN_SWITCH; /* BTLC_SWITCH */
    /* Skill: hold CHARGE, press GUARD (conditions 113, 114 = CHARGE_GUARD / _U). */
    if (commands & (0x00004000u | 0x00008000u)) fired |= BT3_TRAIN_SKILL;
    /* Super / ultimate: hold CHARGE, press BLAST (conditions 108..110 = CHARGE_BLAST / _U / _D). */
    if (commands & (0x00000200u | 0x00000400u | 0x00000800u)) fired |= BT3_TRAIN_ULTIM;
    /* Dragon dash: hold CHARGE and dash (BTLC_DASH_CHARGE_P 0x2 / DASH_CHARGE_H 0x8; conditions 20, 21). */
    if (commands & 0x0000000Au) fired |= BT3_TRAIN_DRAGONDASH;
    return fired;
}

int Bt3Training_EvaluateResult(uint32_t fired, uint32_t judged, uint32_t target,
                               int window, int timing_ok, int frames, int time_limit) {
    (void)judged; /* reserved: success can later require a specific judgment */
    if (target == 0) return 0; /* free play: no drill condition, never resolves */
    if (fired & target) {
        if (window > 0) return timing_ok ? 1 : 2; /* timing drill: in or out */
        return 1;                                 /* non-timing: accepted = success */
    }
    if (time_limit > 0 && frames > time_limit) return 2;
    return 0;
}

/* --- Lifecycle and gate ----------------------------------------------------- */

void Bt3Training_Reset(void) {
    memset(&state, 0, sizeof state);
    state.magic = 0x54524e01; /* 'TRN\x01' */
    state.incoming_frame = -1;
}

void Bt3Training_BeginMatch(const struct Bt3TrainingConfig *config) {
    Bt3Training_Reset();
    if (!config || config->target_input >= (1u << BT3_TRAIN_COUNT)) return;
    state.config = *config;
    state.active = 1;
}

void Bt3Training_EndMatch(void) {
    Bt3Training_Reset();
}

int Bt3Training_Active(void) {
    return state.magic == 0x54524e01 && state.active != 0;
}

int Bt3Training_AutoRecoverEnabled(void) {
    return Bt3Training_Active() && state.config.auto_recover != 0;
}

const struct Bt3TrainingConfig *Bt3Training_Config(void) {
    return Bt3Training_Active() ? &state.config : 0;
}

int Bt3Training_Result(void) { return state.result; }
uint32_t Bt3Training_JudgmentsRaised(void) { return state.judgments; }
int Bt3Training_FramesElapsed(void) { return state.frames; }

/* --- Dummy behaviour driver ------------------------------------------------- */

/* BTLB_* bits the driver presses (include/battle/btl_input.h). */
enum {
    DRV_GUARD = 0x00000001u, /* BTLB_GUARD */
    DRV_RUSH  = 0x00000008u, /* BTLB_RUSH */
    DRV_LEFT  = 0x00000040u  /* BTLB_LEFT */
};

int Bt3Training_DummyInput(uint32_t *buttons, float *stickX, float *stickY) {
    uint32_t b = 0;

    if (!Bt3Training_Active()) return 0;
    switch (state.config.dummy) {
    case BT3_DUMMY_ATTACK:
        /* A rush attack: a fresh press every 4th frame, not a held button. */
        if ((state.frames & 3) == 0) b = DRV_RUSH;
        break;
    case BT3_DUMMY_GUARD:
        b = DRV_GUARD; /* guard is a hold */
        break;
    case BT3_DUMMY_VANISH:
        /* A vanishing step: guard pressed while left is held, pulsed every 8th frame. */
        b = ((state.frames & 7) == 0) ? (DRV_GUARD | DRV_LEFT) : DRV_LEFT;
        break;
    default:
        return 0; /* BT3_DUMMY_IDLE (or free play): leave the AI's own pad */
    }
    if (buttons) *buttons = b;
    if (stickX) *stickX = 0.0f;
    if (stickY) *stickY = 0.0f;
    return 1;
}

/* --- Observation hooks ------------------------------------------------------ */

void Bt3Training_ObserveIncomingAttack(void *dummy) {
    if (!Bt3Training_Active()) return;
    state.incoming_frame = state.frames;
    state.timing_ok = 0;
}

void Bt3Training_ObserveHit(void *attacker, void *defender) {
    if (!Bt3Training_Active()) return;
    (void)attacker; (void)defender;
    state.hit_pending = 1;
}

void Bt3Training_ObserveGuardCrash(void *chr) {
    if (!Bt3Training_Active()) return;
    (void)chr;
    state.guard_crash_pending = 1;
}

void Bt3Training_ObserveAvoid(void *chr) {
    if (!Bt3Training_Active()) return;
    (void)chr;
    state.avoid_pending = 1;
}

/* Auto-recover is wired here so the gauge call lives in one place. */
extern void BtlMember_AddBlast(void *chr, int32_t amount);

/* --- Per-frame tick --------------------------------------------------------- */

void Bt3Training_Tick(void *player) {
    uint32_t buttons, fired, target_fired;
    int health, timing_ok, result;

    if (!Bt3Training_Active()) return;

    /* Input acceptance: edge-detect the player's buttons against last frame, then add the
       command-word inputs (a member switch is a command, not a button). */
    buttons = player ? read_u32(player, OFF_INPUT_BUTTONS) : 0u;
    fired = Bt3Training_AcceptInput(state.prev_buttons, buttons);
    if (player) fired |= Bt3Training_AcceptCommand(read_u32(player, OFF_INPUT_COMMANDS));
    state.prev_buttons = buttons;

    state.frames++;

    /* Fold observations into judgments. */
    if (fired & (BT3_TRAIN_UP | BT3_TRAIN_DOWN | BT3_TRAIN_LEFT | BT3_TRAIN_RIGHT))
        state.judgments |= BT3_JUDGE_ACTION_MOVE;
    if (state.hit_pending) { state.judgments |= BT3_JUDGE_ATTACK_HITS; state.hit_pending = 0; }
    if (state.guard_crash_pending) { state.judgments |= BT3_JUDGE_GUARD_CRASH; state.guard_crash_pending = 0; }
    if (state.avoid_pending || (player && is_evasion_active(player))) {
        state.judgments |= BT3_JUDGE_ACTION_AVOID;
        state.avoid_pending = 0;
    }
    if (player && read_s32(player, OFF_FRAMES_IN_ACT) > 0)
        state.judgments |= BT3_JUDGE_ACTION_ELAPSED;
    if (player && read_s32(player, OFF_ACTION) != 0)
        state.judgments |= BT3_JUDGE_ACTION_PLAYED;
    if (player) {
        int anim = read_s32(player, OFF_ANIM);

        if (state.prev_anim != 0 && anim != state.prev_anim)
            state.judgments |= BT3_JUDGE_SECTION_CHANGED;
        state.prev_anim = anim;
    }

    /* DamageReceived: health fell since last frame. */
    health = member_health(player);
    if (state.prev_health != 0 && health < state.prev_health)
        state.judgments |= BT3_JUDGE_DAMAGE_RECEIVED;
    if (health != 0) state.prev_health = health;

    /* Timing: did the target land inside the window of the dummy's last attack? */
    timing_ok = 0;
    if (state.config.success_window_frames > 0 && state.incoming_frame >= 0 &&
        (fired & state.config.target_input)) {
        int delta = state.frames - state.incoming_frame;
        if (delta >= 0 && delta <= state.config.success_window_frames) timing_ok = 1;
    }

    /* Latch the first non-zero result. */
    if (state.result == 0) {
        target_fired = (fired & state.config.target_input) != 0;
        if (target_fired) state.fired_latched = 1;
        result = Bt3Training_EvaluateResult(fired, state.judgments, state.config.target_input,
                                            state.config.success_window_frames, timing_ok,
                                            state.frames, state.config.time_limit_frames);
        if (result != 0) state.result = result;
    }

    /* Auto-recover: refill a little blast gauge so drills do not stall. */
    if (Bt3Training_AutoRecoverEnabled() && player)
        BtlMember_AddBlast(player, BT3_RECOVER_PER_FRAME);
}