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

## Where this lives

- The harness and its wiring: `docs/systems/training.md`, `docs/port/README.md` (2026-12-10).
- The open work: `docs/port/todo.md`.
- The BT3 systems referenced: `docs/systems/combat.md`, `docs/systems/fighter.md`, `docs/systems/ai.md`.
