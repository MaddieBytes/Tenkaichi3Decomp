# Porting Sparking ZERO battle mechanics into BT3

This is the plan the training work has been skirting: bringing Sparking ZERO's **gameplay
mechanics** (Sparking Mode, its dodge system, counters) into the BT3 battle — not its code. SZ runs
on a different engine; there is nothing to copy. It is **reimplementing SZ systems inside BT3's own
battle**, the way `bt3_zcounter2.c` / `bt3_bombardment.c` already extend BT3's mechanics.

The training harness (`docs/systems/training.md`) is the vehicle: every mechanic here gets a drill, a
judgment and a test, so "does it work" is answered by the harness before any fight is played.

## SZ mechanics, from the official guide (the reference)

From the official Bandai Namco guides ("The Beginner's Guide", "Combos and Features"). Standard controls
(Classic differs). This is the authoritative SZ side the disposition is measured against.

- **Movement:** Step / Short Dash `[X]` (Step near, Short Dash far); Dragon Dash `[R2+X]` (costs Ki);
  Z-Burst Dash `[R2+X+X]`; Quick Ascend/Descend `[R2+L1]` / `[R2+L2]`.
- **Offense:** Rush Chain `[Square ×1..4, then Triangle]`; Smash Attack (hold `[Square]`), Power Smash (fully
  charged); Lift Strike `[Square + Up + Triangle]`; Grand Slash `[Square + Down + Triangle]`; Vanishing
  Assault `[X + Square]`; Step-in Rush `[X, then Square ×3]`; Burst Meteor `[Triangle + Square after Z-Burst]`;
  Dragon Dash Attack; Dragon Homing `[X + Square]`; Vanishing Attack `[Triangle after Vanishing Assault]`;
  Lightning Attack `[Circle when a follow-up is possible]`; Throw / Ground Throw `[R1 + Square]`.
