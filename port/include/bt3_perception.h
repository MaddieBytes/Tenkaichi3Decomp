#ifndef BT3_PERCEPTION_H
#define BT3_PERCEPTION_H

/* Perception / Sonic Sway, the defensive Read, as a pure decision (SZ-inspired). SZ's rules, per the
 * official guide: "Super Perception" is a Read held [Circle] that counters before the hit and costs Ki
 * or a skill count; used at the last moment against a Rush it triggers a "Sonic Sway" (a dodge + counter
 * that also drains the opponent's Ki); it also counters some Blasts, at 2 skill count.
 *
 * BT3 has no Perception — this is new logic on top of the guard/counter code. Here it is only the
 * DECISION: given a held Read, the incoming attack and the resources, does a Read land, and what does it
 * spend. The numbers are DATA (Bt3PerceptionParams, placeholders until SZ's UE values are extracted; see
 * docs/port/gameplay_port.md "Data"). Wiring it into the battle (consume the input, set the counter
 * action, drain the opponent's Ki for a Sway) is a later step. Pure: no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Bt3PerceptionParams {
    int window;         /* frames before impact a Read lands (Super Perception) */
    int swayWindow;     /* the tighter last-moment window for Sonic Sway (<= window) */
    int kiCost;         /* Ki a Read may be paid with (when enough is held) */
    int skillCost;      /* skill count a Read / Sway costs (when paid in skill) */
    int blastSkillCost; /* skill count to Read a Blast */
} Bt3PerceptionParams;

void Bt3Perception_DefaultParams(Bt3PerceptionParams *p);

enum Bt3PerceptionResult {
    BT3_PERCEPTION_NONE = 0,
    BT3_PERCEPTION_READ,   /* Super Perception: the hit is countered */
    BT3_PERCEPTION_SWAY    /* Sonic Sway: last-moment Read against a Rush */
};

enum Bt3PerceptionAttack {
    BT3_PERCEPTION_ATK_NONE = 0,
    BT3_PERCEPTION_ATK_MELEE, /* a Rush / hand-to-hand hit (the Sway candidate) */
    BT3_PERCEPTION_ATK_BLAST  /* a Ki blast / super */
};

typedef struct Bt3PerceptionInput {
    int readHeld;       /* the Read input is held this frame (Circle) */
    int attack;         /* BT3_PERCEPTION_ATK_* currently incoming */
    int framesToImpact; /* frames until it lands; < 0 when nothing is incoming */
    int ki;             /* the defender's Ki */
    int skillCount;     /* the defender's skill count */
} Bt3PerceptionInput;

/* What a Read would spend. Both zero for BT3_PERCEPTION_NONE. */
typedef struct Bt3PerceptionSpend {
    int ki;
    int skill;
} Bt3PerceptionSpend;

/* Decide a Read. p may be NULL for the defaults; in must be non-NULL; spend may be NULL. Returns a
 * BT3_PERCEPTION_* result and fills *spend. Pure. */
int Bt3Perception_Evaluate(const Bt3PerceptionParams *p, const Bt3PerceptionInput *in,
                           Bt3PerceptionSpend *spend);

#ifdef __cplusplus
}
#endif

#endif