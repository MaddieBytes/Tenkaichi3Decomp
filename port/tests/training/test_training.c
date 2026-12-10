/* Standalone test of the training harness's pure logic, without the game. It
 * includes the module source (like port/tests/mods/test_mods.c does) and checks
 * input edge-detection and drill-result evaluation. Tick is not exercised here
 * (it reads fighter memory); the module's one external reference,
 * BtlMember_AddBlast, is stubbed below so the object links.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       port/tests/training/test_training.c -lm -o training_test && ./training_test
 *
 * Ends with "training OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_training.c"

#include <stdio.h>
#include <stdlib.h>

/* BTLB_* button bits, mirroring include/battle/btl_input.h (kept literal here so
 * the test stays standalone). */
enum {
    T_GUARD = 0x00000001u,
    T_DASH  = 0x00000002u,
    T_BLAST = 0x00000004u,
    T_RUSH  = 0x00000008u,
    T_UP    = 0x00000010u,
    T_DOWN  = 0x00000020u,
    T_LEFT  = 0x00000040u,
    T_RIGHT = 0x00000080u,
    T_CHARGE = 0x00000200u
};

/* Linker stub: Tick is not called by this test, but the reference must resolve. */
static int sAddBlastCalls;
void BtlMember_AddBlast(void *chr, int32_t amount) { (void)chr; (void)amount; sAddBlastCalls++; }

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static void test_accept_input(void) {
    /* A press is a bit newly down: prev clear, cur set. */
    CHECK(Bt3Training_AcceptInput(0, T_GUARD) == BT3_TRAIN_GUARD);
    CHECK(Bt3Training_AcceptInput(0, T_BLAST) == BT3_TRAIN_BLAST);
    CHECK(Bt3Training_AcceptInput(0, T_DASH) == BT3_TRAIN_DASH);
    CHECK(Bt3Training_AcceptInput(0, T_CHARGE) == BT3_TRAIN_CHARGE);
    CHECK(Bt3Training_AcceptInput(0, T_RUSH) == (BT3_TRAIN_RUSH | BT3_TRAIN_SMASH));
    /* Held from before is not a press. */
    CHECK(Bt3Training_AcceptInput(T_GUARD, T_GUARD) == BT3_TRAIN_NONE);
    CHECK((Bt3Training_AcceptInput(T_BLAST, T_BLAST | T_UP) & BT3_TRAIN_BLAST) == 0);
    /* Released is not a press. */
    CHECK(Bt3Training_AcceptInput(T_GUARD, 0) == BT3_TRAIN_NONE);
    /* Direction held (not pressed) still registers as the move bit. */
    CHECK((Bt3Training_AcceptInput(0, T_UP) & BT3_TRAIN_UP) != 0);
    CHECK((Bt3Training_AcceptInput(0, T_DOWN) & BT3_TRAIN_DOWN) != 0);
    CHECK((Bt3Training_AcceptInput(0, T_LEFT) & BT3_TRAIN_LEFT) != 0);
    CHECK((Bt3Training_AcceptInput(0, T_RIGHT) & BT3_TRAIN_RIGHT) != 0);
    /* Two buttons down at once fire both. */
    CHECK(Bt3Training_AcceptInput(0, T_GUARD | T_BLAST) == (BT3_TRAIN_GUARD | BT3_TRAIN_BLAST));
    /* A vanishing step: guard newly pressed while a direction is held. The held
     * direction also raises its movement bit, as it should. */
    CHECK(Bt3Training_AcceptInput(T_UP, T_UP | T_GUARD) == (BT3_TRAIN_GUARD | BT3_TRAIN_UP | BT3_TRAIN_VANISH | BT3_TRAIN_MOVE));
    CHECK(Bt3Training_AcceptInput(0, T_GUARD | T_LEFT) == (BT3_TRAIN_GUARD | BT3_TRAIN_VANISH | BT3_TRAIN_LEFT | BT3_TRAIN_MOVE));
    /* Guard press with no direction is not a vanish. */
    CHECK(Bt3Training_AcceptInput(0, T_GUARD) == BT3_TRAIN_GUARD);
    /* Held movement / shoulders and the step edge. */
    CHECK((Bt3Training_AcceptInput(0, T_UP) & BT3_TRAIN_MOVE) != 0);
    CHECK((Bt3Training_AcceptInput(0, 0x800u) & BT3_TRAIN_ASCEND) != 0);
    CHECK((Bt3Training_AcceptInput(0, 0x1000u) & BT3_TRAIN_DESCEND) != 0);
    CHECK((Bt3Training_AcceptInput(T_LEFT, T_LEFT | T_DASH) & BT3_TRAIN_STEP) != 0);
    CHECK((Bt3Training_AcceptInput(0, T_DASH) & BT3_TRAIN_STEP) == 0); /* dash alone is a short dash */
    CHECK((Bt3Training_AcceptInput(0, T_RUSH) & BT3_TRAIN_SMASH) != 0); /* rush held = smash */
}

