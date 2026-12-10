# Training: what the game has today, and what a SZ-style harness adds

This is the baseline for the training-harness work (`port/src/bt3_training.c`). It records what
BT3 ships, so the harness extends it rather than replacing it. Markers follow the other system
docs: **Verified** = confirmed by C that compiles to the original bytes or by reading the matching
source; **Inferred** = read from disassembly or a judgement about meaning.

## What BT3 has today

### The lesson menu (modes 44..45) — Verified

`TrainMode_Main` (0x3591C8, `src/menu/menu_h_d.c` + the first file of `menu_i`) is the training
handler. Mode 44 is `Train_Run(1)` (0 leaves for the battle in mode 4; 1 leaves for the battle;
45 goes to mode 45); mode 45 is `CharSel_Run(2)`, the battle-mode-6 branch of the versus hand-off.
The lesson-battle hand-off is inside `Train_Run`. See `docs/systems/menu_overlay.md` (chunk 8).

Lessons are tracked per character class: `gSaveData + 0xE0C` is `s32 trainClear[3]`, one
"lesson cleared" bit per lesson per class, three classes of up to 15 lessons each. **Verified**
(the save field and the handler that reads it).

The training guide is voiced: the disc's second archive holds the training mode's guide voice
lines (30000.. are the guide's clips; `docs/port/adding_stages.md`). Chi-Chi is the guide.

### The training battle (mode 6) — Inferred

`BTL_MODE_TRAINING = 6` (`include/battle/battle.h:83`, marked `/* guess */`). The mode table in
`docs/systems/battle.md` describes mode 6 as "training-like: no time limit, dummy CPU (level -1)".
The setup forces the dummy's level: `battle_load.c:1421` sets `side->members[0].cpuLevel = -1`
when the member is the training opponent.

### The dummy AI (level -1) — Verified

A negative level is the training dummy: `BtlAi_ScaleByLevel` clamps with `max(level, 0)`, and the
dummy "evaluates only one rule list and never reacts" (`docs/systems/ai.md`). Concretely, in
`btl_ai_act.c` the level-indexed tables use `s->cpuLevel < 0 ? 0 : s->cpuLevel / 6`, so the dummy
always reads the level-0 column and never scales up. It is a target, not an opponent.

## What BT3 does NOT have

There is no judgment system, no input tracking, no failure feedback, no dummy-behaviour scripting,
and no gauge/stock auto-recovery. Training is a scripted lesson wrapped around a do-nothing dummy.
Everything below is new.

## What a SZ-style harness adds

Sparking ZERO's training mode is a sandbox with a judgment layer. Its own headers (from the
WistfulHopes/SparkingZERO_ModProject `Source/SS/Public` tree) name the pieces:

- `EBattlePracticeAcceptedInputsType` — the accepted-input catalog (**67 entries**, the full mechanics
  list: `SuperCounter`, `ZCounter`, `Repel`, `RevengeCounter`, `ThrowEscape`, `VanishingAssault`,
  `VanishingAttack`, `LightningAttack`, `FastAvoidance`, `StepInSway`, `ShortDash`, `Guard`,
  `Charge`, `Blast`, ...). This doubles as the acceptance list for which mechanics must exist; the full
  list with mapping status is `docs/port/sz_input_checklist.md`.
- `EBattlePracticeJudgmentType` — 9 judgments: `ActionPlayed`, `AttackHits`, `DamageReceived`,
  `GuardCrash`, `ActionMove`, `ActionAvoid`, `SectionChanged`, `ActionElapsedTime`.
- `EBattlePracticeInputFailureType` — failure feedback.
- `EAutoRecoverSpGaugeAndSkillStockType` — gauge/skill-stock auto-recover (`None`/`Start`/`Stop`).

The harness ports the judgment layer onto state BT3 already has (no new engine work for most of
it):

