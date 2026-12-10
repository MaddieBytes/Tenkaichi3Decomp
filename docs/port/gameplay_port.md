# Porting Sparking ZERO battle mechanics into BT3

This is the plan the training work has been skirting: bringing Sparking ZERO's **gameplay
mechanics** (Sparking Mode, its dodge system, counters) into the BT3 battle — not its code. SZ runs
on a different engine; there is nothing to copy. It is **reimplementing SZ systems inside BT3's own
battle**, the way `bt3_zcounter2.c` / `bt3_bombardment.c` already extend BT3's mechanics.

The training harness (`docs/systems/training.md`) is the vehicle: every mechanic here gets a drill, a
judgment and a test, so "does it work" is answered by the harness before any fight is played.

## What BT3 already has (so this is adaptation, not invention)

| SZ mechanic | BT3 analogue | State |
|---|---|---|
| Sparking Mode | **Max Power Mode**: gauge `maxPower` 0..30000 (`btl_char_member.h:18`), fighter flag 6 = powered-up, `BtlFx_UpdatePowerUpLook`, `BtlCtrl_SetMaxPower` / `BtlMember_AddMaxPower` / `BtlCharApi_IsMaxPowerStart` | exists, needs reworking toward SZ's rules |
| Dodge / step dodge | vanishing step (actions 0x20..0x23, flags 0x42..0x46, "successful dodge" flags 0x74..0x76), automatic evasions (`dodges` / `dodgesB` counters, `dodgeKind`) | exists, timing/input differs from SZ |
| Z-Counter / counter | the ported **Z-Counter** family (`bt3_zcounter2.c`), counters at `btl_act_*` | partly ported |
| Guard / guard crush | guard kinds 1..4, guard results, `Bt3Training_ObserveGuardCrash` | exists |
| Ki blasts / supers | actions 0xAE..0xB3 blasts, technique actions | exists |

## The R-item catalog (the mapping, started)

The 17 SZ accepted inputs already mapped live in `port/src/bt3_training.c` (`kInputTable`) and are the
checklist for this work. Status (from `docs/port/todo.md` "R-item inputs still to verify"):

- Mapped and wired: Guard, GuardUp, GuardDown, Charge, Blast, ShortDash, VanishingAttack,
  VanishingAssault, SuperCounter, ZCounter, Change (member switch, the `BTLC_SWITCH` command).
- Accepted but the BT3 input not yet verified (`cond -1` or no primitive): FastAvoidance,
  RevengeCounter, Repel, ThrowEscape, Transform, StepInSway.

The full SZ enum is 75 entries; the catalog grows as each is verified.

## How each mechanic is built

- **One port module per mechanic** (`port/src/bt3_<mechanic>.c`), hooked into the battle behind
  `#ifdef PORT`, gated by a setting, off by default, never online or in a replay — the
  `bt3_zcounter2.c` pattern. The PS2 matching build is unchanged.
- **A drill + judgment** per mechanic (`Bt3TrainingConfig` + the harness), so the mechanic is tested
  the moment it exists, not only in a played fight.
- **Fidelity is a per-mechanic decision**: SZ-exact (needs reverse-engineering SZ's parameters from
  the mod project / play) or SZ-inspired adapted to BT3's feel. Most start adapted.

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

## Where this lives

- The harness and its wiring: `docs/systems/training.md`, `docs/port/README.md` (2026-12-10).
- The open work: `docs/port/todo.md`.
- The BT3 systems referenced: `docs/systems/combat.md`, `docs/systems/fighter.md`, `docs/systems/ai.md`.
