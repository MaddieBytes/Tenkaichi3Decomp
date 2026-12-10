# Passoff — Sparking ZERO battle mechanics port

Handoff written at commit **`7e1dd95`** (branch `main`). Everything is pushed. This note says what is done,
what is verified, and what to do next — especially on the machine that has **Sparking ZERO** installed, which
is where the real parameter values come from.

## TL;DR

- The SZ **battle mechanics are implemented as pure, unit-tested C modules** (no game memory): Sparking, the
  defensive reads/counters/dodges, the offensive combos + follow-ups, and a `Bt3Combat` state machine that ties
  them together, plus an SZ HUD display model. The Classic/Standard **control schemes are wired** into the input.
- **None of the mechanics are wired into a live fight yet.** That, and replacing the placeholder numbers with
  SZ's real values (needs the SZ machine), are the next steps.
- The PC port **builds and runs**: `install.py` produces `port/build/bt3_64`, self-test passes, and it runs in a
  window (Vulkan). It needs a **BT3 disc image** (USA, `SLUS-21678`) — not SZ data.
- There is a scripted **SZ showcase** to see the actions (`BT3_SZ_DEMO=1`), but it was not confirmed visually.

## Repo layout (the SZ work)

Modules in `port/src/` (headers in `port/include/`), each with a test in `port/tests/<name>/`:

| Module | What it decides | Test |
|---|---|---|
| `bt3_sparking.c` | Sparking gauge: fills by charge, starts at full with a stock, drains | `tests/sparking` |
| `bt3_perception.c` | Super Perception read / Sonic Sway (vs a rush) | `tests/perception` |
| `bt3_counters.c` | Revenge Counter (R3, skill) / Super Counter (tight window) | `tests/counters` |
| `bt3_evasion.c` | High-Speed Evasion / Step-in Sway | `tests/evasion` |
| `bt3_offense.c` | Rush chain, Smash/Power Smash, Lift/Grand, Vanishing Assault, follow-ups | `tests/offense` |
| `bt3_combat.c` | The state machine: one call/frame -> the SZ action + spend | `tests/combat` |
| `bt3_hud.c` | SZ HUD display model (bars, Ki, Sparking, skill count) | `tests/hud` |
| `bt3_controls.c` | Classic/Standard control schemes (wired into input) | `tests/controls` |
| `bt3_sz_demo.c` | Scripted demo: drives one CPU fighter through SZ actions | `tests/sz_demo` |

Also from the training work: `bt3_training.c`, `bt3_training_menu.c`, `bt3_zcounter2.c`, `bt3_bombardment.c`,
`bt3_gameplay_rules.c` (older, already wired).

Docs to read, in this order:

- `docs/port/gameplay_port.md` — the plan and **every mechanic's rules + the `bt3_combat`/`bt3_offense` design**.
- `docs/port/sz_input_checklist.md` — SZ's own 67 accepted inputs (`EBattlePracticeAcceptedInputsType`), status.
- `docs/port/sz_features.md` — SZ's non-battle systems vs BT3 (modes, HUD, customization).
- `docs/port/todo.md` — the short task list.

## Build and run (needs a BT3 disc, not SZ)

The port needs the **Budokai Tenkaichi 3 USA disc** (`SLUS-21678`); it contains no game data. It does **not**
need Sparking ZERO to build or run — the SZ mechanics are reimplemented in C.

```
python3 install.py --iso "Dragon Ball Z - Budokai Tenkaichi 3 (USA) (En,Ja).iso"    # 64-bit build + self-test
./play.sh                                                                            # play
BT3_SZ_DEMO=1 BT3_64=1 port/run.sh demo                                               # the SZ showcase
```

Environment knobs: `BT3_64=1` (use the 64-bit build), `BT3_SZ_DEMO` / `BT3_SZ_DEMO_SIDE` (showcase and side),
plus the usual port ones (`BT3_GS`, `BT3_WIDE`, `BT3_DATA`, …). Game data and build output are git-ignored
(`gamedata/`, `port/build/`, `*.iso`); nothing of the disc is in the repo.

The 64-bit build needs `clang`, `llc` (LLVM), `SDL3-devel`, and Python `clang.cindex`. One build fix is in
`port/tools/ptr32.py` for clang 23 (it reports "should return a value" as an error on a few old-style functions).
The 64-bit build is **experimental** per the port notes (sound, movie and saving not fully tested).

## Verified vs. not

