/* Unit test of the Perception / Sonic Sway decision, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/perception/test_perception.c -lm -o perception_test && ./perception_test
 *
 * Ends with "perception OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_perception.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3PerceptionInput mk(int readHeld, int attack, int frames, int ki, int skill) {
    Bt3PerceptionInput in;
    in.readHeld = readHeld;
    in.attack = attack;
    in.framesToImpact = frames;
    in.ki = ki;
    in.skillCount = skill;
    return in;
}

static void test_defaults(void) {
    Bt3PerceptionParams p;
    Bt3Perception_DefaultParams(&p);
    CHECK(p.window > 0 && p.swayWindow > 0 && p.swayWindow <= p.window);
    CHECK(p.kiCost >= 0 && p.skillCost > 0 && p.blastSkillCost > 0);
    Bt3Perception_DefaultParams(NULL);
}

static void test_none(void) {
    Bt3PerceptionSpend s;
    Bt3PerceptionParams p;
    Bt3Perception_DefaultParams(&p);
    Bt3Perception_DefaultParams(&p);

    /* No Read held, no attack, or nothing incoming: nothing. */
    CHECK(Bt3Perception_Evaluate(&p, NULL, &s) == BT3_PERCEPTION_NONE);
    {
        Bt3PerceptionInput in = mk(0, BT3_PERCEPTION_ATK_MELEE, 1, 100000, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_NONE, 1, 100000, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, -1, 100000, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
    /* Outside the window: nothing. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, p.window + 1, 100000, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
    CHECK(s.ki == 0 && s.skill == 0);
}

static void test_melee_read_and_sway(void) {
    Bt3PerceptionParams p;
    Bt3PerceptionSpend s;
    Bt3Perception_DefaultParams(&p);

    /* Inside the wider window but outside the sway window: a Read, paid in Ki. */
    {
        int f = p.swayWindow + 1;
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, f, p.kiCost + 1000, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_READ);
        CHECK(s.ki == p.kiCost && s.skill == 0);
    }
    /* Inside the sway window: a Sonic Sway, paid in skill. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, 1, 0, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_SWAY);
        CHECK(s.skill == p.skillCost && s.ki == 0);
    }
    /* Narrow window but no skill, and not enough Ki for a Read: nothing. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, p.swayWindow + 1, 0, 0);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
    /* Read paid in skill when Ki is short. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, p.swayWindow + 1, 0, 5);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_READ);
        CHECK(s.skill == p.skillCost);
    }
}

static void test_blast(void) {
    Bt3PerceptionParams p;
    Bt3PerceptionSpend s;
    Bt3Perception_DefaultParams(&p);

    /* A Blast is Read for blastSkillCost, inside the window. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_BLAST, 1, 0, p.blastSkillCost);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_READ);
        CHECK(s.skill == p.blastSkillCost);
    }
    /* Not enough skill: nothing. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_BLAST, 1, 100000, p.blastSkillCost - 1);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
    /* Outside the window: nothing, even with skill. */
    {
        Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_BLAST, p.window + 1, 0, 9);
        CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    }
}

static void test_custom_params(void) {
    /* The struct drives it: a wide window makes a far hit readable. */
    Bt3PerceptionParams p;
    Bt3PerceptionSpend s;
    Bt3PerceptionInput in = mk(1, BT3_PERCEPTION_ATK_MELEE, 20, 100000, 5);

    Bt3Perception_DefaultParams(&p);
    CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_NONE);
    p.window = 30;
    p.swayWindow = 5;
    CHECK(Bt3Perception_Evaluate(&p, &in, &s) == BT3_PERCEPTION_READ);
}

int main(void) {
    test_defaults();
    test_none();
    test_melee_read_and_sway();
    test_blast();
    test_custom_params();
    if (sFailed) { fprintf(stderr, "perception FAILED\n"); return 1; }
    printf("perception OK\n");
    return 0;
}