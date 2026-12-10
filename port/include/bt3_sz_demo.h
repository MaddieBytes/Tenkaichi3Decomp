#ifndef BT3_SZ_DEMO_H
#define BT3_SZ_DEMO_H

/* A scripted Sparking ZERO "showcase" for the demo battle: drive one CPU fighter through a fixed sequence of SZ
 * actions (charge to Sparking, Rush taps, a Rush finisher, a charged Smash, a Vanishing Assault), emitted as
 * BT3 button words and injected as that fighter's pad, so the actions can be seen. Off unless BT3_SZ_DEMO is
 * set (BT3_SZ_DEMO_SIDE picks the side, default 1); never affects a normal fight, a replay or online.
 *
 * The button words are the BT3 BTLB_* bits the game understands (RUSH 0x08 = Square, BLAST 0x04 = Triangle,
 * DASH 0x02 = Cross, CHARGE 0x200 = L2). Pure module state; no game memory. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void Bt3SzDemo_Reset(void);
int Bt3SzDemo_Enabled(void);
int Bt3SzDemo_Side(void);

/* The next frame's button word for the demo fighter (0 when disabled). Advances the script. */
uint32_t Bt3SzDemo_Buttons(void);

/* If the showcase is on and `side` is its target, fill *buttons and return 1; else 0. */
int Bt3SzDemo_Override(int side, uint32_t *buttons);

#ifdef __cplusplus
}
#endif

#endif