- **Tests**: every module above has a standalone ASan/UBSan test; `port/tests/*/test_*.c`. They pass.
- **Build**: `install.py` completes; `port/build/bt3_64` runs; self-test "the demo fight ran to its end".
- **Not done**: the mechanics are **not wired into a live fight**; the showcase was launched but **not confirmed
  visually**; real SZ parameters are placeholders.

## Next steps

1. **Verify/tune the showcase** (`bt3_sz_demo.c`, `BT3_SZ_DEMO=1`). It likely stands still and whiffs. Fixes:
   shorten the charge phase (30 s is long), have it step toward the opponent, and log the current SZ phase to
   stderr so it can be matched against what is on screen.
2. **Wire `Bt3Combat_Update` into the battle.** Call it once per fighter per frame (e.g. in `Battle_Update` for
   the human side, or in `BtlAi_SendInput` for a CPU side), feed it the fighter's buttons plus the fight context
   (incoming-hit kind and frames-to-impact, Ki, skill count, stock), and map the returned action to BT3 actions
   (e.g. Sparking -> `BtlCtrl_SetMaxPower`; Read/Sway -> guard/counter actions; offense -> action requests).
   Gate it **off in replays and online**, behind a setting.
3. **Extract SZ's real values** (see below) and drop them into the params structs to replace the placeholders.

## On the machine with Sparking ZERO: extract the real parameters

The mechanics' **logic is done**; the **numbers are invented**. SZ's values live in **UE5 Blueprints and data
assets**, so they must be pulled from the game. This is the highest-value work only that machine can do.

- **Tools**: `FModel` (browse/export `.pak` contents) and `UAssetAPI` (read DataTables and Blueprint defaults);
  `repak` to unpack. DataTables are the easiest; Blueprint variables come from the Blueprint's CDO via UAssetAPI.
- **Know what to look for** from the mod project
  [WistfulHopes/SparkingZERO_ModProject](https://github.com/WistfulHopes/SparkingZERO_ModProject) —
  `Source/SS/Public/`: `EBattlePracticeAcceptedInputsType` (the 67 inputs), `EKoratAction*` (action categories and
  parameters), `EBattleStatus`, `ECharacterBattleState`, `EAutoRecoverSpGaugeAndSkillStockType`. These name the
  enums/structs the game uses, so exports can be matched to them.
- **What to extract, and where it plugs in** (each is a `struct` with `*_DefaultParams`; a loader should override
  the defaults):

  | Extract | Fill |
  |---|---|
  | Sparking gauge max, charge fill rate, drain rate, skill cost | `Bt3SparkingParams` (`bt3_sparking.h`) |
  | Read window, sway window, Ki/skill/blast costs | `Bt3PerceptionParams` (`bt3_perception.h`) |
  | Revenge skill cost, Super Counter window | `Bt3CounterParams` (`bt3_counters.h`) |
  | Evasion / step-link windows | `Bt3EvasionParams` (`bt3_evasion.h`) |
  | Smash/Power charge frames, chain length, follow-up window | `Bt3OffenseParams` (`bt3_offense.h`) |

- **Pipeline**: export to JSON/CSV -> normalise to small params files -> load in the port (like any other data)
  -> the mechanic reads its struct. This is the pattern `bt3_sparking.c` already demonstrates
  (`Bt3Sparking_DefaultParams` + a params argument). Nothing SZ-specific should end up as a C literal.
- **Also useful**: the per-character move sets (each character's Skills / Supers / Ultimates) to drive the
  offense choices and the input catalog. `docs/port/sz_input_checklist.md` marks which of the 67 inputs are still
  catalogued-only (C) — the SZ data helps finish those.

**Do not commit any extracted SZ data.** Keep params files out of the repo (or as clearly-derived, small tables
you are comfortable shipping); the game data itself never goes in.

## Caveats / design notes

- The mechanics are **offline only** by design; like the existing Tech fixes, keep them out of replays and online
  (replays were recorded with the game's own rules; online needs both sides to agree).
- The 64-bit port build is experimental; if something breaks in sound/movie/saving, the 32-bit gcc build is the
  reference (needs the 32-bit toolchain + SDL3).
- The `bt3_sz_demo` showcase and the training harness are separate: training drives drills/judgments; the
  showcase drives one CPU fighter through SZ actions.
- Character/BT4 work is parked (see `docs/port/bt4_content.md`); it is not needed for the SZ mechanics.
