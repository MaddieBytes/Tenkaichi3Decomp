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

/* Frames needed to fill with only charge, and to drain from full. */
static int frames_to_fill(void) { return BT3_SPARK_MAX / BT3_SPARK_FILL_CHARGE; }
static int frames_to_drain(void) { return BT3_SPARK_MAX / BT3_SPARK_DRAIN; }

static void test_reset_and_fill(void) {
    Bt3Sparking s;
    int i;

    Bt3Sparking_Reset(&s);
    CHECK(Bt3Sparking_Active(&s) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == 0);

    /* One charging frame adds the charge rate, not active yet. */
    CHECK(Bt3Sparking_Update(&s, 1, 0, 0, 1) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_FILL_CHARGE);

    /* Hitting and being hit also fill. */
    Bt3Sparking_Reset(&s);
    Bt3Sparking_Update(&s, 0, 1, 0, 1);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_FILL_HIT);
    Bt3Sparking_Reset(&s);
    Bt3Sparking_Update(&s, 0, 0, 1, 1);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_FILL_TAKEN);

    /* Charging to full without a stock does not start it. */
    Bt3Sparking_Reset(&s);
    for (i = 0; i < frames_to_fill(); i++) Bt3Sparking_Update(&s, 1, 0, 0, 0);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_MAX);
    CHECK(Bt3Sparking_Active(&s) == 0);
}

static void test_enter_and_drain(void) {
    Bt3Sparking s;
    int i;

    /* Fill with a stock: it starts on the frame the gauge reaches full. */
    Bt3Sparking_Reset(&s);
    for (i = 0; i < frames_to_fill() - 1; i++) {
        CHECK(Bt3Sparking_Update(&s, 1, 0, 0, 1) == 0);
    }
    CHECK(Bt3Sparking_Update(&s, 1, 0, 0, 1) == 1);
    CHECK(Bt3Sparking_Active(&s) == 1);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_MAX);

    /* While active it drains and ignores fill events. */
    CHECK(Bt3Sparking_Update(&s, 1, 5, 5, 1) == 1);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_MAX - BT3_SPARK_DRAIN);

    /* After draining out it goes inactive and the gauge is 0. */
    for (i = 0; i < frames_to_drain() - 1; i++) Bt3Sparking_Update(&s, 0, 0, 0, 1);
    CHECK(Bt3Sparking_Update(&s, 0, 0, 0, 1) == 0);
    CHECK(Bt3Sparking_Active(&s) == 0);
    CHECK(Bt3Sparking_Gauge(&s) == 0);
}

static void test_clamp(void) {
    Bt3Sparking s;

    /* Many hits in one frame clamp at the max and start if a stock is available. */
    Bt3Sparking_Reset(&s);
    CHECK(Bt3Sparking_Update(&s, 0, 100000, 0, 1) == 1);
    CHECK(Bt3Sparking_Gauge(&s) == BT3_SPARK_MAX);
}

static void test_null(void) {
    Bt3Sparking_Reset(NULL);
    CHECK(Bt3Sparking_Update(NULL, 1, 1, 1, 1) == 0);
    CHECK(Bt3Sparking_Active(NULL) == 0);
    CHECK(Bt3Sparking_Gauge(NULL) == 0);
}

int main(void) {
    test_reset_and_fill();
    test_enter_and_drain();
    test_clamp();
    test_null();
    if (sFailed) { fprintf(stderr, "sparking FAILED\n"); return 1; }
    printf("sparking OK\n");
    return 0;
}