static void test_accept_command(void) {
    /* BTLC_SWITCH (0x1000) is a member switch. */
    CHECK(Bt3Training_AcceptCommand(0x00001000u) == BT3_TRAIN_SWITCH);
    CHECK(Bt3Training_AcceptCommand(0) == BT3_TRAIN_NONE);
    /* Other command bits are not the switch (0xFFF carries the charge-blast bits, not 0x1000). */
    CHECK((Bt3Training_AcceptCommand(0x00000FFFu) & BT3_TRAIN_SWITCH) == 0);
    /* Switch plus other bits still reports the switch. */
    CHECK((Bt3Training_AcceptCommand(0x00001000u | 0x1u) & BT3_TRAIN_SWITCH) != 0);
    /* Skill (charge + guard) and super/ultimate (charge + blast) commands. */
    CHECK((Bt3Training_AcceptCommand(0x00004000u) & BT3_TRAIN_SKILL) != 0);
    CHECK((Bt3Training_AcceptCommand(0x00008000u) & BT3_TRAIN_SKILL) != 0);
    CHECK((Bt3Training_AcceptCommand(0x00000200u) & BT3_TRAIN_ULTIM) != 0);
    CHECK((Bt3Training_AcceptCommand(0x00000100u) & BT3_TRAIN_ULTIM) == 0); /* not a charge-blast bit */
    /* Dragon dash: charge+dash (DASH_CHARGE_P 0x2 / DASH_CHARGE_H 0x8). */
    CHECK((Bt3Training_AcceptCommand(0x00000002u) & BT3_TRAIN_DRAGONDASH) != 0);
    CHECK((Bt3Training_AcceptCommand(0x00000008u) & BT3_TRAIN_DRAGONDASH) != 0);
}

static void test_evaluate_result(void) {
    /* Non-timing drill: the target landing is success. */
    CHECK(Bt3Training_EvaluateResult(BT3_TRAIN_BLAST, 0, BT3_TRAIN_BLAST, 0, 0, 1, 0) == 1);
    /* Wrong input: still in progress. */
    CHECK(Bt3Training_EvaluateResult(BT3_TRAIN_GUARD, 0, BT3_TRAIN_BLAST, 0, 0, 1, 0) == 0);
    /* Timing drill: target landed inside the window -> success. */
    CHECK(Bt3Training_EvaluateResult(BT3_TRAIN_GUARD, 0, BT3_TRAIN_GUARD, 8, 1, 5, 0) == 1);
    /* Timing drill: target landed but timing_ok is 0 (outside the window) -> fail.
     * The window decision is made by timing_ok, not by the frame count. */
    CHECK(Bt3Training_EvaluateResult(BT3_TRAIN_GUARD, 0, BT3_TRAIN_GUARD, 8, 0, 3, 0) == 2);
    CHECK(Bt3Training_EvaluateResult(BT3_TRAIN_GUARD, 0, BT3_TRAIN_GUARD, 8, 0, 200, 0) == 2);
    /* Time limit: not landed and over the limit -> fail. */
    CHECK(Bt3Training_EvaluateResult(0, 0, BT3_TRAIN_BLAST, 0, 0, 100, 60) == 2);
    /* Time limit: not landed and within the limit -> in progress. */
    CHECK(Bt3Training_EvaluateResult(0, 0, BT3_TRAIN_BLAST, 0, 0, 30, 60) == 0);
    /* No time limit: not landed stays in progress forever. */
    CHECK(Bt3Training_EvaluateResult(0, 0, BT3_TRAIN_BLAST, 0, 0, 99999, 0) == 0);
    /* Free play (target 0): never resolves, even with a time limit. */
    CHECK(Bt3Training_EvaluateResult(0, 0, 0, 0, 0, 99999, 60) == 0);
    CHECK(Bt3Training_EvaluateResult(BT3_TRAIN_BLAST, 0, 0, 0, 0, 1, 0) == 0);
}

int main(void) {
    test_accept_input();
    test_accept_command();
    test_evaluate_result();
    if (sFailed) { fprintf(stderr, "training FAILED\n"); return 1; }
    printf("training OK\n");
    return 0;
}