/* End-to-end test of the training harness. A fake fighter-memory fixture -- real
 * memory laid out at the game's own fighter offsets, not a mock of any logic --
 * drives Bt3Training_Tick and asserts the judgments, timings and results fire.
 * This proves the harness (input acceptance, the judgment engine, the drill
 * result) without the full game, which the roadmap's headless-simulation stage
 * has not reached yet. Offsets mirror include/battle/btl_char_action.h,
 * btl_char_member.h and btl_input.h; if those move, this fixture must move too.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/training/test_training_e2e.c -lm -o training_e2e_test \
 *       && ./training_e2e_test
 *
 * Ends with "training e2e OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_training.c"

#include <stdio.h>
#include <string.h>

/* Fighter fixture: a zeroed buffer at the game's fighter layout (0x1600 bytes). */
enum {
    FIX_SIZE = 0x1600,
    F_BUTTONS       = 0x940,               /* BtlInputRecord.buttons (record 0x938 + 0x08) */
    F_ACTION        = 0x948,               /* BtlActState.current */
    F_ACTIONFRAME   = 0x964,               /* frames spent in the current action */
    F_ACTIVEMEMBER  = 0x994,               /* index of the fighting member */
    F_MEMBER0_HEALTH = 0x9A4 + 0x40,       /* member 0: gauge (member+0x40) .health (gauge+0x00) */
    F_EVADE_A       = 0x1068               /* evade level (one of three the module reads) */
};

/* BTLB_* button bits (include/battle/btl_input.h), literal to stay standalone. */
enum {
    B_GUARD = 0x00000001u, B_DASH = 0x00000002u, B_BLAST = 0x00000004u,
    B_RUSH  = 0x00000008u, B_UP = 0x00000010u, B_DOWN = 0x00000020u,
    B_LEFT  = 0x00000040u, B_RIGHT = 0x00000080u, B_CHARGE = 0x00000200u
};

static uint8_t sPlayer[FIX_SIZE];
static uint8_t sDummy[FIX_SIZE];

/* Linker stub for the one external reference Tick makes; counts gauge refills. */
static int sAddBlastCalls;
void BtlMember_AddBlast(void *chr, int32_t amount) { (void)chr; (void)amount; sAddBlastCalls++; }

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static void fclear(void *f) { memset(f, 0, FIX_SIZE); }
static void fput(void *f, int off, uint32_t v) { memcpy((uint8_t *)f + off, &v, 4); }

/* The gate: nothing runs until a valid config begins a match. */
static void test_gate(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);

    Bt3Training_Reset();
    fclear(sPlayer); fput(sPlayer, F_BUTTONS, B_BLAST);
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_Active() == 0);
    CHECK(Bt3Training_Result() == 0);
    CHECK(Bt3Training_JudgmentsRaised() == 0);

    /* A zero target is free play: the match begins and never resolves. */
    Bt3Training_BeginMatch(&cfg);            /* cfg.target_input == 0 */
    CHECK(Bt3Training_Active() == 1);
    Bt3Training_Tick(sPlayer);               /* sPlayer has blast held */
    CHECK(Bt3Training_Result() == 0);
    Bt3Training_EndMatch();

    /* EndMatch deactivates. */
    cfg.target_input = BT3_TRAIN_BLAST;
    Bt3Training_BeginMatch(&cfg);
    CHECK(Bt3Training_Active() == 1);
    Bt3Training_EndMatch();
    CHECK(Bt3Training_Active() == 0);
}

/* A non-timing drill: the target input landing is success. */
static void test_blast_drill(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_BLAST;

    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer); fput(sPlayer, F_BUTTONS, B_BLAST);
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_Result() == 1);

    /* A different input leaves the drill in progress. */
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer); fput(sPlayer, F_BUTTONS, B_GUARD);
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_Result() == 0);
}

/* DamageReceived: the player's member health falls between frames. */
static void test_damage_received(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_BLAST;

    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    fput(sPlayer, F_MEMBER0_HEALTH, 10000);
    Bt3Training_Tick(sPlayer);                 /* records prev health */
    CHECK((Bt3Training_JudgmentsRaised() & BT3_JUDGE_DAMAGE_RECEIVED) == 0);
    fput(sPlayer, F_MEMBER0_HEALTH, 5000);
    Bt3Training_Tick(sPlayer);                 /* health fell */
    CHECK(Bt3Training_JudgmentsRaised() & BT3_JUDGE_DAMAGE_RECEIVED);
}

/* A timing drill (the Z-Counter shape): guarding inside the window of the
 * dummy's attack succeeds; guarding outside it fails. */
