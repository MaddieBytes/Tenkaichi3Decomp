#ifndef BT3_SPARKING_H
#define BT3_SPARKING_H

/* Sparking Mode gauge and state. SZ's real rules (official beginner guide, guides):
 *   - The Ki gauge fills by charging and slightly by landing hand-to-hand combos.
 *   - The Sparking gauge is filled by CHARGING (hold Ki Charge) once the Ki gauge is maxed; it is
 *     not filled by combat. Entering Sparking also needs at least one skill point.
 *   - Sparking drains over time and ends on depletion or after the Ultimate Blast; it unlocks the
 *     Ultimate Blast, unguardable attacks, a longer rush, super movement and ki-blast stun immunity.
 * BT3's Max Power already matches the shape: hold charge (action 0x37) to fill the 0..30000 gauge,
 * then flag 6 (powered-up) on the spend. See docs/port/gameplay_port.md "Mechanic 1".
 *
 * The numbers are DATA, not logic: SZ's real rates are UE5 Blueprint variables to extract (docs/port/
 * gameplay_port.md "Data"). Bt3SparkingParams holds them, with DefaultParams for now; a loader
 * replaces them later. The state machine is what the tests pin. Pure: no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The tunable numbers, kept out of the logic so extracted SZ values drop in. */
typedef struct Bt3SparkingParams {
    int max;        /* gauge full (BT3's +0x1C is 30000) */
    int fillCharge; /* per frame holding ki charge */
    int drain;      /* per frame while active (0 or less = never drains) */
} Bt3SparkingParams;

typedef struct Bt3Sparking {
    int gauge;  /* 0..params.max */
    int active; /* 1 while Sparking */
} Bt3Sparking;

/* Fill *p with the built-in defaults (placeholders until SZ's values are extracted). */
void Bt3Sparking_DefaultParams(Bt3SparkingParams *p);

void Bt3Sparking_Reset(Bt3Sparking *s);

/* One frame. chargeHeld = ki charge held; hasStock = a skill point / blast stock is available to enter
 * Sparking. p may be NULL for the defaults. Returns active (1/0). Pure. */
int Bt3Sparking_Update(Bt3Sparking *s, const Bt3SparkingParams *p, int chargeHeld, int hasStock);

int Bt3Sparking_Active(const Bt3Sparking *s);
int Bt3Sparking_Gauge(const Bt3Sparking *s);

#ifdef __cplusplus
}
#endif

#endif