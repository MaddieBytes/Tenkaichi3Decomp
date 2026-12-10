/* Unit test of the SZ offensive combo decision, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/offense/test_offense.c -lm -o offense_test && ./offense_test
 *
 * Ends with "offense OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_offense.c"

#include <stdio.h>
#include <string.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3OffenseInput sq(int held) { Bt3OffenseInput i; memset(&i, 0, sizeof i); i.squareHeld = held; return i; }
static Bt3OffenseInput tri(int up, int down) { Bt3OffenseInput i; memset(&i, 0, sizeof i); i.trianglePressed = 1; i.upHeld = up; i.downHeld = down; return i; }
static Bt3OffenseInput dash_sq(void) { Bt3OffenseInput i; memset(&i, 0, sizeof i); i.squareHeld = 1; i.dashPressed = 1; return i; }
static Bt3OffenseInput circ(void) { Bt3OffenseInput i; memset(&i, 0, sizeof i); i.circlePressed = 1; return i; }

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

/* Open a follow-up with a Lift, then the follow-up inputs land. */
static void open_followup(Bt3OffenseParams *p, Bt3OffenseState *s, Bt3OffenseResult *r) {
    Bt3OffenseInput in;
    Bt3Offense_Reset(s);
    in = sq(1); Bt3Offense_Decide(p, s, &in, r);   /* rush press */
    in = sq(0); Bt3Offense_Decide(p, s, &in, r);   /* rush release: chain 1 */
    in = tri(1, 0); Bt3Offense_Decide(p, s, &in, r); /* Lift: opens the follow-up */
    CHECK(r->action == BT3_OFFENSE_LIFT);
    CHECK(s->followup > 0);
}

static void test_followups(void) {
    Bt3OffenseParams p;
    Bt3OffenseState s;
    Bt3OffenseResult r;
    Bt3OffenseInput in;
    Bt3Offense_DefaultParams(&p);

    /* Triangle during the follow-up: Vanishing Attack. */
    open_followup(&p, &s, &r);
    in = tri(0, 0); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_VANISHING_ATTACK);

    /* Circle during the follow-up: Lightning Attack. */
    open_followup(&p, &s, &r);
    in = circ(); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_LIGHTNING_ATTACK);

    /* X + Square during the follow-up: Dragon Homing. */
    open_followup(&p, &s, &r);
    in = dash_sq(); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_DRAGON_HOMING);

    /* A Vanishing Assault also opens a follow-up. */
    Bt3Offense_Reset(&s);
    in = dash_sq(); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_ASSAULT && s.followup > 0);

    /* Burst Meteor: Triangle + Square while a Z-Burst just happened. */
    Bt3Offense_Reset(&s);
    memset(&in, 0, sizeof in); in.zBurstReady = 1; in.squareHeld = 1; in.trianglePressed = 1;
    Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_BURST_METEOR);

    /* Dragon Dash Attack: Square during a Dragon Dash. */
    Bt3Offense_Reset(&s);
    memset(&in, 0, sizeof in); in.dragonDashActive = 1; in.squareHeld = 1;
    Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_DRAGON_DASH_ATTACK);

    /* The window expires: after followupFrames idle frames, Triangle is no longer a Vanishing Attack. */
    open_followup(&p, &s, &r);
    for (int i = 0; i < p.followupFrames; i++) { in = sq(0); Bt3Offense_Decide(&p, &s, &in, &r); }
    in = tri(0, 0); Bt3Offense_Decide(&p, &s, &in, &r);
    CHECK(r.action == BT3_OFFENSE_NONE);
}

int main(void) {
    test_defaults_reset();
    test_rush_chain();
    test_finishers();
    test_smash();
    test_assault();
    test_followups();
    test_null();
    if (sFailed) { fprintf(stderr, "offense FAILED\n"); return 1; }
    printf("offense OK\n");
    return 0;
}