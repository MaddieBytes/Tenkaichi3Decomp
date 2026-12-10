/* High-Speed Evasion / Step-in Sway decision. See port/include/bt3_evasion.h and docs/port/gameplay_port.md
 * "Mechanic 4". Numbers are data (Bt3EvasionParams), placeholders until SZ's UE values. Pure: no game memory;
 * unit-tested by port/tests/evasion. */
#include "bt3_evasion.h"

void Bt3Evasion_DefaultParams(Bt3EvasionParams *p) {
    if (!p) return;
    p->evadeWindow = 4;    /* placeholder: R1 timed before the hit */
    p->stepLinkWindow = 6; /* placeholder: X within this many frames, then R1 */
}

int Bt3Evasion_Evaluate(const Bt3EvasionParams *p, const Bt3EvasionInput *in) {
    Bt3EvasionParams d;

    if (!in) return BT3_EVASION_NONE;
    if (!p) {
        Bt3Evasion_DefaultParams(&d);
        p = &d;
    }
    if (!in->evadePressed) return BT3_EVASION_NONE;

    /* Step-in Sway: the X-then-R1 sequence (a Step was pressed within the link window). */
    if (in->framesSinceStep >= 0 && in->framesSinceStep <= p->stepLinkWindow) {
        return BT3_EVASION_STEP_IN_SWAY;
    }

    /* High-Speed Evasion: R1 right before an incoming hit. */
    if (in->framesToImpact >= 0 && in->framesToImpact <= p->evadeWindow) {
        return BT3_EVASION_HIGH_SPEED;
    }

    return BT3_EVASION_NONE;
}