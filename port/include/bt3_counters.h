#ifndef BT3_COUNTERS_H
#define BT3_COUNTERS_H

/* Revenge Counter and Super Counter, the two reversal decisions beside Perception (bt3_perception.h).
 * SZ's rules, per the official guide:
 *   - Revenge Counter: press [R3]; consumes a Skill Count and is "an effective response to any type of
 *     attack", usable even while being attacked (so not a timing window - it is the resource).
 *   - Super Counter: press [Up + Square]; effective against almost any attack, usable even while being hit
 *     or from behind, but with "extremely precise timing" (a very tight window, no skill cost stated).
 *
 * BT3 has counters but not these; this is the DECISION only. Numbers are DATA (Bt3CounterParams,
 * placeholders until SZ's UE values). Wiring (start the counter action, spend the skill) is a later step.
 * Pure: no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Bt3CounterParams {
    int revengeSkillCost; /* skill count a Revenge Counter spends */
    int superWindow;      /* frames before impact a Super Counter lands (very tight) */
} Bt3CounterParams;

void Bt3Counters_DefaultParams(Bt3CounterParams *p);

enum Bt3CounterResult {
    BT3_COUNTER_NONE = 0,
    BT3_COUNTER_REVENGE, /* Revenge Counter (R3) */
    BT3_COUNTER_SUPER    /* Super Counter (Up + Square) */
};

typedef struct Bt3CounterInput {
    int revengePressed;  /* R3 pressed this frame */
    int superPressed;    /* Up + Square pressed this frame */
    int framesToImpact;  /* frames until the incoming hit lands; < 0 when nothing is incoming */
    int skillCount;      /* the defender's skill count */
} Bt3CounterInput;

typedef struct Bt3CounterSpend {
    int skill;
} Bt3CounterSpend;

/* Decide a reversal. p may be NULL for defaults; in must be non-NULL; spend may be NULL. Pure.
 * Super Counter wins when both are pressed and it lands inside its window. */
int Bt3Counters_Evaluate(const Bt3CounterParams *p, const Bt3CounterInput *in, Bt3CounterSpend *spend);

#ifdef __cplusplus
}
#endif

#endif