| SZ judgment | BT3 source |
|---|---|
| `ActionPlayed` | action id at `chr+0x948` |
| `AttackHits` / `DamageReceived` | hit events + member health (`BTL_HEALTH_BAR 10000`) |
| `GuardCrash` | a hit lands through a guard state (`BtlColl_IsGuarding`), `src/battle/btl_char_hit.c` |
| `ActionMove` | a direction input (up/down/left/right held), `Bt3Training_AcceptInput` |
| `ActionAvoid` | the evade hook, or the evade levels (`+0x1068`/`+0xE00`/`+0xE04`) |
| `ActionElapsedTime` | frames-in-action counter (`chr+0x964`) |
| `SectionChanged` | the animation id (`chr+0x974`) changing |

The accepted-input catalog maps onto the 114 action-input ids of `BtlInput_TestAction`
(`include/battle/btl_char_ctl.h`) and the button/command words (`BTLB_*`, `BTLC_*` in
`include/battle/btl_input.h`). The R-item subset (~15-20 inputs that map to mechanics already
audited) is wired first; the rest of the 75 stay "accepted but unjudged" until their mechanic is
ported, so the harness is never blocked on a port.

## Relationship to the existing lesson mode

The harness is a sandbox; the lesson menu stays. A harness drill is launched as a mode-6 battle
with the dummy configured by the harness, not as a `trainClear` lesson. Later, a lesson can name a
drill, but the two are independent.

## The harness module (implemented)

`port/src/bt3_training.c` + `port/include/bt3_training.h`. `port/tools/undefined.py` globs
`port/src/*.c` with the game's soft-float flags, so the module is compiled into the game build with
no build-file change. It is gated by its own module state (`Bt3Training_Active()`, set by
`Bt3Training_BeginMatch`), not by a ranked `Bt3GameplayRules` bit: training is an offline sandbox.

