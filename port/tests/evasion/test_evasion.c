/* Unit test of the High-Speed Evasion / Step-in Sway decision, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/evasion/test_evasion.c -lm -o evasion_test && ./evasion_test
 *
 * Ends with "evasion OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_evasion.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3EvasionInput mk(int evade, int sinceStep, int frames) {
    Bt3EvasionInput in;
    in.evadePressed = evade;
    in.framesSinceStep = sinceStep;
    in.framesToImpact = frames;
    return in;
}

static void test_defaults(void) {
    Bt3EvasionParams p;
    Bt3Evasion_DefaultParams(&p);
    CHECK(p.evadeWindow > 0 && p.stepLinkWindow >= 0);
    Bt3Evasion_DefaultParams(NULL);
}

static void test_high_speed(void) {
    Bt3EvasionParams p;
    Bt3Evasion_DefaultParams(&p);

    /* R1 right before the hit, no recent step. */
    {
        Bt3EvasionInput in = mk(1, -1, p.evadeWindow);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_HIGH_SPEED);
    }
    /* Too early: nothing. */
    {
        Bt3EvasionInput in = mk(1, -1, p.evadeWindow + 1);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_NONE);
    }
    /* Nothing incoming: nothing. */
    {
        Bt3EvasionInput in = mk(1, -1, -1);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_NONE);
    }
    /* R1 not pressed: nothing. */
    {
        Bt3EvasionInput in = mk(0, -1, 1);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_NONE);
    }
}

static void test_step_in_sway(void) {
    Bt3EvasionParams p;
    Bt3Evasion_DefaultParams(&p);

    /* X within the link window, then R1: a Step-in Sway, even with nothing incoming. */
    {
        Bt3EvasionInput in = mk(1, p.stepLinkWindow, -1);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_STEP_IN_SWAY);
    }
    /* Step too long ago: falls through (not a sway). */
    {
        Bt3EvasionInput in = mk(1, p.stepLinkWindow + 1, -1);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_NONE);
    }
    /* Recent step and a hit in the evade window: the sequence wins (Step-in Sway). */
    {
        Bt3EvasionInput in = mk(1, 1, 1);
        CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_STEP_IN_SWAY);
    }
}

static void test_custom_and_null(void) {
    Bt3EvasionParams p;
    Bt3EvasionInput in = mk(1, -1, 10);

    Bt3Evasion_DefaultParams(&p);
    CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_NONE);
    p.evadeWindow = 10;
    CHECK(Bt3Evasion_Evaluate(&p, &in) == BT3_EVASION_HIGH_SPEED);

    /* NULL params uses defaults; NULL input is none. */
    CHECK(Bt3Evasion_Evaluate(NULL, &in) == BT3_EVASION_NONE);
    CHECK(Bt3Evasion_Evaluate(NULL, NULL) == BT3_EVASION_NONE);
}

int main(void) {
    test_defaults();
    test_high_speed();
    test_step_in_sway();
    test_custom_and_null();
    if (sFailed) { fprintf(stderr, "evasion FAILED\n"); return 1; }
    printf("evasion OK\n");
    return 0;
}