- **Defense:** Guard `[R1]` (oriented Up/Down; Guard Break breaks it); Ground/Wall Recovery `[Down before
  impact]`, Dragon Dash recovery `[Up]`; **Super Perception** `[hold Circle]` (costs Ki or a skill count;
  counters before the hit; at the last moment against a Rush it triggers **Sonic Sway**, which also drains
  the opponent's Ki; counters some Blasts for 2 skill count); **Z-Counter** `[R1 before a Vanishing Assault
  lands]`; **Revenge Counter** `[R3]` (a skill count; works even while being hit); **Super Counter**
  `[Up + Square]` (very tight; vs almost anything, even from behind); **High-Speed Evasion** `[R1 timed]`;
  **Step-in Sway** `[X then R1]`.
- **Gauges:** **Ki** charges by charging and slightly by hand-to-hand combos; drains on dash / Ki Blasts /
  Supers; red = immobile. **Skill Count** charges over time (a blue bar per count; spent on transformation,
  fusion, Super Perception, Revenge Counter). The **Sparking gauge** is filled by charging.

### Where the earlier plan was off (audit)

- **Standard combos** (were wrong, now fixed). SZ Standard: Supers are `R2+Square` / `R2+Triangle`, the
  **Ultimate is `R2+Circle`**, and **Skills are `R2 + D-pad`**. `Bt3Controls_Combo` had mapped Circle to
  GUARD (a Skill); it now maps Circle to BLAST (the Ultimate) and turns `R2 + D-pad` into GUARD, so charge +
  guard fires the BT3 skill.
- **Sonic Sway** is a last-moment **Super Perception (Circle)** against a Rush, not `R1+Circle`.
- **The dodge family is bigger** than one row: Step/Short Dash, High-Speed Evasion, Step-in Sway, Sonic Sway
  and Vanishing Assault are distinct.
- **Skill Count vs blast stock**: SZ spends Skill Count on transform / fusion / Super Perception / Revenge
  Counter; BT3 spends blast stocks. The two resources are not interchangeable; map deliberately.
- **Ki:** SZ Ki charges from combos too and drains on dash / blasts / supers; BT3 Ki is its own model.

## What BT3 already has (so this is adaptation, not invention)

| SZ mechanic | BT3 analogue | State |
|---|---|---|
| Sparking Mode | **Max Power Mode**: gauge `maxPower` 0..30000 (`btl_char_member.h:18`), fighter flag 6 = powered-up, `BtlFx_UpdatePowerUpLook`, `BtlCtrl_SetMaxPower` / `BtlMember_AddMaxPower` / `BtlCharApi_IsMaxPowerStart` | exists, needs reworking toward SZ's rules |
| Dodge / step dodge | vanishing step (actions 0x20..0x23, flags 0x42..0x46, "successful dodge" flags 0x74..0x76), automatic evasions (`dodges` / `dodgesB` counters, `dodgeKind`) | exists, timing/input differs from SZ |
| Z-Counter / counter | the ported **Z-Counter** family (`bt3_zcounter2.c`), counters at `btl_act_*` | partly ported |
| **Perception / Super Perception** (time a read to counter or slip an attack) | BT3's counter stance / guard-reaction path (guard kinds, `BtlHit_CheckGuard`, the counter actions) — there is **no** perception read; it is new logic on top of the guard/counter code | new mechanic, not a button swap |
| **Sonic Sway** (timed guard that sways a melee string back) | BT3's vanish (`0x20..0x23`) and the guard that does not stop the hit; the sway string-back has no BT3 equivalent | new logic on the dodge/guard code |
| **Super / Ultimate slot choice** (which move a Super input fires) | BT3's technique slots (Blast 2 / Ultimate actions `0x105..0x132`, chosen by direction + the character's move table) | mapping the SZ face buttons to BT3's slots needs the technique-selection logic |
| Guard / guard crush | guard kinds 1..4, guard results, `Bt3Training_ObserveGuardCrash` | exists |
| Ki blasts / supers | actions 0xAE..0xB3 blasts, technique actions | exists |

## Mechanic 1: Sparking Mode (on BT3 Max Power)

BT3 already has the skeleton (`btl_char_member.c`, `btl_act_c.c:653`):

- Gauge `maxPower` 0..30000 (member gauge +0x1C), `BtlMember_Add/Sub/IsMaxPowerFull/Empty`.
- **Entry** — hold ki charge (action 0x37): full ki plus a blast stock feeds the gauge; when it fills,
  one blast stock (100000) is spent, **flag 6** (powered-up mode) is held, animation 0x36 plays.
- **While flag 6**: technique slot 4 is usable (`btl_act_j.c:531`), and a rush combo can end in a
  technique finisher (`btl_act_j.c:88`). Visual: `BtlFx_UpdatePowerUpLook`.
- Direct setter: `BtlCtrl_SetMaxPower(player, on)` (ki 100000, maxPower 30000, flag 6).

That matches SZ: Sparking Mode is entered by **holding Ki Charge until the Ki gauge is maxed, then filling
the Sparking gauge**; it needs at least **1 skill gauge**. (Sources: the official Bandai Namco guides,
"The Beginner's Guide" and "Combos and Features".) The **Ki** gauge also charges slightly from
hand-to-hand combos; the **Sparking** gauge itself is charge-only. Ki drains as you dash and use Ki Blasts /
Super Attacks.

What the port changes:

- **Fill** — none needed: BT3 already fills by charging, like SZ. (Combat fills **Ki**, not the Sparking
gauge; that is a separate gauge.) The correction that was tried first — combat filling the Sparking gauge —
is *not* SZ and was reverted.
- **Cost** — SZ needs 1 skill gauge; BT3 spends one blast stock. Map one to the other (a later step).
- **Unlocks/exit** — SZ Sparking grants the **Ultimate Blast** (ends Sparking), **unguardable attacks**, a
**longer rush**, **super movement**, and **ki-blast stun immunity**; it drains over time. BT3 gives slot 4
and a rush finisher. The SZ unlocks are the real remaining work (engine-side). BT3's per-frame drain and
flag-6 exit (`BtlAct_UpdateGauges`) already match the "drains, then ends".

Pure model: `port/src/bt3_sparking.c` — a gauge/state machine that fills by charging only, enters when full
with a skill point / stock, drains while active and exits at 0. The numbers live in `Bt3SparkingParams`
(`Bt3Sparking_DefaultParams` now; a loader replaces them from extracted SZ data) — this is the **template**
for the data pattern: logic in C, numbers as data. Tested by `port/tests/sparking` (including a custom-params
case). It is the decision a future faithful wiring drives (AddMaxPower / SetMaxPower); it does not reimplement
the engine. **Nothing is wired yet** — the earlier combat-fill wiring was removed. Remaining: map the
1-skill-gauge requirement, and the SZ unlocks.

## Mechanic 2: Perception / Sonic Sway

SZ's defensive Read, per the official guide: **Super Perception** — hold `[Circle]` — counters before the hit;
it costs Ki or a skill count, and at the last moment against a **Rush** it triggers a **Sonic Sway** (a dodge +
counter that also drains the opponent's Ki); it also counters some **Blasts**, at 2 skill count. BT3 has no
Perception; this is new logic on top of the guard/counter code.

The decision is pure and tested first: `port/src/bt3_perception.c` — `Bt3Perception_Evaluate(params, input,
&spend)` returns none / **Read** / **Sway** from the held Read, the incoming attack (melee vs blast) and its
frames to impact, and the defender's Ki / skill count. Rules: outside the window nothing; inside the tighter
`swayWindow` against a melee hit a **Sway** (skill); inside the wider `window` a **Read** paid in Ki if enough
else skill; a Blast is a **Read** for `blastSkillCost`. The numbers are `Bt3PerceptionParams` (data,
placeholders until SZ's UE values). Tested by `port/tests/perception` (windows, resource gates, blast cost, a
custom-params case).

**Nothing is wired yet**: consuming the Read input, starting the counter action and draining the opponent's Ki
for a Sway are the wiring step, and need a running fight. Revenge Counter (R3) and Super Counter (Up + Square)
are sibling decisions, not modelled here.

## Mechanic 3: Revenge Counter / Super Counter

The two reversals beside Perception (official guide): **Revenge Counter** — `[R3]`, costs a Skill Count, works
even while being attacked (a resource, not a window); **Super Counter** — `[Up + Square]`, works even while hit
or from behind, with "extremely precise timing" (a very tight window, no skill cost stated).

Decision, pure and tested: `port/src/bt3_counters.c` — `Bt3Counters_Evaluate(params, input, &spend)` returns
none / **Revenge** / **Super**. Super wins when both are pressed and it lands inside its window; otherwise a
pressed Revenge with enough skill is a **Revenge** (spends the skill). `Bt3CountersParams` holds the numbers
(Revenge skill cost, Super window), placeholders until SZ's data. Tested by `port/tests/counters`.

**Nothing is wired** (needs a running fight). Revenge requires the game's skill count read; Super needs the
incoming hit's frames-to-impact, as Perception does.

## Mechanic 4: High-Speed Evasion / Step-in Sway

The dodges (official guide): **High-Speed Evasion** — press `[R1]` right before some attacks, evading and
opening a counter; **Step-in Sway** — press `[X]` then `[R1]`, an attack evasion. (Step / Short Dash `[X]`
alone is movement, tracked as an input in the checklist, not here.)

Decision, pure and tested: `port/src/bt3_evasion.c` — `Bt3Evasion_Evaluate(params, input)` returns none /
**High-Speed** / **Step-in Sway**. The X-then-R1 sequence (a Step within `stepLinkWindow`) wins; otherwise a
timed R1 inside `evadeWindow` of the incoming hit is a High-Speed Evasion. `Bt3EvasionParams` holds the
numbers (placeholders until SZ's data). Tested by `port/tests/evasion`.

**Nothing is wired** (needs a running fight). The frame counters (`framesSinceStep`, `framesToImpact`) are the
same kind the Perception/counter logic uses, so a single battle-side input eventually feeds all of them.

## Mechanic 5: Offensive combos (Rush Chain, Smash, launchers, Vanishing Assault)

SZ's offence (official guide): **Rush Chain** (Square 1..4 times, then Triangle for a character-dependent
finisher); **Smash / Power Smash** (hold Square; a full charge knocks back); **Lift Strike** (Square + Up +
Triangle) and **Grand Slash** (Square + Down + Triangle); **Vanishing Assault** (X + Square).

Decision, pure and tested: `port/src/bt3_offense.c` — `Bt3Offense_Decide(params, &state, input, &result)`
updates a small state (chain length, Square charge frames, previous held) and returns which action starts:
- X + Square -> **Vanishing Assault**;
- Triangle after a chain >= 1 -> **finisher** (Up = **Lift**, Down = **Grand Slash**), with the chain length;
- Square released after `smashCharge` frames -> **Smash**, after `powerCharge` -> **Power Smash**;
- a short Square tap -> a **Rush** link, chain grows to `maxChain` (4).
Which finisher a chain lands is per character (the Rush* variants); this is the generic decision. Numbers in
`Bt3OffenseParams` (placeholders until SZ's data). Tested by `port/tests/offense`.

The follow-up matrix is implemented too: a launcher (Lift/Grand) or a Vanishing Assault opens a follow-up
window (`followupFrames`), during which Triangle is a **Vanishing Attack**, Circle a **Lightning Attack** and
X + Square a **Dragon Homing**; a **Burst Meteor** is Triangle + Square while `zBurstReady`, and a **Dragon
Dash Attack** is Square during a Dragon Dash. Which finisher a chain lands / what a chase becomes is per
character; this is the generic decision. Not wired yet.

## The combat state machine (the seam to wire)

`port/src/bt3_combat.c` — `Bt3Combat_Update(params, &state, input, &result)`, one call per fighter per frame,
ties the pieces together and owns the per-fighter state:

- updates **Sparking** every frame (the gauge fills by charging) and notes the frame it begins;
- resolves a **defensive reaction** to an incoming hit first (Super Counter > Revenge > Read/Sway > Evasion);
- otherwise the **offensive decision** (Rush / Smash / finisher / launchers / Vanishing Assault);
- otherwise reports the frame Sparking Mode begins.

State is `Bt3CombatState { Bt3Sparking, Bt3OffenseState }`; params are the sub-params; the result is
a category (none / defense / offense / sparking), the action (an enum of that group), the spend (Ki / skill),
the chain length, and the Sparking flags. It is what a battle's wiring would call: hand it the frame's
buttons plus the fight context (incoming attack kind and frames-to-impact, Ki, skill count, stock) and it
returns the SZ action. Pure and tested by `port/tests/combat` (defense priority, spends, rush, Sparking
start, idle, null).

The offence module also handles the follow-up matrix (Vanishing Attack / Lightning / Dragon Homing / Burst
Meteor / Dragon Dash Attack). Nothing is wired yet (needs a fight).

## The R-item catalog (the mapping, started)

The 17 SZ accepted inputs already mapped live in `port/src/bt3_training.c` (`kInputTable`) and are the
checklist for this work. Status (from `docs/port/todo.md` "R-item inputs still to verify"):

- Mapped and wired: Guard, GuardUp, GuardDown, Charge, Blast, ShortDash, VanishingAttack,
  VanishingAssault, SuperCounter, ZCounter, Change (member switch, the `BTLC_SWITCH` command).
- Accepted but the BT3 input not yet verified (`cond -1` or no primitive): FastAvoidance,
  RevengeCounter, Repel, ThrowEscape, Transform, StepInSway.

The full SZ enum is **67 entries** (not 75); `kInputTable` maps 17. The complete list, with per-entry
mapping status and pointers to the action/state enums and game data, is
`docs/port/sz_input_checklist.md` — that is the acceptance list this work measures against.

## How each mechanic is built

- **One port module per mechanic** (`port/src/bt3_<mechanic>.c`), hooked into the battle behind
  `#ifdef PORT`, gated by a setting, off by default, never online or in a replay — the
  `bt3_zcounter2.c` pattern. The PS2 matching build is unchanged.
