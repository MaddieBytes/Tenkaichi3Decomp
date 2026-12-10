/* SZ offensive combo decision. See port/include/bt3_offense.h and docs/port/gameplay_port.md "Mechanic 5".
 * Numbers are data (Bt3OffenseParams), placeholders until SZ's UE values. Pure: no game memory; unit-tested
 * by port/tests/offense. */
#include "bt3_offense.h"

void Bt3Offense_DefaultParams(Bt3OffenseParams *p) {
    if (!p) return;
    p->smashCharge = 8;   /* placeholder */
    p->powerCharge = 30;  /* placeholder */
    p->maxChain = 4;      /* SZ: Square up to 4 times */
}

void Bt3Offense_Reset(Bt3OffenseState *s) {
    if (!s) return;
    s->chain = 0;
    s->chargeFrames = 0;
    s->prevSquareHeld = 0;
}

void Bt3Offense_Decide(const Bt3OffenseParams *p, Bt3OffenseState *s, const Bt3OffenseInput *in,
                       Bt3OffenseResult *r) {
    Bt3OffenseParams d;
    int pressed, released;

    if (r) {
        r->action = BT3_OFFENSE_NONE;
        r->chain = 0;
    }
    if (!s || !in) return;
    if (!p) {
        Bt3Offense_DefaultParams(&d);
        p = &d;
    }

    pressed = in->squareHeld && !s->prevSquareHeld;
    released = !in->squareHeld && s->prevSquareHeld;
    if (pressed) s->chargeFrames = 0;
    if (in->squareHeld) s->chargeFrames++;
    s->prevSquareHeld = in->squareHeld;

    /* X + Square: Vanishing Assault (a dash attack), before the other Square readings. */
    if (in->dashPressed && (in->squareHeld || released)) {
        if (r) r->action = BT3_OFFENSE_ASSAULT;
        return;
    }

    /* Triangle after a chain: a finisher, lifted or slammed by the direction. */
    if (in->trianglePressed && s->chain >= 1) {
        int action = BT3_OFFENSE_FINISHER;
        if (in->upHeld) action = BT3_OFFENSE_LIFT;
        else if (in->downHeld) action = BT3_OFFENSE_GRAND_SLASH;
        if (r) {
            r->action = action;
            r->chain = s->chain;
        }
        s->chain = 0;
        return;
    }

    /* Square released: a charged Smash / Power Smash, else a tap that builds the chain. */
    if (released) {
        if (s->chargeFrames >= p->powerCharge) {
            if (r) r->action = BT3_OFFENSE_POWER_SMASH;
        } else if (s->chargeFrames >= p->smashCharge) {
            if (r) r->action = BT3_OFFENSE_SMASH;
        } else {
            if (s->chain < p->maxChain) s->chain++;
            if (r) {
                r->action = BT3_OFFENSE_RUSH;
                r->chain = s->chain;
            }
        }
        s->chargeFrames = 0;
    }
}