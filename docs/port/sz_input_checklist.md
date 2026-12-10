# SZ input checklist (the authoritative mechanic list)

Source: `Source/SS/Public/EBattlePracticeAcceptedInputsType.h` in
[WistfulHopes/SparkingZERO_ModProject](https://github.com/WistfulHopes/SparkingZERO_ModProject) (branch
`MLReleaseCandidate`). Sparking ZERO's **own** enum of every input its training mode can watch — the
canonical checklist this port measures against.

**67 inputs** (the header has `None` plus these 67). All 67 are now catalogued in `kInputTable`
(`port/src/bt3_training.c`):
- **D** = a BT3 acceptance primitive exists (a `BT3_TRAIN_*` bit from `AcceptInput`/`AcceptCommand`) and a
  drill/test covers it — **27**.
- **C** = catalogued only: no BT3 primitive yet — either SZ-only with no BT3 analogue, or the BT3 input is
  still to confirm (`cond -1` in `kInputTable`) — **40**.

| # | enum | | # | enum | |
|---|---|---|---|---|---|
| 1 | NormalMove | D | 35 | RushHFN | C |
| 2 | Step | D | 36 | RushRHNR | C |
| 3 | ShortDash | D | 37 | RushLFN | C |
| 4 | Jump | D | 38 | RushGSN | C |
| 5 | MoveUp | D | 39 | PowerSmash | D |
| 6 | MoveDown | D | 40 | JustSmash | C |
| 7 | RushAttack | D | 41 | FullPowerSmash | D |
| 8 | RushInAttack | C | 42 | VanishingAssault | D |
| 9 | SmashAttack | D | 43 | DragonDashAttack | C |
| 10 | Guard | D | 44 | DragonHoming | C |
| 11 | GuardUp | D | 45 | DragonSmash | C |
| 12 | GuardDown | D | 46 | BurstSmash | C |
| 13 | Throw | C | 47 | VanishingAttack | D |
| 14 | Charge | D | 48 | LightningAttack | C |
| 15 | RushKidan | D | 49 | ChaseChange | C |
| 16 | SmashKidan | D | 50 | Ascertain | C |
| 17 | Repel | C | 51 | SuperAscertain | C |
| 18 | RevengeCounter | C | 52 | SuperCounter | D |
| 19 | ThrowEscape | C | 53 | ZCounter | D |
| 20 | Skill | D | 54 | SparkingRush | C |
| 21 | Blast | D | 55 | HyperSmash | C |
| 22 | UltimateBlast | D | 56 | HighSpeedMove | C |
| 23 | Change | D | 57 | SuperHighSpeedMove | C |
| 24 | Transform | C | 58 | BlastCombo | C |
| 25 | DragonDash | D | 59 | SparkingCombo | C |
| 26 | ZBurstDash | C | 60 | StepInSway | C |
| 27 | Soar | D | 61 | BurstMeteor | C |
| 28 | Swoop | D | 62 | DashAttack | C |
| 29 | SmashPassive | C | 63 | DashRising | C |
| 30 | WallPassive | C | 64 | DashBlow | C |
| 31 | DragonDashPassive | C | 65 | DownThrow | C |
| 32 | MoveStandup | C | 66 | FastAvoidance | C |
| 33 | RushFLK | C | 67 | ParrySmash | C |
| 34 | RushSCN | C | | | |

The **40 C** entries fall into three kinds:
- **SZ-only / new mechanics** (no BT3 analogue): Ascertain, SuperAscertain (Perception), the Sparking-only
  set (SparkingRush, HyperSmash, HighSpeedMove, SuperHighSpeedMove, BlastCombo, SparkingCombo), the passives
  (Smash/Wall/DragonDashPassive), ZBurstDash, DragonDashAttack/Homing/Smash, BurstSmash, BurstMeteor,
  LightningAttack, ChaseChange, ParrySmash, the six `Rush*` variants (character-specific).
- **BT3 input not yet confirmed** (`cond -1`): Throw, RushInAttack, StepInSway, FastAvoidance, Transform,
  Repel, RevengeCounter, ThrowEscape, JustSmash, MoveStandup, DashAttack/Rising/Blow, DownThrow.
- **Mechanic, not an input edge**: some of the above are state, not a button.

## Where else to search (beyond this enum)

- **Action / state enums** — `Source/SS/Public/EKoratAction*.h`, `ECharacterBattleState.h`, `EBattleStatus.h`,
  `EBattleSettleAttackType.h`. What an input *does* and the fighter states (the SZ side of a keep/disable).
- **Per-character move sets** — SZ's Unreal data tables (`FModel` / `UAssetAPI` / `repak`), or the in-game
  Command List; the modding community publishes dumps. A character is `FKoratCharacterDataList` (an `FName`
  key) + DataTable row + per-character Blueprint (`ASSCharacter`), loaded via `FCharaReaderLoadData`.
- **The numbers themselves** — damage, timings, gauges, windows are **UE5 Blueprint / data-asset variables**;
  extracting them (UAssetAPI against the Blueprint CDO, or data-table dumps) feeds the params layer (see
  `docs/port/gameplay_port.md` "Data"). Study a **new-character mod** to see a character's definition in full.
- **The BT3 side** — the 114 `BtlInput_TestAction` conditions (`include/battle/btl_char_ctl.h`) and action
  ranges (`docs/systems/combat.md`), which each SZ input maps onto.

## How to use this

Every input is catalogued. Turn a **C** into a **D** by finding its BT3 input, adding it to
`Bt3Training_AcceptInput`/`AcceptCommand`, and giving it a drill + judgment test — or, for the SZ-only ones,
building the mechanic (Perception, Sparking unlocks, dash/dodge) in `gameplay_port.md`.
