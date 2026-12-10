#ifndef BT3_SPARKING_H
#define BT3_SPARKING_H

/* Sparking Mode gauge and state, the pure decision that drives BT3's Max Power. BT3 already enters a
 * powered-up mode (flag 6) when its +0x1C gauge fills by charging; see docs/port/gameplay_port.md
 * "Mechanic 1". This models SZ's Sparking: the gauge also fills from combat, the mode drains over
 * time, and it needs a blast stock. The numbers are placeholders to tune; the state machine is what
 * the tests pin. Pure: no game memory. Wiring drives BtlMember_AddMaxPower / BtlCtrl_SetMaxPower. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* BT3's +0x1C gauge is 0..30000 (btl_char_member.h:18); the rest are tunable rates. */
enum {
    BT3_SPARK_MAX         = 30000, /* the full gauge, as BT3's maxPower */
    BT3_SPARK_FILL_CHARGE = 100,   /* per frame holding ki charge */
    BT3_SPARK_FILL_HIT    = 500,   /* per hit landed */
    BT3_SPARK_FILL_TAKEN  = 250,   /* per hit taken */
    BT3_SPARK_DRAIN       = 30     /* per frame while active (30000 / 30 = 1000 frames) */
};

typedef struct Bt3Sparking {
    int gauge;  /* 0..BT3_SPARK_MAX */
    int active; /* 1 while Sparking */
} Bt3Sparking;

void Bt3Sparking_Reset(Bt3Sparking *s);

/* One frame. chargeHeld = ki charge held this frame; hitsDealt / hitsTaken = hits this frame;
 * hasStock = a blast stock is available to start Sparking. Returns active (1/0). Pure. */
int Bt3Sparking_Update(Bt3Sparking *s, int chargeHeld, int hitsDealt, int hitsTaken, int hasStock);

int Bt3Sparking_Active(const Bt3Sparking *s);
int Bt3Sparking_Gauge(const Bt3Sparking *s);

/* Enables the combat-fill wiring (the SZ delta over BT3's charge-only fill). Set once at match
 * start from the sparking_mode setting; BT3 already owns the gauge, entry, drain and exit. */
void Bt3Sparking_SetEnabled(int on);
int Bt3Sparking_Enabled(void);

#ifdef __cplusplus
}
#endif

#endif