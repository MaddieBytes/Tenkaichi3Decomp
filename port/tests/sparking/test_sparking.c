/* Unit test of the Sparking gauge/state model, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/sparking/test_sparking.c -lm -o sparking_test && ./sparking_test
 *
 * Ends with "sparking OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_sparking.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static int frames_to_fill(const Bt3SparkingParams *p) { return p->max / p->fillCharge; }
static int frames_to_drain(const Bt3SparkingParams *p) { return p->max / p->drain; }

static void test_defaults(void) {
    Bt3SparkingParams p;

    Bt3Sparking_DefaultParams(&p);
    CHECK(p.max > 0 && p.fillCharge > 0 && p.drain > 0);
    /* NULL params uses the defaults (same behaviour as passing them). */
    {
        Bt3Sparking s;
        Bt3Sparking_Reset(&s);
        CHECK(Bt3Sparking_Update(&s, NULL, 1, 1) == 0);
        CHECK(Bt3Sparking_Gauge(&s) == p.fillCharge);
    }
}

static void test_reset_and_charge(void) {
    Bt3Sparking s;
    Bt3SparkingParams p;
    int i;

    Bt3Sparking_DefaultParams(&p);
    Bt3Sparking_Reset(&s);
    CHECK(Bt3Sparking_Active(&s) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == 0);

    /* Only charging fills it: a non-charging frame adds nothing. */
    CHECK(Bt3Sparking_Update(&s, &p, 0, 1) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == 0);
    CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == p.fillCharge);

    /* Full but without a skill point / stock: stays inactive. */
    Bt3Sparking_Reset(&s);
    for (i = 0; i < frames_to_fill(&p); i++) CHECK(Bt3Sparking_Update(&s, &p, 1, 0) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == p.max);
    CHECK(Bt3Sparking_Active(&s) == 0);
}

static void test_enter_and_drain(void) {
    Bt3Sparking s;
    Bt3SparkingParams p;
    int i;

    Bt3Sparking_DefaultParams(&p);
    Bt3Sparking_Reset(&s);
    for (i = 0; i < frames_to_fill(&p) - 1; i++) CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 0);
    CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 1);
    CHECK(Bt3Sparking_Active(&s) == 1);
    CHECK(Bt3Sparking_Gauge(&s) == p.max);

    /* While active it drains and charging does not refill it. */
    CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 1);
    CHECK(Bt3Sparking_Gauge(&s) == p.max - p.drain);

    for (i = 0; i < frames_to_drain(&p) - 1; i++) Bt3Sparking_Update(&s, &p, 0, 1);
    CHECK(Bt3Sparking_Update(&s, &p, 0, 1) == 0);
    CHECK(Bt3Sparking_Active(&s) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == 0);
}

static void test_custom_params(void) {
    /* The struct drives behaviour: a small gauge fills and drains fast. */
    Bt3SparkingParams p;
    Bt3Sparking s;
    int i;

    p.max = 1000;
    p.fillCharge = 500;
    p.drain = 250;
    Bt3Sparking_Reset(&s);
    CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 0); /* 500 */
    CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 1); /* 1000 -> start */
    for (i = 0; i < 3; i++) Bt3Sparking_Update(&s, &p, 0, 1); /* 1000,750,500 -> 750,500,250 */
    CHECK(Bt3Sparking_Gauge(&s) == 250);
    CHECK(Bt3Sparking_Update(&s, &p, 0, 1) == 0); /* 250-250 -> 0, exit */
    CHECK(Bt3Sparking_Gauge(&s) == 0);
}

static void test_clamp(void) {
    Bt3Sparking s;
    Bt3SparkingParams p;
    int i;

    Bt3Sparking_DefaultParams(&p);
    Bt3Sparking_Reset(&s);
    for (i = 0; i < frames_to_fill(&p) + 100; i++) Bt3Sparking_Update(&s, &p, 1, 0);
    CHECK(Bt3Sparking_Gauge(&s) == p.max);
    CHECK(Bt3Sparking_Update(&s, &p, 1, 1) == 1);
    CHECK(Bt3Sparking_Gauge(&s) == p.max);
}

static void test_null(void) {
    Bt3Sparking_Reset(NULL);
    CHECK(Bt3Sparking_Update(NULL, NULL, 1, 1) == 0);
    CHECK(Bt3Sparking_Active(NULL) == 0);
    CHECK(Bt3Sparking_Gauge(NULL) == 0);
    Bt3Sparking_DefaultParams(NULL);
}

int main(void) {
    test_defaults();
    test_reset_and_charge();
    test_enter_and_drain();
    test_custom_params();
    test_clamp();
    test_null();
    if (sFailed) { fprintf(stderr, "sparking FAILED\n"); return 1; }
    printf("sparking OK\n");
    return 0;
}