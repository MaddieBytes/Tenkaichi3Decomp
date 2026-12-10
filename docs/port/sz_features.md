# Sparking ZERO features beyond battle mechanics (survey)

The port's goal is broader than battle logic. This maps SZ's non-battle systems to what BT3 already has, and
marks what is portable, what needs data extraction, and what is SZ-only. Grounded in the mod project's enums
(`Source/SS/Public/E*`) and the official guides; BT3 side from `docs/systems/menu_overlay.md`.

## SZ systems and BT3 cousins

| SZ system | Evidence (mod project) | BT3 cousin (`menu_overlay.md`) | Portability |
|---|---|---|---|
| Episode Battle (story) | story/mission enums | Dragon History (modes 6..10, 3) | content-heavy; needs SZ cutscene/story data |
| **Custom / Dramatic Battle** (a full battle editor: cuts, direction, conditions, triggers, text, images) | `EKoratDramatic*` (a large family), `EKoratMenuDramaticMode` | none — BT3 has no custom-battle editor | **SZ-only, big**; could MVP on BT3's script/AI |
| Battle Training | `EBattlePractice*` | Ultimate Training (modes 44..45) | **done** (this repo's training harness) |
| World Tournament | tournament enums | Dragon World Tour (modes 33..35) | both have; restyle/integrate |
| Mission select / Survival | `EKoratModeHUNClearRank`, mission enums | Mission 100 (14..16), Survival (17..19) | BT3 has the modes; SZ content differs |
| Sim / "Ultimate Battle" | `EKoratModeNSRSelectMode` etc. | Sim Dragon (modes 20..23) | both have |
| Online (ranked/player/lobby/tournament) | `EKoratBattleOnlineMode`, `EDebugOnlineBtl_*` | port's Tenkaichi Budokai Online | **port already has it** |
| Character select / sort / reader | `EKoratCharaPanelMode`, `EKoratCharaSortMenuElementsType`, `ECharaSelect*` | character/stage/music select (menu_d) | both; SZ look differs |
| Customization (outfits, accessories, abilities, type) | `ESSCharacterItem*`, `EKoratCharacterEquipSettingSaveTarget` | Evolution Z (modes 48..50) | both |
| Shop (capsules) | shop enums | Shop (mode 50) | both |
| **Battle HUD** (health / Ki / Sparking / Skill Count, attack panel) | `EKoratCharacterHUDStatusReq`, `EKoratBattleMenu`, guides | BT3 HUD (different gauges) | **portable UI**, pairs with the Sparking / skill-count logic |
| Emotes, player cards, titles/portraits | `EEmote*`, card/title enums | BT3 has none/minimal | small, cosmetic, data/UI |
| Pause / result | `EKoratBattlePause*`, `EKoratBattleRetireMode` | pause/result exist | both |

## The three kinds of work

- **Design/UI in the port** (no SZ data needed now): battle HUD, menu look, mode-select restyle, pause/result.
- **Needs SZ data** (blocked on extraction): story, mission content, per-character cards/emotes, Custom Battle
  assets.
- **SZ-only mechanics/systems** (not in BT3): the Custom/Dramatic Battle editor; the Sparking/Skill-Count
  battle layer (partly built in pure logic already).

## Candidates, and what each needs

- **Battle HUD (SZ layout).** Visible, self-contained; pairs with the Sparking gauge and Skill Count we have
  logic for. UI/rendering (port/src/gs), needs a build to see. No data extraction needed to design.
- **Custom (Dramatic) Battle, MVP.** SZ's signature mode; huge full version, but a small version could reuse
  BT3's script/AI and a simple conditions editor. Big; design first.
- **Player cards / emotes / titles.** Small, cosmetic; needs some data + UI.
- **Mode-select menu restyle.** UI-only; lower risk.

## Recommendation

The **battle HUD** is the highest-value next step that "ports SZ stuff" visibly and reuses the Sparking /
skill-count logic — and it does not need data extraction to design. The Custom Battle editor is the most
distinctive but needs a design pass first.

Sources to keep pulling from: the mod project `Source/SS/Public` enums (this file's evidence column), the
official guides, and — when there is a PC — the game's Unreal data assets (`docs/port/gameplay_port.md`
"Data").
