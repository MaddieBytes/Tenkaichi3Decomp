/* Revenge Counter / Super Counter decision. See port/include/bt3_counters.h and docs/port/gameplay_port.md
 * "Mechanic 3". Numbers are data (Bt3CounterParams), placeholders until SZ's UE values are extracted. Pure:
 * no game memory; unit-tested by port/tests/counters. */
#include "bt3_counters.h"

void Bt3Counters_DefaultParams(Bt3CounterParams *p) {
    if (!p) return;
    p->revengeSkillCost = 1; /* a skill count */
    p->superWindow = 2;      /* placeholder: "extremely precise" */
}

int Bt3Counters_Evaluate(const Bt3CounterParams *p, const Bt3CounterInput *in, Bt3CounterSpend *spend) {
    Bt3CounterParams d;

    if (spend) spend->skill = 0;
    if (!in) return BT3_COUNTER_NONE;
    if (!p) {
        Bt3Counters_DefaultParams(&d);
        p = &d;
    }

    /* Super Counter: a very tight window, no skill cost, works even while hit or from behind (facing is
       not part of this decision). It needs an incoming hit inside the window. */
    if (in->superPressed && in->framesToImpact >= 0 && in->framesToImpact <= p->superWindow) {
        return BT3_COUNTER_SUPER;
    }

    /* Revenge Counter: not a timing window; it is the skill count. */
    if (in->revengePressed && in->skillCount >= p->revengeSkillCost) {
        if (spend) spend->skill = p->revengeSkillCost;
        return BT3_COUNTER_REVENGE;
    }

    return BT3_COUNTER_NONE;
}