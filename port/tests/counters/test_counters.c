/* Unit test of the Revenge / Super Counter decision, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/counters/test_counters.c -lm -o counters_test && ./counters_test
 *
 * Ends with "counters OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_counters.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3CounterInput mk(int revenge, int super, int frames, int skill) {
    Bt3CounterInput in;
    in.revengePressed = revenge;
    in.superPressed = super;
    in.framesToImpact = frames;
    in.skillCount = skill;
    return in;
}

static void test_defaults(void) {
    Bt3CounterParams p;
    Bt3Counters_DefaultParams(&p);
    CHECK(p.revengeSkillCost >= 1);
    CHECK(p.superWindow >= 0);
    Bt3Counters_DefaultParams(NULL);
}

static void test_revenge(void) {
    Bt3CounterParams p;
    Bt3CounterSpend s;
    Bt3Counters_DefaultParams(&p);

    /* Revenge works with a skill count, without needing an incoming hit (usable even while attacked). */
    {
        Bt3CounterInput in = mk(1, 0, -1, p.revengeSkillCost);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_REVENGE);
        CHECK(s.skill == p.revengeSkillCost);
    }
    /* No skill: nothing. */
    {
        Bt3CounterInput in = mk(1, 0, -1, p.revengeSkillCost - 1);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_NONE);
        CHECK(s.skill == 0);
    }
    /* Not pressed: nothing. */
    {
        Bt3CounterInput in = mk(0, 0, -1, 9);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_NONE);
    }
}

static void test_super(void) {
    Bt3CounterParams p;
    Bt3CounterSpend s;
    Bt3Counters_DefaultParams(&p);

    /* Inside the tight window: Super Counter, no skill cost. */
    {
        Bt3CounterInput in = mk(0, 1, p.superWindow, 0);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_SUPER);
        CHECK(s.skill == 0);
    }
    /* Just outside: nothing. */
    {
        Bt3CounterInput in = mk(0, 1, p.superWindow + 1, 0);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_NONE);
    }
    /* Nothing incoming: nothing. */
    {
        Bt3CounterInput in = mk(0, 1, -1, 0);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_NONE);
    }
}

static void test_both(void) {
    Bt3CounterParams p;
    Bt3CounterSpend s;
    Bt3Counters_DefaultParams(&p);

    /* Both pressed, Super in its window: Super wins. */
    {
        Bt3CounterInput in = mk(1, 1, p.superWindow, 9);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_SUPER);
        CHECK(s.skill == 0);
    }
    /* Both pressed, Super out of window: Revenge (with skill). */
    {
        Bt3CounterInput in = mk(1, 1, p.superWindow + 5, 9);
        CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_REVENGE);
        CHECK(s.skill == p.revengeSkillCost);
    }
}

static void test_custom_and_null(void) {
    Bt3CounterParams p;
    Bt3CounterSpend s;
    Bt3CounterInput in = mk(0, 1, 5, 0);

    Bt3Counters_DefaultParams(&p);
    CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_NONE);
    p.superWindow = 5; /* wider window makes it land */
    CHECK(Bt3Counters_Evaluate(&p, &in, &s) == BT3_COUNTER_SUPER);

    /* NULL params uses defaults; NULL input is none. */
    CHECK(Bt3Counters_Evaluate(NULL, &in, &s) == BT3_COUNTER_NONE); /* frame 5 > default 2 */
    CHECK(Bt3Counters_Evaluate(NULL, NULL, &s) == BT3_COUNTER_NONE);
    CHECK(Bt3Counters_Evaluate(&p, &in, NULL) == BT3_COUNTER_SUPER); /* NULL spend is allowed */
}

int main(void) {
    test_defaults();
    test_revenge();
    test_super();
    test_both();
    test_custom_and_null();
    if (sFailed) { fprintf(stderr, "counters FAILED\n"); return 1; }
    printf("counters OK\n");
    return 0;
}