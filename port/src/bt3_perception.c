/* Perception / Sonic Sway decision. See port/include/bt3_perception.h and docs/port/gameplay_port.md
 * "Mechanic 2: Perception / Sonic Sway". Numbers are data (Bt3PerceptionParams), placeholders until SZ's
 * UE values are extracted. Pure: no game memory; unit-tested by port/tests/perception. */
#include "bt3_perception.h"

void Bt3Perception_DefaultParams(Bt3PerceptionParams *p) {
    if (!p) return;
    p->window = 8;         /* placeholder: SZ's window is UE data */
    p->swayWindow = 3;     /* placeholder: a tighter last-moment window */
    p->kiCost = 10000;     /* placeholder (Ki gauge is 0..100000) */
    p->skillCost = 1;      /* a skill count */
    p->blastSkillCost = 2; /* a Blast Read costs 2 skill count */
}

int Bt3Perception_Evaluate(const Bt3PerceptionParams *p, const Bt3PerceptionInput *in,
                           Bt3PerceptionSpend *spend) {
    Bt3PerceptionParams d;

    if (spend) {
        spend->ki = 0;
        spend->skill = 0;
    }
    if (!in) return BT3_PERCEPTION_NONE;
    if (!p) {
        Bt3Perception_DefaultParams(&d);
        p = &d;
    }
    if (!in->readHeld || in->attack == BT3_PERCEPTION_ATK_NONE || in->framesToImpact < 0) {
        return BT3_PERCEPTION_NONE;
    }

    /* A Blast is Read for skill count, and only inside the Read window. */
    if (in->attack == BT3_PERCEPTION_ATK_BLAST) {
        if (in->framesToImpact <= p->window && in->skillCount >= p->blastSkillCost) {
            if (spend) spend->skill = p->blastSkillCost;
            return BT3_PERCEPTION_READ;
        }
        return BT3_PERCEPTION_NONE;
    }

    /* A melee / Rush: the last-moment window is a Sonic Sway, paid in skill count. */
    if (in->framesToImpact <= p->swayWindow && in->skillCount >= p->skillCost) {
        if (spend) spend->skill = p->skillCost;
        return BT3_PERCEPTION_SWAY;
    }

    /* Inside the wider window: a Super Perception, paid in Ki if there is enough, else in skill. */
    if (in->framesToImpact <= p->window) {
        if (in->ki >= p->kiCost) {
            if (spend) spend->ki = p->kiCost;
            return BT3_PERCEPTION_READ;
        }
        if (in->skillCount >= p->skillCost) {
            if (spend) spend->skill = p->skillCost;
            return BT3_PERCEPTION_READ;
        }
    }
    return BT3_PERCEPTION_NONE;
}