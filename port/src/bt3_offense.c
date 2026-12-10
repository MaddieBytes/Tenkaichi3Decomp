/* SZ offensive combo decision, including the follow-up matrix. See port/include/bt3_offense.h and
 * docs/port/gameplay_port.md "Mechanic 5". Numbers are data (Bt3OffenseParams), placeholders until SZ's UE
 * values. Pure: no game memory; unit-tested by port/tests/offense. */
#include "bt3_offense.h"

void Bt3Offense_DefaultParams(Bt3OffenseParams *p) {
    if (!p) return;
    p->smashCharge = 8;    /* placeholder */
    p->powerCharge = 30;   /* placeholder */
    p->maxChain = 4;       /* SZ: Square up to 4 times */
    p->followupFrames = 30; /* placeholder: how long a follow-up stays open */
}

void Bt3Offense_Reset(Bt3OffenseState *s) {
    if (!s) return;
    s->chain = 0;
    s->chargeFrames = 0;
    s->prevSquareHeld = 0;
    s->followup = 0;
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
    if (s->followup > 0) s->followup--;

    /* Z-Burst Dash: Triangle + Square is a Burst Meteor. */
    if (in->zBurstReady && in->trianglePressed && in->squareHeld) {
        if (r) r->action = BT3_OFFENSE_BURST_METEOR;
        return;
    }
    /* Dragon Dash: Square is a Dragon Dash Attack. */
    if (in->dragonDashActive && pressed) {
        if (r) r->action = BT3_OFFENSE_DRAGON_DASH_ATTACK;
        return;
    }

    /* Follow-up window after a launcher / Vanishing Assault. */
    if (s->followup > 0) {
        if (in->trianglePressed) {
            if (r) r->action = BT3_OFFENSE_VANISHING_ATTACK;
            s->followup = 0;
            return;
        }
        if (in->circlePressed) {
            if (r) r->action = BT3_OFFENSE_LIGHTNING_ATTACK;
            s->followup = 0;
            return;
        }
        if (in->dashPressed && (in->squareHeld || released)) {
            if (r) r->action = BT3_OFFENSE_DRAGON_HOMING;
            s->followup = 0;
            return;
        }
    }

    /* X + Square: Vanishing Assault (a dash attack), before the other Square readings; opens a follow-up. */
    if (in->dashPressed && (in->squareHeld || released)) {
        if (r) r->action = BT3_OFFENSE_ASSAULT;
        s->followup = p->followupFrames;
        return;
    }

    /* Triangle after a chain: a finisher, lifted or slammed by the direction. A launcher opens a follow-up. */
    if (in->trianglePressed && s->chain >= 1) {
        int action = BT3_OFFENSE_FINISHER;
        if (in->upHeld) action = BT3_OFFENSE_LIFT;
        else if (in->downHeld) action = BT3_OFFENSE_GRAND_SLASH;
        if (r) {
            r->action = action;
            r->chain = s->chain;
        }
        if (action == BT3_OFFENSE_LIFT || action == BT3_OFFENSE_GRAND_SLASH) s->followup = p->followupFrames;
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