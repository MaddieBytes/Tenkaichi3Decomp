/* Unit test of the control-scheme key config and remap, without the game.
 *
 *   cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
 *       -Iport/include port/tests/controls/test_controls.c -lm -o controls_test && ./controls_test
 *
 * Ends with "controls OK"; a failed check prints it and exits with 1. */
#include "../../src/bt3_controls.c"

#include <stdio.h>
#include <string.h>

static int sFailed;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); sFailed = 1; } } while (0)

/* Battle action bits (include/battle/btl_input.h). */
enum { B_GUARD = 0x1u, B_DASH = 0x2u, B_BLAST = 0x4u, B_RUSH = 0x8u, B_CHARGE = 0x200u,
       B_ASCEND = 0x800u, B_DESCEND = 0x1000u, B_R3 = 0x2000u, B_LOCKON = 0x4000u };

static void test_keyconfig(void) {
    int key[8];
    static const int classic[8] = {2, 1, 0, 3, 4, 5, 6, 7};
    static const int standard[8] = {4, 1, 0, 3, 6, 7, 2, 5};

    memset(key, 0xAA, sizeof key);
    Bt3Controls_KeyConfig(BT3_CONTROLS_CLASSIC, key);
    CHECK(memcmp(key, classic, sizeof key) == 0);
    Bt3Controls_KeyConfig(BT3_CONTROLS_STANDARD, key);
    CHECK(memcmp(key, standard, sizeof key) == 0);
    /* Unknown scheme falls back to Classic. */
    Bt3Controls_KeyConfig(99, key);
    CHECK(memcmp(key, classic, sizeof key) == 0);
    /* Null is ignored. */
    Bt3Controls_KeyConfig(BT3_CONTROLS_STANDARD, NULL);
}

static void test_remap_classic(void) {
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_CIRCLE) == B_GUARD);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_CROSS) == B_DASH);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_SQUARE) == B_RUSH);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_TRIANGLE) == B_BLAST);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_L1) == B_LOCKON);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_L2) == B_CHARGE);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_R1) == B_ASCEND);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_R2) == B_DESCEND);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, 0) == 0);
}

static void test_remap_standard(void) {
    /* The Standard moves: guard R1, charge R2, ascend L1, descend L2. */
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_R1) == B_GUARD);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_R2) == B_CHARGE);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_L1) == B_ASCEND);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_L2) == B_DESCEND);
    /* Unchanged: rush, blast, dash, and Circle keeps lock-on. */
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_SQUARE) == B_RUSH);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_TRIANGLE) == B_BLAST);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_CROSS) == B_DASH);
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_CIRCLE) == B_LOCKON);
}

static void test_remap_combos(void) {
    /* Two buttons OR their action bits. */
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_SQUARE | BT3_PHYS_TRIANGLE) == (B_RUSH | B_BLAST));
    CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, BT3_PHYS_R1 | BT3_PHYS_SQUARE) == (B_GUARD | B_RUSH));
    /* Every button at once sets every action bit (a permutation: same set under both schemes). */
    {
        uint32_t all = BT3_PHYS_CIRCLE | BT3_PHYS_CROSS | BT3_PHYS_SQUARE | BT3_PHYS_TRIANGLE |
                       BT3_PHYS_L1 | BT3_PHYS_L2 | BT3_PHYS_R1 | BT3_PHYS_R2;
        uint32_t want = B_GUARD | B_DASH | B_BLAST | B_RUSH | B_LOCKON | B_CHARGE | B_ASCEND | B_DESCEND;
        CHECK(Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, all) == want);
        CHECK(Bt3Controls_Remap(BT3_CONTROLS_STANDARD, all) == want);
    }
    /* Unknown scheme uses Classic. */
    CHECK(Bt3Controls_Remap(99, BT3_PHYS_CIRCLE) == B_GUARD);
}

static void test_combo(void) {
    /* Classic has no combos: exactly the base remap, no R3, dpad ignored. */
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_CLASSIC, BT3_PHYS_SQUARE, 1, 0) == B_RUSH);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_CLASSIC, BT3_PHYS_R2 | BT3_PHYS_SQUARE, 0, 1) ==
          Bt3Controls_Remap(BT3_CONTROLS_CLASSIC, BT3_PHYS_R2 | BT3_PHYS_SQUARE));
    CHECK((Bt3Controls_Combo(BT3_CONTROLS_CLASSIC, 0, 1, 0) & B_R3) == 0);

    /* Standard, no charge: Square rush, Circle lock-on, R1 guard, L1/L2 shoulders, Cross dash. */
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_SQUARE, 0, 0) == B_RUSH);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_CIRCLE, 0, 0) == B_LOCKON);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R1, 0, 0) == B_GUARD);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_L1, 0, 0) == B_ASCEND);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_L2, 0, 0) == B_DESCEND);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_CROSS, 0, 0) == B_DASH);

    /* Charged Supers (Square/Triangle) and Ultimate (Circle) are all Blasts. */
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2 | BT3_PHYS_SQUARE, 0, 0) == (B_CHARGE | B_BLAST));
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2 | BT3_PHYS_TRIANGLE, 0, 0) == (B_CHARGE | B_BLAST));
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2 | BT3_PHYS_CIRCLE, 0, 0) == (B_CHARGE | B_BLAST));

    /* Skills are R2 + D-pad: with no face button, a held D-pad adds GUARD (charge + guard). */
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2, 0, 1) == (B_CHARGE | B_GUARD));
    /* A face button wins over the D-pad: a Super, not a Skill. */
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2 | BT3_PHYS_SQUARE, 0, 1) == (B_CHARGE | B_BLAST));
    /* Charging with nothing else is just CHARGE; R1 while charging is not a guard (it is the skill
       trigger), so it stays CHARGE only. */
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2, 0, 0) == B_CHARGE);
    CHECK(Bt3Controls_Combo(BT3_CONTROLS_STANDARD, BT3_PHYS_R2 | BT3_PHYS_R1, 0, 0) == B_CHARGE);

    /* Revenge Counter: right stick down adds R3. */
    CHECK((Bt3Controls_Combo(BT3_CONTROLS_STANDARD, 0, 1, 0) & B_R3) != 0);
    CHECK((Bt3Controls_Combo(BT3_CONTROLS_STANDARD, 0, 0, 0) & B_R3) == 0);
}

int main(void) {
    test_keyconfig();
    test_remap_classic();
    test_remap_standard();
    test_remap_combos();
    test_combo();
    if (sFailed) { fprintf(stderr, "controls FAILED\n"); return 1; }
    printf("controls OK\n");
    return 0;
}