#ifndef BT3_CONTROLS_H
#define BT3_CONTROLS_H

/* Control schemes, modelled on Sparking ZERO's two selectable styles. SZ Classic is
 * BT3's own layout (guard Circle, rush Square, blast Triangle, dash Cross, charge L2,
 * ascend / descend R1 / R2), so Classic is the game as it ships. SZ Standard (the
 * modern layout) moves guard to R1, charge to R2, ascend / descend to L1 / L2.
 *
 * The mapping is a key config: which action each physical button produces, in the same
 * form as the game's SaveData.key (include/battle/btl_input.h, docs/systems/input.md).
 * Pure and unit-tested (port/tests/controls). Wiring, the setting and the UI come next;
 * the extra Standard combos (Perception, Revenge Counter, supers, Sonic Sway) are later
 * work, beyond the eight action buttons modelled here. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum Bt3ControlsScheme {
    BT3_CONTROLS_CLASSIC = 0,  /* BT3 native, == SZ Classic */
    BT3_CONTROLS_STANDARD = 1  /* SZ Standard (modern) */
};

/* The physical action buttons, in BT3's key order: Circle, Cross, Square, Triangle,
 * L1, L2, R1, R2 (docs/systems/input.md). Each is one bit of Bt3Controls_Remap's input. */
enum {
    BT3_PHYS_CIRCLE   = 1u << 0,
    BT3_PHYS_CROSS    = 1u << 1,
    BT3_PHYS_SQUARE   = 1u << 2,
    BT3_PHYS_TRIANGLE = 1u << 3,
    BT3_PHYS_L1       = 1u << 4,
    BT3_PHYS_L2       = 1u << 5,
    BT3_PHYS_R1       = 1u << 6,
    BT3_PHYS_R2       = 1u << 7
};

/* The 8-entry key config for a scheme: key[i] is the action (0..7) of physical button i
 * (same order as the BT3_PHYS_* bits). An unknown scheme fills Classic. Pure. */
void Bt3Controls_KeyConfig(int scheme, int key[8]);

/* Map the eight action buttons (BT3_PHYS_*) to the BT3 action bits (BTLB_GUARD, BTLB_RUSH,
 * BTLB_CHARGE, ... in btl_input.h). The caller ORs in the direction / stick / R3 bits
 * separately; this only translates the eight remappable buttons. An unknown scheme uses
 * Classic. Pure: no state, no game memory. */
uint32_t Bt3Controls_Remap(int scheme, uint32_t physical);

/* The full Standard action word including the charge combos and the revenge counter, given the
 * eight action buttons (BT3_PHYS_*), rsDown (right stick pressed down) and dpadHeld (a D-pad
 * direction is held this frame). SZ Standard, per the official guide:
 *   - Super: R2 + Square / R2 + Triangle; Ultimate: R2 + Circle -- these are charged Blasts, so while
 *     CHARGE (R2) is held, Square / Triangle / Circle all mean BLAST (the slot is BT3's);
 *   - Skills: R2 + D-pad -- BT3's skill is charge + guard, so with CHARGE held and no face button a
 *     held D-pad direction adds GUARD (the guard is synthesised);
 *   - otherwise the Standard key layout; right stick down adds R3 (Revenge Counter).
 * SZ's face-button-to-slot split is not reproduced (BT3 picks the technique). Classic returns
 * Bt3Controls_Remap() and no R3. Pure: no state, no game memory. */
uint32_t Bt3Controls_Combo(int scheme, uint32_t physical, int rsDown, int dpadHeld);

#ifdef __cplusplus
}
#endif

#endif