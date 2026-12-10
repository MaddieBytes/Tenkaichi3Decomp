#ifndef BT3_HUD_H
#define BT3_HUD_H

/* The SZ-style battle HUD's display model: turn the fighter's raw gauges into what the layout draws.
 * SZ's HUD (official guide) shows HP bars (colours, count in the corner), the Ki gauge, the Sparking gauge
 * (filled by charging) and the Skill Count. BT3's gauges are health (10000 a bar), ki (0..100000), the
 * Sparking/Max Power gauge (maxPower 0..30000) and blast stocks (100000 each, the Skill Count stand-in).
 *
 * This is the pure part: normalise those to what a drawing layer wants (whole bars + a partial bar, Ki and
 * Sparking in per-mille, "Sparking ready", the skill count). Numbers are DATA (Bt3HudParams, BT3's own
 * maxima; SZ's exact layout/hues are a drawing concern). The drawing itself lives in the port's HUD code
 * (hud_layout / fight_panels) and is a later step. Pure: no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Bt3HudParams {
    int healthBar;   /* health per bar (BT3: 10000) */
    int healthBars;  /* bars (BT3: 3) */
    int kiMax;       /* 100000 */
    int sparkingMax; /* 30000 */
    int blastStock;  /* 100000, one Skill Count unit */
} Bt3HudParams;

void Bt3Hud_DefaultParams(Bt3HudParams *p);

typedef struct Bt3HudInput {
    int health;   /* 0..healthBar*healthBars */
    int ki;       /* 0..kiMax */
    int sparking; /* 0..sparkingMax (BT3 maxPower) */
    int blast;    /* 0.., n * blastStock */
} Bt3HudInput;

typedef struct Bt3HudDisplay {
    int healthBarsFull;   /* whole bars still filled */
    int healthPermille;   /* 0..1000: the current (partial) bar, in tenths of a percent */
    int kiPermille;       /* 0..1000 */
    int sparkingPermille; /* 0..1000 */
    int sparkingReady;    /* 1 when the Sparking gauge is full */
    int skillCount;       /* blast / blastStock (the SZ Skill Count stand-in) */
} Bt3HudDisplay;

/* Fill *out from the raw gauges. p may be NULL for defaults; in/out must be non-NULL. Values are clamped.
 * Pure. */
void Bt3Hud_Display(const Bt3HudParams *p, const Bt3HudInput *in, Bt3HudDisplay *out);

#ifdef __cplusplus
}
#endif

#endif