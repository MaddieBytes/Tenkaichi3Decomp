/* Unit test of the SZ-style HUD display model, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/hud/test_hud.c -lm -o hud_test && ./hud_test
 *
 * Ends with "hud OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_hud.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static Bt3HudInput mk(int hp, int ki, int sparking, int blast) {
    Bt3HudInput in;
    in.health = hp;
    in.ki = ki;
    in.sparking = sparking;
    in.blast = blast;
    return in;
}

static void test_defaults(void) {
    Bt3HudParams p;
    Bt3Hud_DefaultParams(&p);
    CHECK(p.healthBar == 10000 && p.healthBars == 3 && p.kiMax == 100000);
    CHECK(p.sparkingMax == 30000 && p.blastStock == 100000);
    Bt3Hud_DefaultParams(NULL);
}

static void test_health_bars(void) {
    Bt3HudParams p;
    Bt3HudDisplay d;
    Bt3Hud_DefaultParams(&p);

    { Bt3HudInput in = mk(30000, 0, 0, 0); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.healthBarsFull == 3 && d.healthPermille == 0); }      /* full */
    { Bt3HudInput in = mk(15000, 0, 0, 0); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.healthBarsFull == 1 && d.healthPermille == 500); }    /* 1.5 bars */
    { Bt3HudInput in = mk(10001, 0, 0, 0); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.healthBarsFull == 1 && d.healthPermille >= 1); }      /* a sliver shows */
    { Bt3HudInput in = mk(0, 0, 0, 0); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.healthBarsFull == 0 && d.healthPermille == 0); }      /* empty */
    { Bt3HudInput in = mk(99999, 0, 0, 0); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.healthBarsFull == 3 && d.healthPermille == 0); }      /* over clamps */
}

static void test_ki_sparking_skill(void) {
    Bt3HudParams p;
    Bt3HudDisplay d;
    Bt3Hud_DefaultParams(&p);

    { Bt3HudInput in = mk(0, 50000, 15000, 250000); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.kiPermille == 500);
      CHECK(d.sparkingPermille == 500);
      CHECK(d.sparkingReady == 0);
      CHECK(d.skillCount == 2); }

    /* Sparking ready when full; skill count floors. */
    { Bt3HudInput in = mk(0, 0, 30000, 399999); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.sparkingReady == 1 && d.sparkingPermille == 1000);
      CHECK(d.skillCount == 3); }

    /* One point of any gauge shows at least 1 per-mille. */
    { Bt3HudInput in = mk(0, 1, 1, 0); Bt3Hud_Display(&p, &in, &d);
      CHECK(d.kiPermille == 1 && d.sparkingPermille == 1); }
}

static void test_null_and_custom(void) {
    Bt3HudParams p;
    Bt3HudDisplay d;
    Bt3HudInput in = mk(0, 0, 0, 0);

    /* NULL params uses defaults; NULL input zeroes the display; NULL output is ignored. */
    Bt3Hud_Display(NULL, &in, &d);
    CHECK(d.healthBarsFull == 0 && d.skillCount == 0);
    Bt3Hud_Display(&p, NULL, &d);
    CHECK(d.kiPermille == 0);
    Bt3Hud_Display(&p, &in, NULL);

    /* Custom maxima are honoured. */
    Bt3Hud_DefaultParams(&p);
    p.sparkingMax = 1000;
    { Bt3HudInput i2 = mk(0, 0, 500, 0); Bt3Hud_Display(&p, &i2, &d); CHECK(d.sparkingPermille == 500); }
    p.blastStock = 1000;
    { Bt3HudInput i2 = mk(0, 0, 0, 2500); Bt3Hud_Display(&p, &i2, &d); CHECK(d.skillCount == 2); }
}

int main(void) {
    test_defaults();
    test_health_bars();
    test_ki_sparking_skill();
    test_null_and_custom();
    if (sFailed) { fprintf(stderr, "hud FAILED\n"); return 1; }
    printf("hud OK\n");
    return 0;
}