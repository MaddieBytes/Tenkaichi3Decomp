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
    int smashCharge;     /* frames of held Square for a Smash */
    int powerCharge;     /* frames for a full Power Smash */
    int maxChain;        /* most Square taps in a Rush Chain (SZ: 4) */
    int followupFrames;  /* how long a follow-up (after a launcher / Assault) stays open */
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
    BT3_OFFENSE_ASSAULT,      /* X + Square: Vanishing Assault */
    BT3_OFFENSE_VANISHING_ATTACK, /* Triangle after an Assault / launcher: send the opponent */
    BT3_OFFENSE_LIGHTNING_ATTACK, /* Circle when a follow-up is possible: down to the ground */
    BT3_OFFENSE_DRAGON_HOMING,    /* X + Square during a follow-up: chase */
    BT3_OFFENSE_BURST_METEOR,     /* Triangle + Square after a Z-Burst Dash */
    BT3_OFFENSE_DRAGON_DASH_ATTACK /* Square during a Dragon Dash */
};

typedef struct Bt3OffenseState {
    int chain;          /* Square taps since the last reset, 0..maxChain */
    int chargeFrames;   /* frames Square has been held */
    int prevSquareHeld; /* last frame's Square, to see press / release / hold */
    int followup;       /* frames a follow-up stays open; 0 none */
} Bt3OffenseState;

void Bt3Offense_Reset(Bt3OffenseState *s);

typedef struct Bt3OffenseInput {
    int squareHeld;      /* Square down this frame */
    int trianglePressed;
    int circlePressed;
    int dashPressed;     /* X pressed this frame */
    int upHeld;
    int downHeld;
    int zBurstReady;     /* a Z-Burst Dash just happened (Burst Meteor window) */
    int dragonDashActive; /* in a Dragon Dash (Square is a Dash Attack) */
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