# Port: current task list

Living list of open work. Big-picture order is `docs/roadmap.md`; port history is
`docs/port/README.md`. This file is the short, actionable version. The plan to port Sparking
ZERO's battle mechanics (Sparking Mode, dodges, counters) is `docs/port/gameplay_port.md`; the
wider survey of SZ's non-battle systems (modes, HUD, customization) is `docs/port/sz_features.md`.

## Training harness (active)

The harness is ported and wired (docs/systems/training.md, docs/port/README.md
2026-12-10). These are the deferred pieces:

1. **Wire `ObserveGuardCrash`.** DONE (2026-12-10): wired in `BtlHit_TestHit` where a hit lands
   through a guard state (`BtlColl_IsGuarding(opp)`); a guard that held went through
   `BtlHit_CheckGuard` instead. Not modeled: the narrower ki-exhausted break (guard result 5
   emptying ki, flag `0xBE`); a drill can test that flag later.
2. **Opponent-behaviour driver.** DONE (2026-12-10): `Bt3Training_DummyInput` wired in `BtlAiMgr_Update`
   (`src/battle/btl_ai_mgr.c`), in the per-side loop over AI-controlled fighters: any AI side the harness
   drives gets the module's pad and its own sense/think/run passes are skipped (a repeatable drill). Not
   limited to the level -1 dummy. Attacks pulse rush, guards hold guard, vanish pulses guard + left. Direct
   pad control, not the AI action scripts (those roll; a drill needs a deterministic opponent).
   **Follow-up (step 2):** the AI choosing mechanics by its rule/action layer (probabilistic) is separate.
3. **Training menu plumbing.** DONE (2026-12-10): `port/src/bt3_training_menu.c` carries a drill from the
   mode-44 lesson hand-off (`Train_Leave`) to the mode-5 lesson battle (`BtlChar_AllocAll`), source-defined
   catalog. Gated by the `training_harness` setting. Remaining: the per-lesson drill mapping (needs lesson
   content), the SZ lesson text/names (font/text packs, not source), and the settings toggle.
4. **Training settings tab.** DONE (2026-12-10): a "Training" tab in the F1 window (`port/src/gs/ui.cpp`,
   tab 10): the `training_harness` toggle (drills in Ultimate Training lessons) and a "Free-practice drill"
   picker (`training_drill`, read at the mode-6 battle start). Drill names come from the catalog
   (`Bt3TrainingMenu_DrillName`).
5. **Per-mechanic judgment tests.** DONE (2026-12-10): `port/tests/training/test_training_judgments.c`,
   table-driven. Each wired input completes its drill; each implemented judgment is raised by its mechanic.
   Wired `ActionMove` (a direction input) and `SectionChanged` (the animation id `chr+0x974` changing) in
   `Tick` — both were declared but never raised. `SWITCH` is accepted now via the `BTLC_SWITCH` command
   (`Bt3Training_AcceptCommand`).
6. **Verify in a live battle.** Blocked on roadmap stage 2 (a controllable fight); the port
   also cannot be linked on this machine (no 32-bit libgcc), so only compile-checked.
7. **Step 2: AI chooses mechanics via its rule/action layer.** Probabilistic (the AI picks among
   options), unlike the deterministic drill controller above. Needs the disc's AI act table for the
   fixed-step action ids, or a rule-set extension. A live-opponent feature, not a drill.

### R-item inputs still to verify

The authoritative checklist is `docs/port/sz_input_checklist.md` — SZ's own
`EBattlePracticeAcceptedInputsType` (67 inputs). All 67 are now catalogued in `kInputTable`
(`port/src/bt3_training.c`): **27 have a drill (D)** — a BT3_TRAIN_ primitive and a test; **40 are
catalogued only (C)** — SZ-only (Perception, the Sparking set, passives, the Rush* variants, the dash /
follow-up family) or the BT3 input is still to confirm (Throw, StepInSway, FastAvoidance, Transform,
Repel, RevengeCounter, ThrowEscape, ...). The checklist splits them and lists where to search for the
rest (the `EKoratAction*`/`EBattleStatus` enums, SZ's UE data tables via FModel/UAssetAPI, and the
in-game Command List).

Of the 17 mapped, still `cond -1` or unverified: FastAvoidance, RevengeCounter, Repel,
ThrowEscape, Transform, and StepInSway (condition 25 known, no primitive). Change (member
switch) is accepted now (the `BTLC_SWITCH` command), though its `BtlInput_TestAction` id is
not identified. SuperCounter / ZCounter / GuardUp / GuardDown have known conditions but need
verified button/command wiring and timing windows.

## Project roadmap (docs/roadmap.md)

1. Finish the fight simulation: mostly done (the fight core is fully C).
2. Headless simulation on PC: the milestone the training wiring waits on.
3. Renderer / assets / HUD: largely built.
4. Menus and everything around the fight.
5. Netplay: much already built (lobbies, tournaments, spectators).

## SZ data extraction (research, not started)

SZ's numbers and per-character move tables are UE5 Blueprint/data-asset variables, not source (see
`docs/port/gameplay_port.md` "Data"). A character is an `FKoratCharacterDataList` (an `FName` key) +
DataTable row + per-character Blueprint (`ASSCharacter`), loaded via `FCharaReaderLoadData`. Next:
- Study a **new-character mod** (Nexus / modding Discord) to see a character's definition in full, or
  dump a character's DataTable row + Blueprint with UAssetAPI / FModel.
- Use the mod project's `Source/SS/Public` headers (`EKoratCharacter*`, `EKoratAction*`, `Ess*`) for names
  and shapes.
- Build the params/data layer (`Bt3SparkingParams` is the template) so extracted values drop in without
  touching logic.

## Stale docs to refresh

- `docs/open_questions.md`: its "Not started" list is out of date (renderer, sound and the
  archives are done).
- `docs/status.md`: still ends with the "matching vs port" decision as pending, which is
  settled (this repository is the port).
- Tag the older `FAKE MATCH` functions; fix the `EftGndDust_SpawnPieceEx` prototype in
  `include/battle/eft_z.h` (floats first).
