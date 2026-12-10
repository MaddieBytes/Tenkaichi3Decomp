/* Drill catalog and the pending-drill hand-off from the training menu (mode 44)
 * to the lesson battle it launches. See port/include/bt3_training_menu.h.
 *
 * The catalog is the harness's drill vocabulary: each drill is a target input,
 * the judgment to watch, the opponent's behaviour, and the timing/limit. Which
 * lesson runs which drill is a later step; this is the plumbing that carries a
 * drill across the menu -> battle boundary and lets the battle start pick it up.
 *
 * Keep this file in the port's game-source pipeline (port/src/*.c). It touches no
 * game memory; the catalog and the pending id are plain module state. */
#include <string.h>
#include "bt3_training_menu.h"

/* The catalog. Order defines the ids; docs/port/todo.md tracks adding content. */
static const struct Bt3TrainingConfig kDrills[] = {
    /* 0 free play: no drill condition, gauge recovery on */
    { 0u, ~0u, BT3_DUMMY_IDLE, 1, 0, 0 },
    /* 1 guard: the player guards, the opponent attacks */
    { BT3_TRAIN_GUARD, BT3_JUDGE_GUARD_CRASH, BT3_DUMMY_ATTACK, 1, 0, 0 },
    /* 2 vanish: the player vanishes, the opponent attacks */
    { BT3_TRAIN_VANISH, BT3_JUDGE_ACTION_AVOID, BT3_DUMMY_ATTACK, 1, 0, 0 },
    /* 3 ki blast: the player fires a blast at an idle opponent */
    { BT3_TRAIN_BLAST, BT3_JUDGE_ATTACK_HITS, BT3_DUMMY_IDLE, 1, 0, 0 },
    /* 4 timed guard (the Z-Counter shape): guard inside the opponent's attack window */
    { BT3_TRAIN_GUARD, BT3_JUDGE_GUARD_CRASH, BT3_DUMMY_ATTACK, 1, 0, 8 },
};

#define DRILL_COUNT ((int)(sizeof kDrills / sizeof kDrills[0]))

/* Display names, same order as kDrills (for the settings window). */
static const char *const kDrillNames[] = {
    "Free play",
    "Guard practice",
    "Vanish practice",
    "Ki blast practice",
    "Timed guard (Z-Counter)",
};

static int sPending = -1;

int Bt3TrainingMenu_DrillCount(void) {
    return DRILL_COUNT;
}

const char *Bt3TrainingMenu_DrillName(int id) {
    if (id < 0 || id >= DRILL_COUNT) return "";
    return kDrillNames[id];
}

int Bt3TrainingMenu_GetDrill(int id, struct Bt3TrainingConfig *out) {
    if (!out || id < 0 || id >= DRILL_COUNT) return 0;
    *out = kDrills[id];
    return 1;
}

void Bt3TrainingMenu_SetPending(int id) {
    sPending = (id >= 0 && id < DRILL_COUNT) ? id : -1;
}

int Bt3TrainingMenu_Pending(void) {
    return sPending;
}

int Bt3TrainingMenu_Take(struct Bt3TrainingConfig *out) {
    int id = sPending;

    sPending = -1;
    if (id < 0) return 0;
    return Bt3TrainingMenu_GetDrill(id, out);
}