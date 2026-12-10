/* Scripted SZ showcase for the demo battle. See port/include/bt3_sz_demo.h and docs/port/gameplay_port.md,
 * "The combat state machine". Pure module state; no game memory; unit-tested by port/tests/sz_demo. */
#include <stdlib.h>
#include "bt3_sz_demo.h"

/* The script, in phases (frames at 30 Hz), cycled. Each phase emits BT3 buttons that produce the SZ action. */
enum { PH_CHARGE, PH_RUSH, PH_FINISHER, PH_SMASH, PH_ASSAULT, PH_COUNT };
static const int kDur[PH_COUNT] = { 900, 120, 40, 60, 30 };

static int sEnabled = -1; /* -1 = not read yet */
static int sSide = 1;
static int sPhase = 0;
static int sFrame = 0;

static int enabled(void) {
    if (sEnabled < 0) {
        const char *e = getenv("BT3_SZ_DEMO");
        const char *s = getenv("BT3_SZ_DEMO_SIDE");
        sEnabled = (e != NULL && e[0] != '\0' && e[0] != '0') ? 1 : 0;
        sSide = (s != NULL) ? atoi(s) : 1;
    }
    return sEnabled;
}

void Bt3SzDemo_Reset(void) {
    sPhase = 0;
    sFrame = 0;
}

int Bt3SzDemo_Enabled(void) { return enabled(); }
int Bt3SzDemo_Side(void) { enabled(); return sSide; }

/* What a phase emits on its frame f. */
static uint32_t buttons_for(int phase, int f) {
    switch (phase) {
    case PH_CHARGE:
        return 0x00000200u; /* hold CHARGE: fills Ki and the Sparking gauge -> powered-up mode */
    case PH_RUSH:
        return (f % 6 == 0) ? 0x00000008u : 0u; /* Square taps (Rush Chain) */
    case PH_FINISHER:
        return (f < 28) ? ((f % 6 == 0) ? 0x00000008u : 0u) : (0x00000008u | 0x00000004u); /* taps, then Square+Triangle */
    case PH_SMASH:
        return (f < 48) ? 0x00000008u : 0u; /* hold Square, then release (Smash) */
    case PH_ASSAULT:
        return 0x00000002u | 0x00000008u; /* Cross + Square (Vanishing Assault) */
    }
    return 0;
}

uint32_t Bt3SzDemo_Buttons(void) {
    uint32_t b;

    if (!enabled()) return 0;
    if (sPhase >= PH_COUNT) {
        sPhase = 0;
        sFrame = 0;
    }
    b = buttons_for(sPhase, sFrame);
    sFrame++;
    if (sFrame >= kDur[sPhase]) {
        sPhase++;
        sFrame = 0;
    }
    return b;
}

int Bt3SzDemo_Override(int side, uint32_t *buttons) {
    if (!enabled() || side != sSide) return 0;
    if (buttons) *buttons = Bt3SzDemo_Buttons();
    return 1;
}