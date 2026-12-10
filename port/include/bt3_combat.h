#ifndef BT3_COMBAT_H
#define BT3_COMBAT_H

/* The SZ combat state machine: one call per fighter per frame that resolves the SZ-specific action from the
 * frame's input and the fight's context, and owns the per-fighter state the individual decisions need. It
 * ties together the pieces: Sparking (bt3_sparking.h), Perception/Sonic Sway (bt3_perception.h), Revenge /
 * Super Counter (bt3_counters.h), High-Speed Evasion / Step-in Sway (bt3_evasion.h), and the offensive combos
 * (bt3_offense.h). It does not touch game memory and holds no pointers into it.
 *
 * Priority in a frame: a defensive reaction to an incoming hit wins (Super > Revenge > Read/Sway > Evasion);
 * otherwise the offensive decision; otherwise the frame Sparking Mode begins. Sparking's gauge is updated every
 * frame regardless (it fills by charging). Numbers are DATA (the sub-params), placeholders until SZ's values.
 * This is the seam a battle calls; wiring it is later. Pure: no game memory. */

#include <stdint.h>
#include "bt3_sparking.h"
#include "bt3_perception.h"
#include "bt3_counters.h"
#include "bt3_evasion.h"
#include "bt3_offense.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Which group a frame's action came from; `action` is then one of that group's enums. */
enum Bt3CombatCategory {
    BT3_COMBAT_NONE = 0,
    BT3_COMBAT_DEFENSE, /* action is a BT3_COUNTER_* / BT3_PERCEPTION_* / BT3_EVASION_* value */
    BT3_COMBAT_OFFENSE, /* action is a BT3_OFFENSE_* value */
    BT3_COMBAT_SPARKING /* Sparking Mode began this frame */
};

typedef struct Bt3CombatParams {
    Bt3SparkingParams sparking;
    Bt3PerceptionParams perception;
    Bt3CounterParams counters;
    Bt3EvasionParams evasion;
    Bt3OffenseParams offense;
} Bt3CombatParams;

void Bt3Combat_DefaultParams(Bt3CombatParams *p);

typedef struct Bt3CombatState {
    Bt3Sparking sparking; /* the Sparking gauge and whether it is active */
    Bt3OffenseState offense;
} Bt3CombatState;

void Bt3Combat_Reset(Bt3CombatState *s);

typedef struct Bt3CombatInput {
    /* buttons this frame */
    int squareHeld;
    int trianglePressed;
    int circlePressed;
    int dashPressed;    /* X */
    int upHeld;
    int downHeld;
    int zBurstReady;      /* a Z-Burst Dash just happened */
    int dragonDashActive; /* in a Dragon Dash */
    int readHeld;       /* Perception: Circle */
    int revengePressed; /* R3 */
    int superPressed;   /* Up + Square */
    int evadePressed;   /* R1 */
    int framesSinceStep;
    int chargeHeld;     /* Ki charge */
    /* context from the fight */
    int attack;          /* BT3_PERCEPTION_ATK_*: the incoming hit, if any */
    int framesToImpact;  /* frames until it lands; < 0 when nothing is incoming */
    int ki;
    int skillCount;
    int hasStock;        /* a skill point / blast stock is available to enter Sparking */
} Bt3CombatInput;

typedef struct Bt3CombatResult {
    int category;        /* BT3_COMBAT_* */
    int action;          /* an enum value of the category's group; 0 when none */
    int chain;           /* for a Rush finisher: the chain length used */
    int kiSpent;
    int skillSpent;
    int sparkingActive;  /* the Sparking gauge state after this frame */
    int sparkingStarted; /* 1 on the frame Sparking Mode begins */
} Bt3CombatResult;

/* One frame. p may be NULL for defaults; st/in must be non-NULL; r may be NULL. Updates the state. Pure. */
void Bt3Combat_Update(const Bt3CombatParams *p, Bt3CombatState *st, const Bt3CombatInput *in,
                      Bt3CombatResult *r);

#ifdef __cplusplus
}
#endif

#endif