The module splits into pure logic (no game memory, unit-tested) and the live layer (reads the
fighter's own fields at their PS2 offsets, the way `bt3_zcounter2.c` does):

- `Bt3Training_AcceptInput(prev, cur)` — edge-detects the primitive inputs (guard / blast / dash /
  charge / rush / directions / vanishing step) from the `BTLB_*` button word.
- `Bt3Training_EvaluateResult(...)` — the drill result: in progress / success / fail, including the
  timing window for timed drills (the Z-Counter shape) and the time limit.
- `Bt3Training_Tick(player)` — per frame: samples input, folds the observation hooks into
  judgments, evaluates the result, and refills the blast gauge when auto-recover is on.
- `Bt3Training_DummyInput(buttons, stickX, stickY)` — the dummy behaviour driver (see below).
- Observation hooks — `ObserveIncomingAttack`, `ObserveHit`, `ObserveGuardCrash`, `ObserveAvoid`.

Fighter offsets the live layer reads (all **Verified** against the headers):

| Field | Offset | Source |
|---|---|---|
| input buttons | `chr+0x940` | `BtlInputRecord` at `chr+0x938`, buttons at +0x08 (`btl_input.h`) |
| current action | `chr+0x948` | `BtlActState.current` (`btl_char_action.h`) |
| frames in action | `chr+0x964` | `BtlActChr.actionFrame` (`btl_char_action.h`) |
| active member | `chr+0x994` | `BtlMemberChr.active` (`btl_char_member.h`) |
| member health | `chr+0x9A4 + n*0xA4 + 0x40` | member gauge at entry+0x40, health at gauge+0x00 (`btl_char_member.h`) |
| evade levels | `+0x1068` / `+0xE00` / `+0xE04` | as `bt3_zcounter2.c` reads them |

The fighter is `0x1600` bytes. Auto-recover calls `BtlMember_AddBlast(chr, amount)` (global, defined
`src/battle/btl_char_member.c:594`); one blast stock is `100000`.

### Tests

All are standalone (no game), run under ASan/UBSan, and end with `OK`:

```
cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -Iport/include \
    port/tests/training/test_training.c -lm -o training_test && ./training_test
cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -Iport/include \
    port/tests/training/test_training_e2e.c -lm -o training_e2e_test && ./training_e2e_test
cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -Iport/include \
    port/tests/training/test_training_judgments.c -lm -o training_judgments_test && ./training_judgments_test
cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -Iport/include \
    port/tests/training/test_training_menu.c -lm -o training_menu_test && ./training_menu_test
```

- `test_training.c` — the pure logic: input edge-detection (press vs held vs released, the
  vanishing-step combination) and result evaluation (timing in/out of window, time limit).
- `test_training_e2e.c` — the whole harness driven through `Bt3Training_Tick`: a fake fighter-memory
  fixture (real memory at the offsets above, not a logic mock) exercises the gate, a blast drill,
  DamageReceived, a timed drill (guard inside vs outside the window), the observation hooks, the
  action judgments and auto-recover.
- `test_training_judgments.c` — **per-mechanic** coverage, table-driven: each wired input (guard,
  blast, dash, charge, rush, four directions, vanish, member switch) completes its drill, and each
  judgment (AttackHits, DamageReceived, GuardCrash, ActionMove, ActionAvoid, ActionPlayed,
  ActionElapsedTime, SectionChanged) is raised by its mechanic.
- `test_training_menu.c` — the drill catalog and the pending-drill hand-off.

### Wiring into the game (implemented)

All hooks are inside `#ifdef PORT` blocks, so the matching build is byte-identical (verified by `git
diff`: every added line is within a guard). Each file was compiled with the project's real game-source
flags (`gcc -m32 -std=gnu89` + soft-float + `-include port_compat.h`).

- **Lifecycle** — `src/battle/btl_char_mgr.c`, in `BtlChar_AllocAll` next to the `Bt3Gameplay` block:
  `Bt3Training_EndMatch()`, then `Bt3Training_BeginMatch` with a free-play config when the battle is
  a training battle (`Battle_GetMode() == BTL_MODE_TRAINING`) and not online. `BtlChar_FreeAll`
  calls `Bt3Training_EndMatch()`. Training is on for mode 6 only; versus, replay and online never
  activate it.
- **Per-frame tick** — `src/battle/battle.c`, in `Battle_Update` after `BtlChars_UpdateInput` and
  before `BtlChars_UpdateMain`: when active, `Bt3Training_Tick(BtlChar_Get(Battle_GetHumanSide()))`.
  `Battle_GetHumanSide()` is the side whose `control == 0` (the pad); `BtlChar_Get(side)` is that
  fighter (roster index == side).
- **Observations** — `src/battle/btl_char_hit.c`, in `BtlHit_TestHit` (where `Bt3ZCounter2_BeforeHit`
  already hooks):
  - `ObserveIncomingAttack(chr)` when the attacker is the dummy (`chr->side != Battle_GetHumanSide()`)
    and its attack is connecting — the timing drill's reference point.
  - `ObserveHit(chr, opp)` when the hit is stored as the pending target (it will land).
  - `ObserveAvoid(opp)` when the defender takes no hit (dodge / void / armour / repel).
  - `ObserveGuardCrash(opp)` when the hit lands but the defender was guarding: the guard did not
    stop it (guard-kind mismatch, or from behind). A guard that held would have gone through
    `BtlHit_CheckGuard` instead. That is the training definition of a guard break: the guard was
    up and the hit got through. It does not model the narrower ki-exhausted break (guard result 5
    emptying the defender's ki, held flag `0xBE` -> action `0xEA`); a drill that wants that can test
    `BtlChar_TestFlag(def, 0xBE)` at the same point later.

Note on `HitChr` offsets (confirmed in `include/battle/btl_char_hit.h`): `side` is at `+0x0008`, and
`dodges` / `dodgesB` at `+0x0E00` / `+0x0E04` are *automatic evasions left* (a budget, not "evading
now"). The module's `is_evasion_active` reads those as one signal, so the explicit `ObserveAvoid`
hook is the authoritative "avoided" for judged drills.

### Opponent behaviour driver

`Bt3Training_DummyInput` lets a drill make the training opponent attack, guard or vanish. It is wired
in `BtlAiMgr_Update` (`src/battle/btl_ai_mgr.c`), in the per-side loop over AI-controlled fighters: for
any such side the harness drives, the module's buttons are written to the side's virtual pad and the
AI's own sense / think / run passes are skipped, so the drill repeats exactly. It is not limited to the
level -1 dummy: `BtlCharApi_IsInputInjected` already restricts the loop to AI-controlled sides, so any
AI opponent in a training battle takes the behaviour. The input still leaves through `BtlAi_SendInput`,
the normal injection path, and `BtlAiMgr_Update` runs ahead of `BtlChars_SampleInput`, so it is written
before the fighter reads it.

- **ATTACK** pulses rush (a fresh press every 4th frame); **GUARD** holds guard; **VANISH** pulses
guard while left is held (guard press + direction). A press is pulsed because the game reads a
newly-down bit as a press: a held bit would be a hold, not repeated presses.
- Chosen over routing through the AI action scripts: those are probabilistic (action `0x19` rolls
among blast / guard / rush / dash / idle, `0x1A` among five; `docs/systems/ai.md`), and the fixed-step
action ids are disc data. A drill needs a deterministic opponent. The AI genuinely choosing mechanics
by its rule/action layer is a separate, later step.
- Assumes the AI side has parameters (`BtlObj_Get(side)->param`), true of any playable character;
without them `BtlAiMgr_Update` skips the side and the driver is not reached.

### Menu plumbing (mode 44 "Ultimate Training")

The lesson battle hand-off is `Train_Leave` (`src/menu/menu_h_d.c`): for a `TRAIN_LESSON_BATTLE`
lesson it sets up a **mode-5** battle (not mode 6). `port/src/bt3_training_menu.c` carries a drill
across that boundary: the menu sets a pending drill (`Bt3TrainingMenu_SetPending`), and the battle
start (`BtlChar_AllocAll`, `src/battle/btl_char_mgr.c`) takes it (`Bt3TrainingMenu_Take`) and calls
`Bt3Training_BeginMatch`. The catalog is source (`kDrills`): free play, guard, vanish, ki blast, and
a timed guard, each a `Bt3TrainingConfig`.

- Gated by the `training_harness` setting, so Ultimate Training is unchanged until it is turned on
(the Training tab will expose it). Mode-6 free practice stays always-on as before.
- All of this is source edit, not pack or memory work: the port compiles the C of the menu
(`INCLUDE_ASM` is neutralised and the `#if 0` C is enabled), so the matching PS2 build's asm is
untouched.
- Which lesson runs which drill is a later step (it needs the lesson content). For now a lesson
battle sets free play (drill 0).
- Lesson **names and descriptions** are drawn from the font/text packs (sections 16/17 of the
screen), not from source; custom SZ names need that text authored. Until then, the list shows BT3's
own lesson text.

### Settings window (Training tab)

The F1 window has a **Training** tab (`port/src/gs/ui.cpp`, tab 10): a `training_harness` checkbox (drills
in Ultimate Training lessons) and a **Free-practice drill** picker (`training_drill`). The picker reads the
catalog through `Bt3TrainingMenu_DrillCount` / `Bt3TrainingMenu_DrillName`; the mode-6 battle start reads
`training_drill` through `Bt3TrainingMenu_GetDrill`.

### Not yet done

The per-lesson drill mapping (which lesson runs which drill) and the SZ lesson text are the next content
steps; for now a lesson battle uses free play and the Free-practice drill covers mode 6. Inert until the
roadmap's headless-simulation stage runs a controllable battle.