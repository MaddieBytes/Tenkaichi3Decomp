/* Per-mechanic judgment tests: each accepted input drives its drill to a result,
 * and each implemented judgment is raised by the mechanic that produces it. A
 * fake fighter-memory fixture (real memory at the game's offsets) stands in for
 * the fighter, driving the real Bt3Training_Tick / observation hooks.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/training/test_training_judgments.c -lm \
 *       -o training_judgments_test && ./training_judgments_test
 *
 * Ends with "training judgments OK"; a failed check prints it and exits with 1.
 * Complements test_training_e2e.c (scenarios); this one is per mechanic. */
#include "../../src/bt3_training.c"

#include <stdio.h>
#include <string.h>

/* Fighter fixture (real offsets; see include/battle/btl_char_action.h, btl_char_member.h, btl_input.h). */
enum {
    FIX_SIZE         = 0x1600,
    F_BUTTONS        = 0x940,
    F_ACTION         = 0x948,
    F_ACTIONFRAME    = 0x964,
    F_MEMBER0_HEALTH = 0x9A4 + 0x40,
    F_EVADE_A        = 0x1068
};
/* BTLB_* button bits. */
enum {
    B_GUARD = 0x001u, B_DASH = 0x002u, B_BLAST = 0x004u, B_RUSH = 0x008u,
    B_UP = 0x010u, B_DOWN = 0x020u, B_LEFT = 0x040u, B_RIGHT = 0x080u, B_CHARGE = 0x200u
};

static uint8_t sPlayer[FIX_SIZE];
static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

/* Linker stub: Tick calls this when auto-recover is on; never in these tests. */
void BtlMember_AddBlast(void *chr, int32_t amount) { (void)chr; (void)amount; }

static void fclear(void) { memset(sPlayer, 0, FIX_SIZE); }
static void fput(int off, uint32_t v) { memcpy(sPlayer + off, &v, 4); }
static void tick(uint32_t buttons) { fput(F_BUTTONS, buttons); Bt3Training_Tick(sPlayer); }

/* --- acceptance: each wired input drives its drill to success ----------------- */
struct AcceptCase {
    const char *name;
    uint32_t target; /* the drill's target input */
    uint32_t prev;   /* last frame's button word */
    uint32_t cur;    /* this frame's button word */
};
/* SWITCH is not here: AcceptInput does not produce it (input not verified yet). */
static const struct AcceptCase kAccept[] = {
    { "guard",  BT3_TRAIN_GUARD,  0, B_GUARD },
    { "blast",  BT3_TRAIN_BLAST,  0, B_BLAST },
    { "dash",   BT3_TRAIN_DASH,   0, B_DASH },
    { "charge", BT3_TRAIN_CHARGE, 0, B_CHARGE },
    { "rush",   BT3_TRAIN_RUSH,   0, B_RUSH },
    { "up",     BT3_TRAIN_UP,     0, B_UP },
    { "down",   BT3_TRAIN_DOWN,   0, B_DOWN },
    { "left",   BT3_TRAIN_LEFT,   0, B_LEFT },
    { "right",  BT3_TRAIN_RIGHT,  0, B_RIGHT },
    { "vanish", BT3_TRAIN_VANISH, B_LEFT, B_LEFT | B_GUARD }, /* guard pressed while a direction is held */
};

static void test_acceptance(void) {
    size_t i;

    for (i = 0; i < sizeof kAccept / sizeof kAccept[0]; i++) {
        struct Bt3TrainingConfig cfg;
        memset(&cfg, 0, sizeof cfg);
        cfg.target_input = kAccept[i].target;
        Bt3Training_BeginMatch(&cfg);
        fclear();
        tick(kAccept[i].prev); /* establishes the previous word */
        tick(kAccept[i].cur);  /* the edge this mechanic needs */
        if (Bt3Training_Result() != 1) {
            fprintf(stderr, "FAILED acceptance: %s did not complete its drill\n", kAccept[i].name);
            sFailed = 1;
        }
    }
}

/* A different input does not complete a drill. */
static void test_acceptance_negative(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_BLAST;
    Bt3Training_BeginMatch(&cfg);
    fclear();
    tick(0);
    tick(B_GUARD); /* guard is not the blast drill's input */
    CHECK(Bt3Training_Result() == 0);
}

/* --- judgments: each implemented judgment is raised by its mechanic ------------ */
enum Trigger {
    TR_HIT, TR_GUARD_CRASH, TR_AVOID_OBS, TR_EVADE_FLAG,
    TR_ACTION, TR_ACTION_FRAME, TR_DAMAGE, TR_MOVE
};
struct JudgeCase {
    const char *name;
    uint32_t judge;
    enum Trigger trigger;
};
static const struct JudgeCase kJudge[] = {
    { "attack_hits (hit lands)",     BT3_JUDGE_ATTACK_HITS,    TR_HIT },
    { "guard_crash (guard broken)",  BT3_JUDGE_GUARD_CRASH,    TR_GUARD_CRASH },
    { "action_avoid (avoid hook)",   BT3_JUDGE_ACTION_AVOID,   TR_AVOID_OBS },
    { "action_avoid (evade flag)",   BT3_JUDGE_ACTION_AVOID,   TR_EVADE_FLAG },
    { "action_played (action id)",   BT3_JUDGE_ACTION_PLAYED,  TR_ACTION },
    { "action_elapsed (frames)",     BT3_JUDGE_ACTION_ELAPSED, TR_ACTION_FRAME },
    { "damage_received (health)",    BT3_JUDGE_DAMAGE_RECEIVED, TR_DAMAGE },
    { "action_move (direction)",     BT3_JUDGE_ACTION_MOVE,    TR_MOVE },
};

static void test_judgments(void) {
    size_t i;

    for (i = 0; i < sizeof kJudge / sizeof kJudge[0]; i++) {
        struct Bt3TrainingConfig cfg;
        memset(&cfg, 0, sizeof cfg);
        cfg.target_input = 0; /* free play: any judgment may be raised */
        Bt3Training_BeginMatch(&cfg);
        fclear();
        switch (kJudge[i].trigger) {
        case TR_HIT:          Bt3Training_ObserveHit(sPlayer, sPlayer); break;
        case TR_GUARD_CRASH:  Bt3Training_ObserveGuardCrash(sPlayer); break;
        case TR_AVOID_OBS:    Bt3Training_ObserveAvoid(sPlayer); break;
        case TR_EVADE_FLAG:   fput(F_EVADE_A, 1); break;
        case TR_ACTION:       fput(F_ACTION, 0x38); break;
        case TR_ACTION_FRAME: fput(F_ACTIONFRAME, 5); break;
        case TR_MOVE:         fput(F_BUTTONS, B_UP); break;
        case TR_DAMAGE:       fput(F_MEMBER0_HEALTH, 10000); break;
        }
        if (kJudge[i].trigger == TR_DAMAGE) {
            Bt3Training_Tick(sPlayer);            /* records health */
            fput(F_MEMBER0_HEALTH, 5000);         /* the hit */
            Bt3Training_Tick(sPlayer);
        } else {
            Bt3Training_Tick(sPlayer);
        }
        if (!(Bt3Training_JudgmentsRaised() & kJudge[i].judge)) {
            fprintf(stderr, "FAILED judgment: %s not raised\n", kJudge[i].name);
            sFailed = 1;
        }
    }
}

int main(void) {
    test_acceptance();
    test_acceptance_negative();
    test_judgments();
    if (sFailed) { fprintf(stderr, "training judgments FAILED\n"); return 1; }
    printf("training judgments OK\n");
    return 0;
}