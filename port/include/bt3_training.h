#ifndef BT3_TRAINING_H
#define BT3_TRAINING_H

/* Training-mode judgment harness, modeled on Sparking ZERO's Battle Practice
 * (EBattlePracticeAcceptedInputsType / EBattlePracticeJudgmentType /
 * EAutoRecoverSpGaugeAndSkillStockType in the WistfulHopes/SparkingZERO_ModProject
 * Source/SS/Public tree). See docs/systems/training.md for the baseline and the
 * mapping.
 *
 * Compile under port/src with the game-facing soft-float pipeline (like
 * bt3_zcounter2.c / bt3_bombardment.c). It is gated by its own module state, not
 * by the ranked Bt3GameplayRules bit, because training is an offline sandbox and
 * not a negotiated match rule. The per-frame hook points it needs are listed at
 * the bottom of this header. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Primitive inputs the harness accepts. This is the R-item subset of SZ's
 * EBattlePracticeAcceptedInputsType: the inputs that map to mechanics already
 * audited. Each maps to a BT3 button/command edge; the full SZ name, the
 * BtlInput_TestAction condition id and a note live in the table in the .c. */
enum Bt3TrainingInput {
    BT3_TRAIN_NONE   = 0u,
    BT3_TRAIN_GUARD  = 1u << 0,  /* guard press (Circle) */
    BT3_TRAIN_BLAST  = 1u << 1,  /* blast press (Triangle) */
    BT3_TRAIN_DASH   = 1u << 2,  /* dash press (Cross) = short dash */
    BT3_TRAIN_CHARGE = 1u << 3,  /* charge press (L2) */
    BT3_TRAIN_RUSH   = 1u << 4,  /* rush press (Square) */
    BT3_TRAIN_UP     = 1u << 5,
    BT3_TRAIN_DOWN   = 1u << 6,
    BT3_TRAIN_LEFT   = 1u << 7,
    BT3_TRAIN_RIGHT  = 1u << 8,
    BT3_TRAIN_VANISH = 1u << 9,  /* vanishing step: guard press + a direction */
    BT3_TRAIN_SWITCH = 1u << 10, /* member switch (command) */
    BT3_TRAIN_MOVE   = 1u << 11, /* any direction held (NormalMove) */
    BT3_TRAIN_STEP   = 1u << 12, /* dash pressed while a direction is held (Step) */
    BT3_TRAIN_ASCEND = 1u << 13, /* ascend held (Jump / MoveUp) */
    BT3_TRAIN_DESCEND= 1u << 14, /* descend held (MoveDown) */
    BT3_TRAIN_SKILL  = 1u << 15, /* skill: hold CHARGE, press GUARD (command) */
    BT3_TRAIN_ULTIM  = 1u << 16, /* super / ultimate: hold CHARGE, press BLAST (command) */
    BT3_TRAIN_DRAGONDASH = 1u << 17, /* hold CHARGE + dash (command) */
    BT3_TRAIN_SMASH  = 1u << 18, /* rush held (smash attack) */
    BT3_TRAIN_COUNT  = 19
};

/* The nine SZ judgment types, evaluated over state BT3 already has. */
enum Bt3TrainingJudgment {
    BT3_JUDGE_ACTION_PLAYED     = 1u << 0, /* the drill's action fired */
    BT3_JUDGE_ATTACK_HITS       = 1u << 1, /* the drill's attack connected */
    BT3_JUDGE_DAMAGE_RECEIVED   = 1u << 2, /* the player lost health */
    BT3_JUDGE_GUARD_CRASH       = 1u << 3, /* the player's guard broke */
    BT3_JUDGE_ACTION_MOVE       = 1u << 4, /* the player moved */
    BT3_JUDGE_ACTION_AVOID      = 1u << 5, /* the player evaded / vanished */
    BT3_JUDGE_SECTION_CHANGED   = 1u << 6, /* the animation section changed */
    BT3_JUDGE_ACTION_ELAPSED    = 1u << 7  /* the frame counter elapsed */
};

/* What the training opponent does during a drill. The harness drives the
 * opponent's virtual pad directly (any AI-controlled side, see the wiring note
 * at the bottom); it does not rely on the AI's own rule lists or scaling. */
enum Bt3TrainingDummyBehavior {
    BT3_DUMMY_IDLE = 0,
    BT3_DUMMY_ATTACK,
    BT3_DUMMY_GUARD,
    BT3_DUMMY_VANISH
};

/* One drill. The harness is configured for a single drill at a time.
 * target_input 0 = free play: no drill condition (judgments and auto-recover
 * only); the result stays in progress. */
struct Bt3TrainingConfig {
    uint32_t target_input;               /* one BT3_TRAIN_* bit, or 0 for free play */
    uint32_t want_judgments;             /* mask of BT3_JUDGE_* to watch */
    enum Bt3TrainingDummyBehavior dummy; /* dummy behavior */
    int auto_recover;                    /* regenerate blast gauge / stock each frame */
    int time_limit_frames;               /* 0 = no limit */
    int success_window_frames;           /* timing window for timing drills (0 = not a timing drill) */
};

/* Match lifecycle. Call BeginMatch on the simulation thread at a verified
 * training-battle start, after the bootstrap snapshot is restored. EndMatch at
 * match end/abort. Reset on roster reset. Never call after a rollback restore. */
