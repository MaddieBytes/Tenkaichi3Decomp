/* Unit test of the SZ combat state machine, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/combat/test_combat.c -lm -o combat_test && ./combat_test
 *
 * Ends with "combat OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_sparking.c"
#include "../../src/bt3_perception.c"
#include "../../src/bt3_counters.c"
#include "../../src/bt3_evasion.c"
#include "../../src/bt3_offense.c"
#include "../../src/bt3_combat.c"

#include <stdio.h>
#include <string.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3CombatInput base(void) {
    Bt3CombatInput in;
    memset(&in, 0, sizeof in);
    in.framesToImpact = -1;  /* nothing incoming */
    in.framesSinceStep = -1; /* no recent step */
    in.attack = BT3_PERCEPTION_ATK_MELEE;
    return in;
}

static void test_defaults(void) {
    Bt3CombatParams p;
    Bt3CombatState s;
    Bt3Combat_DefaultParams(&p);
    CHECK(p.offense.maxChain == 4);
    Bt3Combat_Reset(&s);
    CHECK(Bt3Sparking_Active(&s.sparking) == 0);
    Bt3Combat_DefaultParams(NULL);
    Bt3Combat_Reset(NULL);
}

static void test_defense(void) {
    Bt3CombatParams p;
    Bt3CombatState s;
    Bt3CombatResult r;
    Bt3CombatInput in;
    Bt3Combat_DefaultParams(&p);

    /* Super Counter wins (tight window, Up+Square). */
    Bt3Combat_Reset(&s);
    in = base(); in.superPressed = 1; in.framesToImpact = 2;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_DEFENSE && r.action == BT3_COUNTER_SUPER);

    /* Revenge Counter (R3) with a skill point. */
    Bt3Combat_Reset(&s);
    in = base(); in.revengePressed = 1; in.skillCount = 1;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_DEFENSE && r.action == BT3_COUNTER_REVENGE && r.skillSpent == 1);

    /* Super Perception Read, paid in Ki (in the window but outside the sway window). */
    Bt3Combat_Reset(&s);
    in = base(); in.readHeld = 1; in.framesToImpact = p.perception.swayWindow + 1; in.ki = 50000;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_DEFENSE && r.action == BT3_PERCEPTION_READ && r.kiSpent == p.perception.kiCost);

    /* Sonic Sway at the last moment (paid in skill). */
    Bt3Combat_Reset(&s);
    in = base(); in.readHeld = 1; in.framesToImpact = 1; in.skillCount = 1;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_DEFENSE && r.action == BT3_PERCEPTION_SWAY && r.skillSpent == 1);

    /* High-Speed Evasion when only R1 is timed. */
    Bt3Combat_Reset(&s);
    in = base(); in.evadePressed = 1; in.framesToImpact = 2;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_DEFENSE && r.action == BT3_EVASION_HIGH_SPEED);
}

static void test_offense(void) {
    Bt3CombatParams p;
    Bt3CombatState s;
    Bt3CombatResult r;
    Bt3CombatInput in;
    Bt3Combat_DefaultParams(&p);

    /* Nothing incoming: a Square tap is a Rush link. */
    Bt3Combat_Reset(&s);
    in = base(); in.squareHeld = 1;
    Bt3Combat_Update(&p, &s, &in, &r);        /* press: nothing yet */
    CHECK(r.category == BT3_COMBAT_NONE);
    in = base(); in.squareHeld = 0;
    Bt3Combat_Update(&p, &s, &in, &r);        /* release: rush */
    CHECK(r.category == BT3_COMBAT_OFFENSE && r.action == BT3_OFFENSE_RUSH);

    /* Defensive reaction beats the offence: the same Square frame with an incoming hit reads instead. */
    Bt3Combat_Reset(&s);
    in = base(); in.squareHeld = 0; in.readHeld = 1; in.framesToImpact = p.perception.swayWindow + 1; in.ki = 50000;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_DEFENSE);
}

static void test_sparking_start(void) {
    Bt3CombatParams p;
    Bt3CombatState s;
    Bt3CombatResult r;
    Bt3CombatInput in;
    int frames, i;
    Bt3Combat_DefaultParams(&p);

    frames = p.sparking.max / p.sparking.fillCharge; /* charge frames to fill */
    Bt3Combat_Reset(&s);
    for (i = 0; i < frames - 1; i++) {
        in = base(); in.chargeHeld = 1; in.hasStock = 1;
        Bt3Combat_Update(&p, &s, &in, &r);
        CHECK(r.sparkingActive == 0 && r.sparkingStarted == 0);
    }
    in = base(); in.chargeHeld = 1; in.hasStock = 1;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.sparkingActive == 1 && r.sparkingStarted == 1);
    /* No defensive/offensive input, so the frame is reported as Sparking starting. */
    CHECK(r.category == BT3_COMBAT_SPARKING);

    /* A later frame stays active without a new start. */
    in = base(); in.chargeHeld = 0;
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.sparkingActive == 1 && r.sparkingStarted == 0);
}

static void test_idle_and_null(void) {
    Bt3CombatParams p;
    Bt3CombatState s;
    Bt3CombatResult r;
    Bt3CombatInput in;
    Bt3Combat_DefaultParams(&p);
    Bt3Combat_Reset(&s);

    in = base();
    Bt3Combat_Update(&p, &s, &in, &r);
    CHECK(r.category == BT3_COMBAT_NONE && r.action == 0);

    /* Nulls are safe. */
    Bt3Combat_Update(NULL, NULL, NULL, &r);
    CHECK(r.category == BT3_COMBAT_NONE);
    Bt3Combat_Update(&p, &s, &in, NULL);
}

int main(void) {
    test_defaults();
    test_defense();
    test_offense();
    test_sparking_start();
    test_idle_and_null();
    if (sFailed) { fprintf(stderr, "combat FAILED\n"); return 1; }
    printf("combat OK\n");
    return 0;
}