static void test_timing_drill(void) {
    struct Bt3TrainingConfig cfg;
    int i;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_GUARD;
    cfg.success_window_frames = 8;

    /* Inside the window. */
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    Bt3Training_ObserveIncomingAttack(sDummy);         /* dummy's attack begins (frame 0) */
    fput(sPlayer, F_BUTTONS, B_GUARD);
    Bt3Training_Tick(sPlayer);                 /* frame 1: delta 1 <= 8 */
    CHECK(Bt3Training_Result() == 1);

    /* Outside the window: guard only after the window has passed. */
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    Bt3Training_ObserveIncomingAttack(sDummy);         /* frame 0 */
    for (i = 0; i < 10; i++) Bt3Training_Tick(sPlayer);  /* frames 1..10, no input */
    fput(sPlayer, F_BUTTONS, B_GUARD);
    Bt3Training_Tick(sPlayer);                 /* frame 11: delta 11 > 8 */
    CHECK(Bt3Training_Result() == 2);
}

/* The observation hooks fold into judgments on the next tick. */
static void test_observations(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_BLAST;

    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    Bt3Training_ObserveGuardCrash(sPlayer);
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_JudgmentsRaised() & BT3_JUDGE_GUARD_CRASH);

    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    Bt3Training_ObserveAvoid(sPlayer);
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_JudgmentsRaised() & BT3_JUDGE_ACTION_AVOID);

    /* An active evade flag also raises ActionAvoid. */
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer); fput(sPlayer, F_EVADE_A, 1);
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_JudgmentsRaised() & BT3_JUDGE_ACTION_AVOID);
}

/* ActionPlayed / ActionElapsedTime come from the fighter's action state. */
static void test_action_judgments(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_BLAST;

    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    fput(sPlayer, F_ACTION, 0x38);       /* a guard action is current */
    fput(sPlayer, F_ACTIONFRAME, 5);     /* five frames spent in it */
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_JudgmentsRaised() & BT3_JUDGE_ACTION_PLAYED);
    CHECK(Bt3Training_JudgmentsRaised() & BT3_JUDGE_ACTION_ELAPSED);
}

/* Auto-recover refills the blast gauge once per tick while enabled. */
static void test_auto_recover(void) {
    struct Bt3TrainingConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = BT3_TRAIN_BLAST;
    cfg.auto_recover = 1;

    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    CHECK(Bt3Training_AutoRecoverEnabled() == 1);
    sAddBlastCalls = 0;
    Bt3Training_Tick(sPlayer);
    CHECK(sAddBlastCalls == 1);

    /* Disabled: no refill. */
    cfg.auto_recover = 0;
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    CHECK(Bt3Training_AutoRecoverEnabled() == 0);
    sAddBlastCalls = 0;
    Bt3Training_Tick(sPlayer);
    CHECK(sAddBlastCalls == 0);
}

/* The dummy behaviour driver: what the harness asks the dummy's pad to do. */
static void test_dummy_input(void) {
    struct Bt3TrainingConfig cfg;
    uint32_t b;
    float x, y;

    memset(&cfg, 0, sizeof cfg);
    cfg.target_input = 0;

    /* Idle (the default): the AI's own pad is used. */
    cfg.dummy = BT3_DUMMY_IDLE;
    Bt3Training_BeginMatch(&cfg);
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 0);

    /* Inactive: not driven. */
    Bt3Training_EndMatch();
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 0);

    /* Attack: a rush press on frame 0, none on frame 1 (a press, not a hold). */
    cfg.dummy = BT3_DUMMY_ATTACK;
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 1 && b == 0x8u); /* RUSH */
    Bt3Training_Tick(sPlayer);                            /* frame 0 -> 1 */
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 1 && b == 0u);

    /* Guard: held every frame. */
    cfg.dummy = BT3_DUMMY_GUARD;
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 1 && b == 0x1u); /* GUARD */
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 1 && b == 0x1u);

    /* Vanish: guard + left on frame 0, left held after (guard press + direction). */
    cfg.dummy = BT3_DUMMY_VANISH;
    Bt3Training_BeginMatch(&cfg);
    fclear(sPlayer);
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 1 && b == (0x1u | 0x40u));
    Bt3Training_Tick(sPlayer);
    CHECK(Bt3Training_DummyInput(&b, &x, &y) == 1 && b == 0x40u);
}

int main(void) {
    test_gate();
    test_blast_drill();
    test_damage_received();
    test_timing_drill();
    test_observations();
    test_action_judgments();
    test_auto_recover();
    test_dummy_input();
    if (sFailed) { fprintf(stderr, "training e2e FAILED\n"); return 1; }
    printf("training e2e OK\n");
    return 0;
}