- **A drill + judgment** per mechanic (`Bt3TrainingConfig` + the harness), so the mechanic is tested
  the moment it exists, not only in a played fight.
- **Fidelity is a per-mechanic decision**: SZ-exact (needs SZ's own parameters) or SZ-inspired adapted to
  BT3's feel. Most start adapted.

## Data: SZ's values live in UE5, and we will have to extract them

Sparkling ZERO's numbers — damage, timings, gauge fill/drain rates, window lengths, and each character's
move table — are **variables inside UE5 Blueprints and data assets**, not code we can read like BT3's. To
match SZ exactly we will have to **pull those variables out of the game**. Design with that in mind:

### Characters are data + Blueprints

From the mod project's headers, an SZ character is not one struct: `FCharaReaderLoadData`
(`Source/SS/Public/CharaReaderLoadData.h`) holds an `FKoratCharacterDataList` (which itself is just an
`FName Key`), a costume, an item list, and **soft class / instance pointers** — the per-character Blueprint
classes and objects (`ASSCharacter`). So a character is a **DataTable row (keyed by that `FName`) plus
per-character Blueprint(s)**; its stats and move references are in the data tables, its logic/animations in
the Blueprint. To see the full shape concretely, **study a new-character mod** (Nexus / the modding Discord)
or dump a character's DataTable row + Blueprint with UAssetAPI. The port's per-character data should mirror
this: a key, stats and a move table, loaded as data (not hardcoded), extracted from SZ. The SDK headers under
`Source/SS/Public` (`EKoratCharacter*`, `EKoratAction*`, `Ess*`) are the first stop for names and shapes.

- **Every SZ-derived parameter is data, never hardcoded.** Put them in a parameter struct / table per
  mechanic (defaults are placeholders now), so extracted values drop in without touching the logic. The
  Sparking rates (`bt3_sparking.c`) and drill windows are placeholders for exactly this reason.
- **Extraction is its own workstream.** Tools: `FModel` and `UAssetAPI` (parse `.uasset` / Blueprint
  generated-class defaults / data tables) and `repak` (unpack the `.pak`s). Data tables are easiest; Blueprint
  variables need UAssetAPI against the Blueprint's CDO. The modding community publishes some dumps — use them
  to cross-check.
- **Pipeline:** extract → normalise to a small params file (per mechanic / per character) → load in the port
  like any other data → the mechanic reads the struct. Nothing SZ-specific in C literal form beyond a default.
- **Until extraction, values are guesses.** That is fine for the state machines (which the tests pin) but not
  for fidelity; expect to revisit every rate and window once the real numbers are pulled.

So: build the *logic* now (tested), keep the *numbers* in data, and plan the extraction pass.

## Phases

1. **Finish the input catalog.** Verify the `cond -1` / no-primitive inputs (FastAvoidance,
   RevengeCounter, Repel, ThrowEscape, Transform, StepInSway): find each BT3 input, add it to
   `Bt3Training_AcceptInput`/`AcceptCommand`, give it a drill and a judgment test. Cheap, testable,
   no new engine state.
2. **Lock each mapped mechanic as a live behaviour** where BT3's version differs from SZ's (e.g. SZ's
   manual dodge timing, Super Counter rules) — a port module per divergence.
3. **Sparking Mode** as a reworked state on Max Power: the gauge/flag already exist; add SZ's rules
   (what it unlocks, its drain/refresh, its visual look) as a module.
4. **Dodge system rework** toward SZ's manual dodges, on top of the vanish/evasion systems.

## Open decisions

- Fidelity per mechanic (SZ-exact vs adapted) — see the phases; start adapted.
- Priority order when two mechanics share BT3 state (e.g. dodge vs Z-Counter timing windows).
- Nothing here is verifiable in a played fight until the roadmap's headless-simulation stage runs a
  controllable battle (`docs/port/todo.md` item 6, paused). The drills + tests are the stand-in.

## Existing reference: BT3-SparkingControls (vini2227)

<https://github.com/vini2227/BT3-SparkingControls> — a launcher/helper **for Tenkaichi3Decomp**
that remaps the controller to a Sparking-ZERO-style layout and draws a battle HUD (attack panel,
transformation / switch cards). C# + a native library, runtime patch, AGPL-3.0.

- **It changes controls and HUD, not battle logic.** Its README: "BT3's original animations, damage,
  Ki costs, range, character abilities and combat timing windows still apply… does not reproduce every
  ZERO mechanic." It does not add ZERO's Perception / Super Perception; it maps them onto BT3's own
  counter stance, vanish, and Emergency Blaster Wave.
- **Hook point:** `Port_PadRead` (a *port* symbol, `port/src/gs/gs_input.c`) — it remaps the input
  packet before BT3's `BtlInput_BuildCommands` / `BtlInput_TestAction`. Since this is our port, the
  same remap can be done in source, at `Port_PadRead` and `btl_input.c` (`BtlInput_RemapButtons`).
- **Its SZ-style layout (README):** Square rush, Triangle Ki blasts, X movement/dash, R2 charge,
  L1 ascend, L2 descend, R1 guard, R1+Square grab, R1+direction vanish, Circle counter stance
  ("Perception"), R2+Square/Triangle Supers, R2+Circle Ultimate, R2+D-pad skills, R3 Emergency
  Blaster Wave, cards for transform/fuse/switch.
- **It gives us:** the community's SZ→BT3 control mapping, proof it runs on this port, and the exact
  hook points and symbols. **It is not a source of SZ battle logic** — for real logic changes
  (Sparking Mode behaviour, dash/dodge rework, disabling BT3-only mechanics) we build at the same
  layers (input, `BtlDecide_*`) in source. Its symbols dump
  (`desenvolvimento/analysis/symbols.json`) names the BT3 functions involved.

## Control schemes: Classic and Standard

Sparking ZERO has two selectable control styles. We want both, as a setting, so a player picks one.

**SZ Classic is BT3's native layout** — their core is identical (BT3 defaults, `btl_input.h:42`):

| Action | BT3 native = SZ Classic |
|---|---|
| Guard | Circle (action 2) |
| Rush attack | Square |
| Ki blast | Triangle |
| Step / short dash | Cross |
| Ki charge | L2 |
| Ascend / descend | R1 / R2 |

So Classic is essentially the game as it ships (plus SZ-Classic extras if wanted: Revenge Counter on
L1 double-tap, Blast 1/2 on D-pad combinations).

**SZ Standard (the modern layout)** differs on guard and the shoulder/charge buttons, and adds
Perception:

| Action | SZ Standard | BT3 needs |
|---|---|---|
| Guard | R1 (hold) | BTLB_GUARD from R1 instead of Circle |
| Perception | Circle | BT3 counter stance (no native Perception) |
| Ki charge | R2 | BTLB_CHARGE from R2 instead of L2 |
| Ascend / descend | L1 / L2 | BTLB_ASCEND / DESCEND from L1 / L2 instead of R1 / R2 |
| Revenge counter | R-stick down | BT3 Emergency Blaster Wave |
| Supers / Ultimate | R2 + Square / Triangle / Circle | BT3 Blast 2 / Ultimate inputs |
| Skills | R2 + D-pad | BT3 Blast 1 slots |
| Sonic sway | last-moment Super Perception (timed Circle) | BT3 vanish / counter |

**How to build it:** a control-scheme setting (`Classic` | `Standard`), applied at the input layer —
`Port_PadRead` / `BtlInput_RemapButtons` (`btl_input.c:72`) — as the BT3-SparkingControls mod does,
but in source. Classic = native passthrough; Standard = a remap from SZ-Standard buttons to the BT3
buttons/commands that trigger each action. The remap is a **pure function** (raw pad -> BT3 button
word), so it is unit-testable without a fight, like the training harness. It is local-input only, so
it is safe online and in replays (the decisions are unchanged).

**Done:**

- Module: `port/src/bt3_controls.c` + `port/include/bt3_controls.h` — `Bt3Controls_KeyConfig` (the 8-entry
  key array per scheme) and `Bt3Controls_Remap` (eight action buttons -> BTLB_* bits), unit-tested in
  `port/tests/controls/test_controls.c`. Classic = BT3 default `{2,1,0,3,4,5,6,7}`; Standard =
  `{4,1,0,3,6,7,2,5}` (guard R1, charge R2, ascend L1, descend L2).
- Wiring: `BtlInput_GetKeyMask` (`src/battle/btl_input.c`) uses `Bt3Controls_KeyConfig` instead of
  `gSaveData->key` when the `controls_scheme` setting is Standard. The mask table is built at the fighter
  reset, so a change applies from the next fight. Classic (0) leaves the saved key untouched. All behind
  `#ifdef PORT`; the matching build is unchanged.
- Setting + UI: `controls_scheme` (0 Classic, 1 Standard), a "Control scheme" combo in the F1 window's
  Controls tab (`port/src/gs/ui.cpp`).

**Standard combos (fixed):** `Bt3Controls_Combo(scheme, physical, rsDown, dpadHeld)` folds the SZ Standard
inputs into the action word. While CHARGE (R2) is held, **Square / Triangle (Supers) and Circle (Ultimate)** all
mean BLAST (charged Blasts; the slot is BT3's); with CHARGE held, no face button and a held **D-pad** direction
it adds **GUARD** (BT3's skill is charge + guard, so the guard is synthesised); right stick down adds R3
(Revenge Counter). Wired in the pad path of `BtlInput_BuildRecord` (the D-pad bits are read before the stick is
merged, so a stick direction does not trigger a skill); the scheme is cached at `BtlInput_Init`. Tested by
`test_controls.c`. SZ's exact face-to-slot split is still BT3's decision (the technique slot), not reproduced.

**The control scheme is only the input.** What the buttons *do* is battle logic: Perception (Circle), Sonic
Sway (R1 + Circle) and the exact Super-1/2/Ultimate slot selection are SZ **mechanics**, listed under "What
BT3 already has" above and built as port modules in the phases below — not control-scheme details. The control
scheme makes the input available; the mechanic is separate work. (The charge combos here only say "a Super" /
"a Skill"; the slot is the mechanic.) Not verified in a played fight.

## Where this lives

- The harness and its wiring: `docs/systems/training.md`, `docs/port/README.md` (2026-12-10).
- The open work: `docs/port/todo.md`.
- The BT3 systems referenced: `docs/systems/combat.md`, `docs/systems/fighter.md`, `docs/systems/ai.md`.

## Demo: the SZ showcase (BT3_SZ_DEMO)

A scripted showcase to see the SZ actions in a fight without human input: `port/src/bt3_sz_demo.c` drives one CPU
fighter through charge (-> Sparking), Rush taps, a Rush finisher, a charged Smash and a Vanishing Assault,
translating each to a BT3 button word injected through `BtlAi_SendInput` (`src/battle/btl_ai_seq.c`). Off unless
`BT3_SZ_DEMO` is set (`BT3_SZ_DEMO_SIDE` picks the side, default 1); it never touches a normal fight, replay or
online match. Run: `BT3_SZ_DEMO=1 BT3_64=1 port/run.sh demo`. Tested by `port/tests/sz_demo`. It exercises the
button/action side; feeding the live `Bt3Combat_Update` its real context is the next step.
