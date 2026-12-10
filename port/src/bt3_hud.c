/* SZ-style HUD display model. See port/include/bt3_hud.h and docs/port/sz_features.md. Numbers are data
 * (Bt3HudParams); pure: no game memory; unit-tested by port/tests/hud. */
#include "bt3_hud.h"

static int clamp(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Bt3Hud_DefaultParams(Bt3HudParams *p) {
    if (!p) return;
    p->healthBar = 10000;  /* BtlMemberGauge: 10000 = one bar (btl_char_member.h) */
    p->healthBars = 3;     /* BT3's health is 30000 = 3 bars */
    p->kiMax = 100000;
    p->sparkingMax = 30000; /* maxPower */
    p->blastStock = 100000; /* one blast stock = one Skill Count */
}

void Bt3Hud_Display(const Bt3HudParams *p, const Bt3HudInput *in, Bt3HudDisplay *out) {
    Bt3HudParams d;
    int hp, per;

    if (!out) return;
    out->healthBarsFull = 0;
    out->healthPermille = 0;
    out->kiPermille = 0;
    out->sparkingPermille = 0;
    out->sparkingReady = 0;
    out->skillCount = 0;
    if (!in) return;
    if (!p) {
        Bt3Hud_DefaultParams(&d);
        p = &d;
    }

    hp = clamp(in->health, 0, p->healthBar * p->healthBars);
    out->healthBarsFull = hp / p->healthBar;
    per = hp % p->healthBar;
    /* The partial bar: a full bar counts as 1000, not a whole extra bar. */
    out->healthPermille = (per * 1000 + p->healthBar - 1) / p->healthBar; /* round up: a sliver shows */
    if (out->healthPermille == 0 && per > 0) out->healthPermille = 1;

    out->kiPermille = (clamp(in->ki, 0, p->kiMax) * 1000 + p->kiMax - 1) / p->kiMax;
    out->sparkingPermille = (clamp(in->sparking, 0, p->sparkingMax) * 1000 + p->sparkingMax - 1) / p->sparkingMax;
    out->sparkingReady = in->sparking >= p->sparkingMax ? 1 : 0;
    out->skillCount = in->blast > 0 ? in->blast / p->blastStock : 0;
}