#ifndef BT3_SPARKING_H
#define BT3_SPARKING_H

/* Sparking Mode gauge and state. SZ's real rules (official beginner guide, guides):
 *   - The Ki gauge fills by charging and slightly by landing hand-to-hand combos.
 *   - The Sparking gauge is filled by CHARGING (hold Ki Charge) once the Ki gauge is maxed; it is
 *     not filled by combat. Entering Sparking also needs at least one skill point.
 *   - Sparking drains over time and ends on depletion or after the Ultimate Blast; it unlocks the
 *     Ultimate Blast, unguardable attacks, a longer rush, super movement and ki-blast stun immunity.
 * BT3's Max Power already matches the shape: hold charge (action 0x37) to fill the 0..30000 gauge,
 * then flag 6 (powered-up) on the spend. See docs/port/gameplay_port.md "Mechanic 1". This models the
 * gauge/enter/drain decision; the combo->Ki fill is a separate gauge and not modelled here.
 *
 * Pure: no game memory. The numbers are placeholders: SZ's real rates are UE5 Blueprint variables to
 * extract (docs/port/gameplay_port.md "Data"), so keep them data, not logic. The state machine is what
 * the tests pin. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    BT3_SPARK_MAX          = 30000, /* the full gauge, as BT3's maxPower */
    BT3_SPARK_FILL_CHARGE  = 100,   /* per frame holding ki charge */
    BT3_SPARK_DRAIN        = 30     /* per frame while active (30000 / 30 = 1000 frames) */
};

typedef struct Bt3Sparking {
    int gauge;  /* 0..BT3_SPARK_MAX */
    int active; /* 1 while Sparking */
} Bt3Sparking;

void Bt3Sparking_Reset(Bt3Sparking *s);

/* One frame. chargeHeld = ki charge held; hasStock = a skill point / blast stock is available to
 * enter Sparking. Returns active (1/0). Pure. */
int Bt3Sparking_Update(Bt3Sparking *s, int chargeHeld, int hasStock);

int Bt3Sparking_Active(const Bt3Sparking *s);
int Bt3Sparking_Gauge(const Bt3Sparking *s);

#ifdef __cplusplus
}
#endif

#endif