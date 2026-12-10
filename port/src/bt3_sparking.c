/* Sparking Mode gauge/state. See port/include/bt3_sparking.h and docs/port/gameplay_port.md
 * "Mechanic 1: Sparking Mode". The Sparking gauge fills only by charging (SZ); entering needs a skill
 * point / blast stock. Pure: no game memory; unit-tested by port/tests/sparking. */
#include "bt3_sparking.h"

void Bt3Sparking_Reset(Bt3Sparking *s) {
    if (!s) return;
    s->gauge = 0;
    s->active = 0;
}

int Bt3Sparking_Update(Bt3Sparking *s, int chargeHeld, int hasStock) {
    if (!s) return 0;

    if (s->active) {
        s->gauge -= BT3_SPARK_DRAIN;
        if (s->gauge <= 0) {
            s->gauge = 0;
            s->active = 0;
        }
        return s->active;
    }

    if (chargeHeld) {
        s->gauge += BT3_SPARK_FILL_CHARGE;
        if (s->gauge > BT3_SPARK_MAX) s->gauge = BT3_SPARK_MAX;
    }
    if (s->gauge >= BT3_SPARK_MAX && hasStock) {
        s->gauge = BT3_SPARK_MAX;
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