void Bt3Training_BeginMatch(const struct Bt3TrainingConfig *config);
void Bt3Training_EndMatch(void);
void Bt3Training_Reset(void);

/* Gate. Active once a match is begun with a valid config; false during replay. */
int Bt3Training_Active(void);
int Bt3Training_AutoRecoverEnabled(void);
const struct Bt3TrainingConfig *Bt3Training_Config(void);

/* Per-frame tick. Call once per simulation frame for the training battle, on
 * the simulation thread, after input has been fetched and before the fighters'
 * actions are decided. Reads the player's action / frames-in-action / evade;
 * updates judgments and the drill result. player is a fighter pointer (the
 * game's own partial view). The dummy is not read here: its attacks reach the
 * harness through Bt3Training_ObserveIncomingAttack, not by polling. */
void Bt3Training_Tick(void *player);

/* Opponent behaviour driver. When a drill sets a non-idle behaviour
 * (BT3_DUMMY_ATTACK / GUARD / VANISH) and the harness is active, the AI update
 * asks for the driven side's buttons here instead of letting the AI think.
 * Returns 1 and fills buttons (a BTLB_* word) and the stick when the harness
 * drives the side this frame, 0 to leave the AI's own output. Presses are
 * pulsed: the game reads a bit that is newly down as a press, so a held bit
 * would be a hold, not repeated presses. Pure: reads only harness state. */
int Bt3Training_DummyInput(uint32_t *buttons, float *stickX, float *stickY);

/* Observation hooks. The module records the event; Tick folds it into the
 * judgments. Wire each at the named game-source point (see notes at the
 * bottom). All take fighter pointers. */
void Bt3Training_ObserveIncomingAttack(void *dummy); /* dummy began an attack (hit-prep hook) */
void Bt3Training_ObserveHit(void *attacker, void *defender); /* a hit connected */
void Bt3Training_ObserveGuardCrash(void *chr); /* a guard broke */
void Bt3Training_ObserveAvoid(void *chr); /* an evade / vanish succeeded */

/* Result queries for the UI. Result: 0 = in progress, 1 = success, 2 = fail. */
int Bt3Training_Result(void);
uint32_t Bt3Training_JudgmentsRaised(void); /* mask of BT3_JUDGE_* seen this drill */
int Bt3Training_FramesElapsed(void);

/* Pure logic, exported for the standalone test (port/tests/training/test_training.c).
 * These do not touch game memory. */

/* Edge-detect primitive inputs. prev/cur are the BTLB_* button words of the
 * previous and current frame. Returns a mask of BT3_TRAIN_* that newly fired
 * this frame. VANISH fires when GUARD is newly pressed and any direction is
 * held in cur. Pure: no state, no game memory. */
uint32_t Bt3Training_AcceptInput(uint32_t prev_buttons, uint32_t cur_buttons);

/* Accept the command-word inputs. commands is the BTLC_* word of the current
 * frame (chr + 0x944). Returns a mask of BT3_TRAIN_*; currently the member
 * switch (BTLC_SWITCH). Pure: no state, no game memory. */
uint32_t Bt3Training_AcceptCommand(uint32_t commands);

/* Evaluate the drill result. fired = mask of BT3_TRAIN_* accepted this frame;
 * judged = mask of BT3_JUDGE_* raised (reserved: success can later require one);
 * target = config.target_input; window = config.success_window_frames;
 * timing_ok = 1 when a timing input was met inside the window (set by Tick from
 * the incoming-attack record); frames = elapsed frames; time_limit = 0 for no
 * limit. Returns 0 = in progress, 1 = success, 2 = fail. Pure. */
int Bt3Training_EvaluateResult(uint32_t fired, uint32_t judged, uint32_t target,
                               int window, int timing_ok, int frames, int time_limit);

#ifdef __cplusplus
}
#endif

/* --- Where the game wires this in (see docs/systems/training.md) -------------
 * Activation: src/battle/btl_char_mgr.c BtlChar_AllocAll (mode 6 only, not
 *   online) / BtlChar_FreeAll.
 * Bt3Training_Tick: src/battle/battle.c Battle_Update, after
 *   BtlChars_UpdateInput, with BtlChar_Get(Battle_GetHumanSide()).
 * ObserveIncomingAttack / ObserveHit / ObserveAvoid / ObserveGuardCrash:
 *   src/battle/btl_char_hit.c BtlHit_TestHit (where Bt3ZCounter2_BeforeHit already
 *   hooks). GuardCrash = a hit lands through a guard state (BtlColl_IsGuarding).
 * Dummy behavior: src/battle/btl_ai_mgr.c BtlAiMgr_Update, in the per-side loop
 *   over AI-controlled fighters. For any such side the harness drives, the
 *   module's buttons go to its virtual pad and its sense/think/run passes are
 *   skipped (a repeatable drill); not limited to the level -1 dummy. The input
 *   still leaves through BtlAi_SendInput, before the fighter samples input.
 * Auto-recover: Bt3Training_Tick calls BtlMember_AddBlast(player, amount) when
 *   Bt3Training_AutoRecoverEnabled().
 * --------------------------------------------------------------------------- */

#endif