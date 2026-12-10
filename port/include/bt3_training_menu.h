#ifndef BT3_TRAINING_MENU_H
#define BT3_TRAINING_MENU_H

/* Drill plumbing between the training menu (mode 44 "Ultimate Training") and the
 * battle that a lesson launches. The catalog of drills lives in source; the menu
 * picks one and the battle start takes it. Which lesson runs which drill is a
 * later step (lesson content/names), so for now the menu marks the battle and the
 * start takes the default drill.
 *
 * All calls are on the main/simulation thread (the menu and battle run on it). */

#include <stdint.h>
#include "bt3_training.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The source-defined drill catalog. */
int Bt3TrainingMenu_DrillCount(void);

/* Fills *out with drill `id` (0..count-1). Returns 1, or 0 for an unknown id or a
 * null out. Pure. */
int Bt3TrainingMenu_GetDrill(int id, struct Bt3TrainingConfig *out);

/* A short display name for drill `id` (for the settings window), or "" for an
 * unknown id. Pure; the string is static. */
const char *Bt3TrainingMenu_DrillName(int id);

/* The drill the menu chose for the battle it is about to launch; -1 = none.
 * SetPending(-1) clears it. */
void Bt3TrainingMenu_SetPending(int id);
int Bt3TrainingMenu_Pending(void);

/* Battle start: if a drill is pending, fill *out, clear it and return 1; else 0. */
int Bt3TrainingMenu_Take(struct Bt3TrainingConfig *out);

#ifdef __cplusplus
}
#endif

#endif