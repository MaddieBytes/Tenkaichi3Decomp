# SZ input checklist (the authoritative mechanic list)

Source: `Source/SS/Public/EBattlePracticeAcceptedInputsType.h` in
[WistfulHopes/SparkingZERO_ModProject](https://github.com/WistfulHopes/SparkingZERO_ModProject) (branch
`MLReleaseCandidate`). This is Sparking ZERO's **own** enum of every input its training mode can watch —
the game's definition of its battle inputs, and the canonical checklist this port measures against.

**67 inputs** (the header has `None` plus these 67; earlier notes said "75", which was wrong). The catalog
`kInputTable` (`port/src/bt3_training.c`) now lists **30** of them; **37** remain. A `M` means catalogued in
`kInputTable` (an accepted input / drill) — some of those still have the BT3 input unverified (`cond -1`).

| # | enum | | # | enum | |
|---|---|---|---|---|---|
| 1 | NormalMove | M | 35 | RushHFN | — |
| 2 | Step | M | 36 | RushRHNR | — |
| 3 | ShortDash | M | 37 | RushLFN | — |
| 4 | Jump | M | 38 | RushGSN | — |
| 5 | MoveUp | M | 39 | PowerSmash | — |
| 6 | MoveDown | M | 40 | JustSmash | — |
| 7 | RushAttack | M | 41 | FullPowerSmash | — |
| 8 | RushInAttack | M | 42 | VanishingAssault | M |
| 9 | SmashAttack | M | 43 | DragonDashAttack | — |
| 10 | Guard | M | 44 | DragonHoming | — |
| 11 | GuardUp | M | 45 | DragonSmash | — |
| 12 | GuardDown | M | 46 | BurstSmash | — |
| 13 | Throw | M | 47 | VanishingAttack | M |
| 14 | Charge | M | 48 | LightningAttack | — |
| 15 | RushKidan | M | 49 | ChaseChange | — |
| 16 | SmashKidan | M | 50 | Ascertain | — |
| 17 | Repel | M | 51 | SuperAscertain | — |
| 18 | RevengeCounter | M | 52 | SuperCounter | M |
| 19 | ThrowEscape | M | 53 | ZCounter | M |
| 20 | Skill | M | 54 | SparkingRush | — |
| 21 | Blast | M | 55 | HyperSmash | — |
| 22 | UltimateBlast | M | 56 | HighSpeedMove | — |
| 23 | Change | M | 57 | SuperHighSpeedMove | — |
| 24 | Transform | M | 58 | BlastCombo | — |
| 25 | DragonDash | — | 59 | SparkingCombo | — |
| 26 | ZBurstDash | — | 60 | StepInSway | M |
| 27 | Soar | — | 61 | BurstMeteor | — |
| 28 | Swoop | — | 62 | DashAttack | — |
| 29 | SmashPassive | — | 63 | DashRising | — |
| 30 | WallPassive | — | 64 | DashBlow | — |
| 31 | DragonDashPassive | — | 65 | DownThrow | — |
| 32 | MoveStandup | — | 66 | FastAvoidance | M |
| 33 | RushFLK | — | 67 | ParrySmash | — |
| 34 | RushSCN | — | | | |

**37 inputs are still `—`**, mostly SZ-specific: DragonDash, ZBurstDash, Soar, Swoop, the passives, the six
`Rush*` speed-move variants, the smash family (PowerSmash/JustSmash/FullPowerSmash/ParrySmash), the follow-ups
(DragonDashAttack/Homing/Smash, BurstSmash, LightningAttack, BurstMeteor, DashAttack/Rising/Blow, DownThrow),
the Sparking-only ones (SparkingRush, SparkingCombo, HighSpeedMove/SuperHighSpeedMove, BlastCombo), and the
defensive read inputs (Ascertain, SuperAscertain, ChaseChange, MoveStandup).

## Where else to search (beyond this enum)

- **Action / state enums** — `Source/SS/Public/EKoratAction*.h`, `ECharacterBattleState.h`, `EBattleStatus.h`,
  `EBattleSettleAttackType.h`. These say what an input *does* and the fighter states (the SZ side of a
  keep / disable disposition).
- **Per-character move sets** — SZ's Unreal data tables (`FModel` / `UAssetAPI` / `repak` on the `.pak` files),
  or the in-game Command List; the modding community publishes dumps. This gives each character's
  Skills / Supers / Ultimates.
- **The numbers themselves** — damage, timings, gauge rates and window lengths are **variables in UE5
  Blueprints / data assets**, not source. Getting SZ-exact values means extracting them (UAssetAPI against the
  Blueprint CDO, or data-table dumps) and feeding them in as data; see `docs/port/gameplay_port.md` "Data".
  The port's constants are placeholders until then.
- **In-game Command List** — SZ's pause / training move list, per character.
- **Community references** — a Sparking ZERO wiki / move-list database, to confirm names and inputs.
- **The BT3 side** — the 114 `BtlInput_TestAction` conditions (`include/battle/btl_char_ctl.h`) and action
  ranges (`docs/systems/combat.md`), which each SZ input maps onto.

## How to use this

Take each `—` row, find its SZ input and BT3 analogue, add it to `Bt3Training_AcceptInput`/`AcceptCommand`,
give it a drill and a judgment test, and mark it **M**. That is Phase 1 of `docs/port/gameplay_port.md`.
