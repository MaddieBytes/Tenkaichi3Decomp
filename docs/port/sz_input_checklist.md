# SZ input checklist (the authoritative mechanic list)

Source: `Source/SS/Public/EBattlePracticeAcceptedInputsType.h` in
[WistfulHopes/SparkingZERO_ModProject](https://github.com/WistfulHopes/SparkingZERO_ModProject) (branch
`MLReleaseCandidate`). This is Sparking ZERO's **own** enum of every input its training mode can watch —
i.e. the game's definition of its battle inputs. It is the canonical checklist this port should measure
against, not a guess from guides.

**67 inputs** (the header has `None` plus these 67; earlier notes said "75", which was wrong). Our training
catalog `kInputTable` (`port/src/bt3_training.c`) maps **17** of them. The other **50** are unmapped.

Legend: **M** = in `kInputTable` (an input/drill exists); **—** = not mapped yet.

| # | enum | | # | enum | |
|---|---|---|---|---|---|
| 1 | NormalMove | — | 35 | RushHFN | — |
| 2 | Step | — | 36 | RushRHNR | — |
| 3 | ShortDash | M | 37 | RushLFN | — |
| 4 | Jump | — | 38 | RushGSN | — |
| 5 | MoveUp | — | 39 | PowerSmash | — |
| 6 | MoveDown | — | 40 | JustSmash | — |
| 7 | RushAttack | — | 41 | FullPowerSmash | — |
| 8 | RushInAttack | — | 42 | VanishingAssault | M |
| 9 | SmashAttack | — | 43 | DragonDashAttack | — |
| 10 | Guard | M | 44 | DragonHoming | — |
| 11 | GuardUp | M | 45 | DragonSmash | — |
| 12 | GuardDown | M | 46 | BurstSmash | — |
| 13 | Throw | — | 47 | VanishingAttack | M |
| 14 | Charge | M | 48 | LightningAttack | — |
| 15 | RushKidan | — | 49 | ChaseChange | — |
| 16 | SmashKidan | — | 50 | Ascertain | — |
| 17 | Repel | M | 51 | SuperAscertain | — |
| 18 | RevengeCounter | M | 52 | SuperCounter | M |
| 19 | ThrowEscape | M | 53 | ZCounter | M |
| 20 | Skill | — | 54 | SparkingRush | — |
| 21 | Blast | M | 55 | HyperSmash | — |
| 22 | UltimateBlast | — | 56 | HighSpeedMove | — |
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

So **50 inputs are not mapped**. Many are SZ-specific (DragonDash/ZBurstDash/Soar/Swoop, the Speed-move
combos, the Sparking-only SparkingCombo/SparkingRush/HighSpeedMove, ParrySmash, Ascertain/SuperAscertain).
Mapping each is the per-mechanic work of `docs/port/gameplay_port.md`.

## Where else to search (beyond this enum)

The enum names the *inputs*. The **actions, states and per-character moves** are elsewhere in the same mod
project and in the game data:

- **Action / state enums** — `Source/SS/Public/EKoratAction*.h` (`EKoratActionCategoryType`,
  `EKoratActionAttackType`, `EKoratActionConditionDown`, body pitch/yaw modes, …), `ECharacterBattleState.h`,
  `EBattleStatus.h`, `EBattleSettleAttackType.h`. These describe what an input *does* (the action system) and
  the fighter states — the SZ side of a "keep / disable" disposition.
- **Per-character move sets** — SZ's own data tables (Unreal assets). Tools: `FModel` or `UAssetAPI` + `repak`
  on the game's `.pak` files; the modding community publishes data-table dumps. This gives each character's
  Skills / Supers / Ultimates (the `Blast`/`Skill`/`UltimateBlast` contents).
- **In-game move list** — SZ's pause-menu / training "Command List" shows every command per character. It is
  the authoritative input list in human form, and what the training mode teaches.
- **Community references** — a Sparking ZERO wiki / move-list database for cross-checking names and inputs
  (use to confirm, not as the source of truth).
- **The port's own BT3 side** — the 114 `BtlInput_TestAction` conditions (`include/battle/btl_char_ctl.h`)
  and the action ranges (`docs/systems/combat.md`) are the BT3 checklist to map each SZ input onto.

## How to use this

Take each `—` row, find its SZ input and BT3 analogue, add it to `Bt3Training_AcceptInput`/`AcceptCommand`,
give it a drill and a judgment test, and mark it **M**. That is Phase 1 of `docs/port/gameplay_port.md`.
