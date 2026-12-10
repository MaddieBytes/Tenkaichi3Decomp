#ifndef BT3_EVASION_H
#define BT3_EVASION_H

/* High-Speed Evasion and Step-in Sway, the dodges beside Perception and the counters. SZ's rules, per the
 * official guide:
 *   - High-Speed Evasion: press [R1] right before some attacks, evading and creating a chance to counter.
 *   - Step-in Sway: press [X] and then [R1], an attack evasion.
 *   - Step / Short Dash: [X] on its own (movement, handled elsewhere).
 * BT3 has evasions (the vanishing step); this is the DECISION for the SZ inputs only. Numbers are DATA
 * (Bt3EvasionParams, placeholders until SZ's UE values). Wiring is a later step. Pure: no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Bt3EvasionParams {
    int evadeWindow;    /* frames before impact a High-Speed Evasion lands */
    int stepLinkWindow; /* frames after a Step that R1 becomes a Step-in Sway */
} Bt3EvasionParams;

void Bt3Evasion_DefaultParams(Bt3EvasionParams *p);

enum Bt3EvasionResult {
    BT3_EVASION_NONE = 0,
    BT3_EVASION_HIGH_SPEED,   /* timed R1 */
    BT3_EVASION_STEP_IN_SWAY  /* X, then R1 */
};

typedef struct Bt3EvasionInput {
    int evadePressed;    /* R1 pressed this frame */
    int framesSinceStep; /* frames since the last Step (X) press; < 0 when there was none */
    int framesToImpact;  /* frames until the incoming hit; < 0 when nothing is incoming */
} Bt3EvasionInput;

/* Decide a dodge. p may be NULL for the defaults; in must be non-NULL. A Step-in Sway (the X-then-R1
 * sequence) takes priority over a timed High-Speed Evasion. Pure. */
int Bt3Evasion_Evaluate(const Bt3EvasionParams *p, const Bt3EvasionInput *in);

#ifdef __cplusplus
}
#endif

#endif