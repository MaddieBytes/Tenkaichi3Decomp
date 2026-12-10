/* The SZ combat state machine. See port/include/bt3_combat.h and docs/port/gameplay_port.md "The combat
 * state machine". Pure: no game memory; unit-tested by port/tests/combat. */
#include "bt3_combat.h"

void Bt3Combat_DefaultParams(Bt3CombatParams *p) {
    if (!p) return;
    Bt3Sparking_DefaultParams(&p->sparking);
    Bt3Perception_DefaultParams(&p->perception);
    Bt3Counters_DefaultParams(&p->counters);
    Bt3Evasion_DefaultParams(&p->evasion);
    Bt3Offense_DefaultParams(&p->offense);
}

void Bt3Combat_Reset(Bt3CombatState *s) {
    if (!s) return;
    Bt3Sparking_Reset(&s->sparking);
    Bt3Offense_Reset(&s->offense);
}

void Bt3Combat_Update(const Bt3CombatParams *p, Bt3CombatState *st, const Bt3CombatInput *in,
                      Bt3CombatResult *r) {
    Bt3CombatParams d;
    int wasActive, handled = 0;

    if (r) {
        r->category = BT3_COMBAT_NONE;
        r->action = 0;
        r->chain = 0;
        r->kiSpent = 0;
        r->skillSpent = 0;
        r->sparkingActive = 0;
        r->sparkingStarted = 0;
    }
    if (!st || !in) return;
    if (!p) {
        Bt3Combat_DefaultParams(&d);
        p = &d;
    }

    /* Sparking fills by charging every frame; note the frame it begins. */
    wasActive = Bt3Sparking_Active(&st->sparking);
    Bt3Sparking_Update(&st->sparking, &p->sparking, in->chargeHeld, in->hasStock);
    if (r) {
        r->sparkingActive = Bt3Sparking_Active(&st->sparking);
        r->sparkingStarted = (!wasActive && r->sparkingActive) ? 1 : 0;
    }

    /* 1. Defensive reactions to an incoming hit. Counters (Super, then Revenge) first. */
    {
        Bt3CounterInput ci;
        Bt3CounterSpend cs;
        int cr;

        ci.revengePressed = in->revengePressed;
        ci.superPressed = in->superPressed;
        ci.framesToImpact = in->framesToImpact;
        ci.skillCount = in->skillCount;
        cr = Bt3Counters_Evaluate(&p->counters, &ci, &cs);
        if (cr != BT3_COUNTER_NONE) {
            if (r) { r->category = BT3_COMBAT_DEFENSE; r->action = cr; r->skillSpent = cs.skill; }
            handled = 1;
        }
    }
    if (!handled) {
        Bt3PerceptionInput pi;
        Bt3PerceptionSpend ps;
        int pr;

        pi.readHeld = in->readHeld;
        pi.attack = in->attack;
        pi.framesToImpact = in->framesToImpact;
        pi.ki = in->ki;
        pi.skillCount = in->skillCount;
        pr = Bt3Perception_Evaluate(&p->perception, &pi, &ps);
        if (pr != BT3_PERCEPTION_NONE) {
            if (r) { r->category = BT3_COMBAT_DEFENSE; r->action = pr; r->kiSpent = ps.ki; r->skillSpent = ps.skill; }
            handled = 1;
        }
    }
    if (!handled) {
        Bt3EvasionInput ei;
        int er;

        ei.evadePressed = in->evadePressed;
        ei.framesSinceStep = in->framesSinceStep;
        ei.framesToImpact = in->framesToImpact;
        er = Bt3Evasion_Evaluate(&p->evasion, &ei);
        if (er != BT3_EVASION_NONE) {
            if (r) { r->category = BT3_COMBAT_DEFENSE; r->action = er; }
            handled = 1;
        }
    }

    /* 2. Otherwise the offensive decision. */
    if (!handled) {
        Bt3OffenseInput oi;
        Bt3OffenseResult ores;

        oi.squareHeld = in->squareHeld;
        oi.trianglePressed = in->trianglePressed;
        oi.circlePressed = in->circlePressed;
        oi.dashPressed = in->dashPressed;
        oi.upHeld = in->upHeld;
        oi.downHeld = in->downHeld;
        oi.zBurstReady = in->zBurstReady;
        oi.dragonDashActive = in->dragonDashActive;
        Bt3Offense_Decide(&p->offense, &st->offense, &oi, &ores);
        if (ores.action != BT3_OFFENSE_NONE) {
            if (r) { r->category = BT3_COMBAT_OFFENSE; r->action = ores.action; r->chain = ores.chain; }
            handled = 1;
        }
    }

    /* 3. Otherwise, the frame Sparking Mode begins. */
    if (!handled && r && r->sparkingStarted) {
        r->category = BT3_COMBAT_SPARKING;
    }
}