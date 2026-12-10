/* Standalone test of the training-menu drill plumbing, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/training/test_training_menu.c -lm -o training_menu_test \
 *       && ./training_menu_test
 *
 * Ends with "training menu OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_training_menu.c"

#include <stdio.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

static void test_catalog(void) {
    struct Bt3TrainingConfig cfg;
    int n = Bt3TrainingMenu_DrillCount();

    CHECK(n >= 1);
    /* Every catalog entry is a valid drill, and has a non-empty name. */
    for (int i = 0; i < n; i++) {
        memset(&cfg, 0xAA, sizeof cfg); /* poison */
        CHECK(Bt3TrainingMenu_GetDrill(i, &cfg) == 1);
        CHECK(cfg.target_input < (1u << BT3_TRAIN_COUNT));
        CHECK(Bt3TrainingMenu_DrillName(i) != NULL && Bt3TrainingMenu_DrillName(i)[0] != '\0');
    }
    /* Out of range, including the name. */
    CHECK(Bt3TrainingMenu_GetDrill(-1, &cfg) == 0);
    CHECK(Bt3TrainingMenu_GetDrill(n, &cfg) == 0);
    CHECK(Bt3TrainingMenu_GetDrill(0, NULL) == 0);
    CHECK(Bt3TrainingMenu_DrillName(-1)[0] == '\0');
    CHECK(Bt3TrainingMenu_DrillName(n)[0] == '\0');
    /* Drill 0 is free play: no target input. */
    CHECK(Bt3TrainingMenu_GetDrill(0, &cfg) == 1 && cfg.target_input == 0);
}

static void test_pending(void) {
    struct Bt3TrainingConfig cfg;
    struct Bt3TrainingConfig got;

    /* Nothing pending at start. */
    Bt3TrainingMenu_SetPending(-1);
    CHECK(Bt3TrainingMenu_Pending() == -1);
    CHECK(Bt3TrainingMenu_Take(&cfg) == 0);

    /* Set a real drill: Pending reports it, Take returns it and clears it. */
    Bt3TrainingMenu_SetPending(1);
    CHECK(Bt3TrainingMenu_Pending() == 1);
    CHECK(Bt3TrainingMenu_Take(&got) == 1);
    CHECK(got.target_input == BT3_TRAIN_GUARD);
    CHECK(Bt3TrainingMenu_Pending() == -1);
    /* Taken once only. */
    CHECK(Bt3TrainingMenu_Take(&cfg) == 0);

    /* An out-of-range id clears rather than sticks. */
    Bt3TrainingMenu_SetPending(Bt3TrainingMenu_DrillCount());
    CHECK(Bt3TrainingMenu_Pending() == -1);
}

int main(void) {
    test_catalog();
    test_pending();
    if (sFailed) { fprintf(stderr, "training menu FAILED\n"); return 1; }
    printf("training menu OK\n");
    return 0;
}