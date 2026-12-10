/* Sparking Mode gauge/state. See port/include/bt3_sparking.h and docs/port/gameplay_port.md
 * "Mechanic 1: Sparking Mode". The numbers are data (Bt3SparkingParams), placeholders until SZ's UE
 * values are extracted. Pure: no game memory; unit-tested by port/tests/sparking. */
#include "bt3_sparking.h"

void Bt3Sparking_DefaultParams(Bt3SparkingParams *p) {
    if (!p) return;
    p->max = 30000;      /* BT3's +0x1C full (btl_char_member.h:18) */
    p->fillCharge = 100; /* placeholder: SZ's rate is UE data */
    p->drain = 30;       /* placeholder */
}

void Bt3Sparking_Reset(Bt3Sparking *s) {
    if (!s) return;
    s->gauge = 0;
    s->active = 0;
}

int Bt3Sparking_Update(Bt3Sparking *s, const Bt3SparkingParams *p, int chargeHeld, int hasStock) {
    Bt3SparkingParams d;

    if (!s) return 0;
    if (!p) {
        Bt3Sparking_DefaultParams(&d);
        p = &d;
    }

    if (s->active) {
        s->gauge -= p->drain;
        if (s->gauge <= 0) {
            s->gauge = 0;
            s->active = 0;
        }
        return s->active;
    }

    if (chargeHeld) {
        s->gauge += p->fillCharge;
        if (s->gauge > p->max) s->gauge = p->max;
    }
    if (s->gauge >= p->max && hasStock) {
        s->gauge = p->max;
        s->active = 1;
    }
    return s->active;
}

int Bt3Sparking_Active(const Bt3Sparking *s) {
    return s ? s->active : 0;
}

int Bt3Sparking_Gauge(const Bt3Sparking *s) {
    return s ? s->gauge : 0;
}