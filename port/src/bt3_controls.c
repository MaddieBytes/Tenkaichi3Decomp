/* Control schemes (SZ Classic / Standard) as a key config. See port/include/bt3_controls.h.
 *
 * The game already maps physical buttons to actions through SaveData.key (an array over
 * Circle, Cross, Square, Triangle, L1, L2, R1, R2), so a scheme is just a different key
 * array. Classic is the BT3 default; Standard moves guard to R1, charge to R2 and
 * ascend/descend to L1/L2, keeping rush (Square), blast (Triangle) and dash (Cross).
 *
 * Pure: no game memory, unit-tested by port/tests/controls/test_controls.c. */
#include <string.h>
#include "bt3_controls.h"

/* Action index -> battle button bit (include/battle/btl_input.h: BTLB_*). The names come
 * from the default layout: action 0 Square rush, 1 Cross dash, 2 Circle guard, 3 Triangle
 * blast, 4 L1 lock-on, 5 L2 charge, 6 R1 ascend, 7 R2 descend. */
static const uint32_t kActionBit[8] = {
    0x00000008u, /* action 0: BTLB_RUSH     (Square) */
    0x00000002u, /* action 1: BTLB_DASH     (Cross) */
    0x00000001u, /* action 2: BTLB_GUARD    (Circle) */
    0x00000004u, /* action 3: BTLB_BLAST    (Triangle) */
    0x00004000u, /* action 4: BTLB_LOCKON   (L1) */
    0x00000200u, /* action 5: BTLB_CHARGE   (L2) */
    0x00000800u, /* action 6: BTLB_ASCEND   (R1) */
    0x00001000u  /* action 7: BTLB_DESCEND  (R2) */
};

/* BT3's default (docs/systems/input.md): Circle guard, L1 lock-on, L2 charge, R1 ascend,
 * R2 descend. That is SZ Classic. */
static const int kClassicKey[8] = { 2, 1, 0, 3, 4, 5, 6, 7 };
/* SZ Standard: guard R1, charge R2, ascend L1, descend L2; rush/blast/dash unchanged;
 * Circle keeps lock-on (Perception is a separate combo, not an action button). */
static const int kStandardKey[8] = { 4, 1, 0, 3, 6, 7, 2, 5 };

void Bt3Controls_KeyConfig(int scheme, int key[8]) {
    if (!key) return;
    memcpy(key, scheme == BT3_CONTROLS_STANDARD ? kStandardKey : kClassicKey, sizeof kClassicKey);
}

uint32_t Bt3Controls_Remap(int scheme, uint32_t physical) {
    int key[8];
    uint32_t out = 0;
    int i;

    Bt3Controls_KeyConfig(scheme, key);
    for (i = 0; i < 8; i++) {
        if (physical & (1u << i)) out |= kActionBit[key[i] & 7];
    }
    return out;
}

uint32_t Bt3Controls_Combo(int scheme, uint32_t physical, int rsDown, int dpadHeld) {
    uint32_t out = 0;
    int charge;

    if (scheme != BT3_CONTROLS_STANDARD) return Bt3Controls_Remap(scheme, physical);

    charge = (physical & BT3_PHYS_R2) != 0;
    if (charge) out |= kActionBit[5];                      /* CHARGE (R2) */
    if (!charge && (physical & BT3_PHYS_R1)) out |= kActionBit[2]; /* GUARD (R1; while charging, GUARD is the skill trigger) */
    if (physical & BT3_PHYS_L1) out |= kActionBit[6];      /* ASCEND (L1) */
    if (physical & BT3_PHYS_L2) out |= kActionBit[7];      /* DESCEND (L2) */
    if (physical & BT3_PHYS_CROSS) out |= kActionBit[1];   /* DASH (Cross) */

    if (charge) {
        /* Super (Square, Triangle) and Ultimate (Circle) are charged Blasts. */
        if (physical & (BT3_PHYS_SQUARE | BT3_PHYS_TRIANGLE | BT3_PHYS_CIRCLE)) {
            out |= kActionBit[3]; /* BLAST */
        } else if (dpadHeld) {
            out |= kActionBit[2]; /* GUARD: Skills are R2 + D-pad, BT3's skill is charge + guard */
        }
    } else {
        if (physical & BT3_PHYS_TRIANGLE) out |= kActionBit[3]; /* BLAST (ki blast) */
        if (physical & BT3_PHYS_SQUARE) out |= kActionBit[0];   /* RUSH */
        if (physical & BT3_PHYS_CIRCLE) out |= kActionBit[4];   /* LOCKON */
    }

    if (rsDown) out |= 0x00002000u; /* R3 (Revenge Counter) */
    return out;
}