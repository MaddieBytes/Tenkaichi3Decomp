#ifndef BT3_OFFENSE_H
#define BT3_OFFENSE_H

/* SZ offensive combo logic: Rush Chain, Smash / Power Smash, the Lift / Grand Slash launchers, and the
 * Vanishing Assault. SZ's rules, per the official guide:
 *   - Rush Chain: press [Square] 1..4 times, then [Triangle] for a character-dependent finisher.
 *   - Smash Attack: hold [Square] (charge); a full charge is a Power Smash that knocks the opponent back.
 *   - Lift Strike: [Square][Up][Triangle]; Grand Slash: [Square][Down][Triangle].
 *   - Vanishing Assault: [X][Square] (a dash attack).
 * Which finisher a Rush Chain lands is per character (the Rush* variants in the input list); this models the
 * DECISION (a tap builds the chain, a held Square becomes a Smash on release, Triangle after a chain is a
 * finisher), not the character's specific finisher. Numbers are DATA (Bt3OffenseParams, placeholders until
 * SZ's UE values). Pure: no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Bt3OffenseParams {
    int smashCharge; /* frames of held Square for a Smash */
    int powerCharge; /* frames for a full Power Smash */
    int maxChain;    /* most Square taps in a Rush Chain (SZ: 4) */
} Bt3OffenseParams;

void Bt3Offense_DefaultParams(Bt3OffenseParams *p);

enum Bt3OffenseAction {
    BT3_OFFENSE_NONE = 0,
    BT3_OFFENSE_RUSH,        /* a Square tap: one link of the Rush Chain */
    BT3_OFFENSE_SMASH,       /* a charged Square released */
    BT3_OFFENSE_POWER_SMASH, /* a fully charged Square released */
    BT3_OFFENSE_FINISHER,    /* Triangle after a chain: the character's Rush finisher */
    BT3_OFFENSE_LIFT,        /* Square + Up + Triangle */
    BT3_OFFENSE_GRAND_SLASH, /* Square + Down + Triangle */
    BT3_OFFENSE_ASSAULT      /* X + Square: Vanishing Assault */
};

typedef struct Bt3OffenseState {
    int chain;          /* Square taps since the last reset, 0..maxChain */
    int chargeFrames;   /* frames Square has been held */
    int prevSquareHeld; /* last frame's Square, to see press / release / hold */
} Bt3OffenseState;

void Bt3Offense_Reset(Bt3OffenseState *s);

typedef struct Bt3OffenseInput {
    int squareHeld;    /* Square down this frame */
    int trianglePressed;
    int dashPressed;   /* X pressed this frame */
    int upHeld;
    int downHeld;
} Bt3OffenseInput;

typedef struct Bt3OffenseResult {
    int action; /* BT3_OFFENSE_* */
    int chain;  /* the chain length a finisher used */
} Bt3OffenseResult;

/* One frame. p may be NULL for defaults; s/in must be non-NULL; r may be NULL. Updates the state. Pure. */
void Bt3Offense_Decide(const Bt3OffenseParams *p, Bt3OffenseState *s, const Bt3OffenseInput *in,
                       Bt3OffenseResult *r);

#ifdef __cplusplus
}
#endif

#endif