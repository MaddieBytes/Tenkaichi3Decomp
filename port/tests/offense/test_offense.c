/* Unit test of the SZ offensive combo decision, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/offense/test_offense.c -lm -o offense_test && ./offense_test
 *
 * Ends with "offense OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_offense.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3OffenseInput sq(int held) { Bt3OffenseInput i = {held, 0, 0, 0, 0}; return i; }
static Bt3OffenseInput tri(int up, int down) { Bt3OffenseInput i = {0, 1, 0, up, down}; return i; }
static Bt3OffenseInput dash_sq(void) { Bt3OffenseInput i = {1, 0, 1, 0, 0}; return i; }

static void test_defaults_reset(void) {
    Bt3OffenseParams p;
    Bt3OffenseState s;
    Bt3Offense_DefaultParams(&p);
    CHECK(p.maxChain == 4 && p.smashCharge > 0 && p.powerCharge >= p.smashCharge);
    Bt3Offense_Reset(&s);
    CHECK(s.chain == 0 && s.chargeFrames == 0 && s.prevSquareHeld == 0);
    Bt3Offense_DefaultParams(NULL);
    Bt3Offense_Reset(NULL);
}

/* A tap: press then release within the charge threshold -> one rush link, chain grows. */
static void test_rush_chain(void) {
    Bt3OffenseParams p;
    Bt3OffenseState s;
    Bt3OffenseResult r;
    Bt3Offense_DefaultParams(&p);
    Bt3Offense_Reset(&s);
    {
        Bt3OffenseInput in;
        for (int n = 0; n < 6; n++) {          /* six taps, chain caps at maxChain */
            in = sq(1); Bt3Offense_Decide(&p, &s, &in, &r); CHECK(r.action == BT3_OFFENSE_NONE); /* press */
            in = sq(0); Bt3Offense_Decide(&p, &s, &in, &r); CHECK(r.action == BT3_OFFENSE_RUSH);
        }
        CHECK(s.chain == p.maxChain);
    }
}

/* Triangle after at least one chain: finisher, lift or grand, and the chain resets. */
static void test_finishers(void) {
    Bt3OffenseParams p;
    Bt3OffenseState s;
    Bt3OffenseResult r;
    Bt3OffenseInput in;
    Bt3Offense_DefaultParams(&p);

    /* Build a chain of 2 then Triangle -> finisher with chain 2. */
    Bt3Offense_Reset(&s);
    for (int n = 0; n < 2; n++) { in = sq(1); Bt3Offense_Decide(&p,&s,&in,&r); in = sq(0); Bt3Offense_Decide(&p,&s,&in,&r); }
    in = tri(0, 0); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_FINISHER && r.chain == 2 && s.chain == 0);

    /* Up -> Lift, Down -> Grand, each needs a chain first. */
    { Bt3Offense_Reset(&s); in = sq(1); Bt3Offense_Decide(&p,&s,&in,&r); in = sq(0); Bt3Offense_Decide(&p,&s,&in,&r);
      in = tri(1,0); Bt3Offense_Decide(&p,&s,&in,&r); CHECK(r.action == BT3_OFFENSE_LIFT); }
    { Bt3Offense_Reset(&s); in = sq(1); Bt3Offense_Decide(&p,&s,&in,&r); in = sq(0); Bt3Offense_Decide(&p,&s,&in,&r);
      in = tri(0,1); Bt3Offense_Decide(&p,&s,&in,&r); CHECK(r.action == BT3_OFFENSE_GRAND_SLASH); }

    /* Triangle with no chain: nothing. */
    { Bt3Offense_Reset(&s); in = tri(0,0); Bt3Offense_Decide(&p,&s,&in,&r); CHECK(r.action == BT3_OFFENSE_NONE); }
}

/* Hold Square long enough, release -> Smash; longer -> Power Smash. */
static void test_smash(void) {
    Bt3OffenseParams p;
    Bt3OffenseState s;
    Bt3OffenseResult r;
    Bt3OffenseInput in;
    int i;
    Bt3Offense_DefaultParams(&p);

    /* Hold to smashCharge frames, release. */
    Bt3Offense_Reset(&s);
    for (i = 0; i < p.smashCharge; i++) { in = sq(1); Bt3Offense_Decide(&p,&s,&in,&r); }
    in = sq(0); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_SMASH);

    /* Hold to powerCharge frames, release: Power Smash. */
    Bt3Offense_Reset(&s);
    for (i = 0; i < p.powerCharge; i++) { in = sq(1); Bt3Offense_Decide(&p,&s,&in,&r); }
    in = sq(0); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_POWER_SMASH);

    /* Too short: a rush tap, not a smash. */
    Bt3Offense_Reset(&s);
    for (i = 0; i < p.smashCharge - 1; i++) { in = sq(1); Bt3Offense_Decide(&p,&s,&in,&r); }
    in = sq(0); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_RUSH);
}

/* X + Square: Vanishing Assault. */
static void test_assault(void) {
    Bt3OffenseParams p;
    Bt3OffenseState s;
    Bt3OffenseResult r;
    Bt3OffenseInput in = dash_sq();
    Bt3Offense_DefaultParams(&p);
    Bt3Offense_Reset(&s);
    Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_ASSAULT);
}

static void test_null(void) {
    Bt3OffenseResult r = {99, 99};
    Bt3OffenseInput in = sq(1);
    Bt3Offense_Decide(NULL, NULL, NULL, &r);   /* nulls: action cleared */
    CHECK(r.action == BT3_OFFENSE_NONE);
    Bt3Offense_Decide(NULL, NULL, &in, NULL);  /* null out is fine */
}

int main(void) {
    test_defaults_reset();
    test_rush_chain();
    test_finishers();
    test_smash();
    test_assault();
    test_null();
    if (sFailed) { fprintf(stderr, "offense FAILED\n"); return 1; }
    printf("offense OK\n");
    return 0;
}