# More characters and animations: sourcing from BT4

The main goal is content, not just mechanics. The best source is **BT4 (Budokai Tenkaichi 4)**, not Sparking
ZERO — because BT4 is a mod of BT3 and therefore **BT3-engine format**, while SZ is UE5 and would need asset
conversion.

## What BT4 is

Team BT4's **fan mod of Dragon Ball Z: Budokai Tenkaichi 3** (disc `SLUS_219.78`, "Beta 14 Rev2"). It adds the
Dragon Ball Super characters (Goku Black / SSJ Rosé, Ultra Instinct Goku, Hit, Cabba, ...), outfit select, 35
stages (Super ones included) and missions — **in BT3's own formats**, on BT3's engine. So its characters,
skeletons and animations are the kind this port already loads (TBO / disc archives), not UE5 assets.

## Where the characters and animations actually live

On the **BT4 disc** (B14 Rev2 ISO), not in any repository. The reference for running them is
**BT4decomp** ([NauTaro/DBZ-BT4-Tag-Team-Decomp](https://github.com/NauTaro/DBZ-BT4-Tag-Team-Decomp)) — which
is a **fork of this codebase** (Tenkaichi3Decomp, upstream 0.1.39.5) with a `bt4_*` layer. That layer is the
map of what BT4 data support needs:

- `port/tools/bt4_disc.py` — the BT4 disc layout (`BIN/DBZ4.BIN`, `PZS4US*.AFS`, archive names `pzs4us*`).
- `port/src/gs/match_characters.inc`, `BT4_PROFILE.md` — roster / character data.
- `src/battle/bt4_private_moves.inc` — BT4 character moves.
- `include/battle/bt4_balance.h`, `bt4_beam_parry.h`, `bt4_body_change.h`, `bt4_potara.h`,
  `bt4_private_balance.h`, `port/include/bt4_goku_costumes.h`, `bt4_jiren_voice.h` — BT4's mechanic / data
  additions tied to those characters.
- `src/battle/bt4_regression.c` — checks.

So BT4 characters are not loose assets: they come with BT4's roster ids, move tables and the code paths above.

## Two routes

**A. Adopt BT4decomp's BT4 layer (run BT4's data).** Same codebase lineage, so this is a rebase/merge rather
than a rewrite: bring in the `bt4_*` layer and the disc handling, point the port at a BT4 ISO. This gets the
**whole roster, animations, stages and moves** at once. Cost: a large merge, needs the BT4 ISO, and it means
becoming BT4decomp rather than BT3-with-more-characters.

**B. Add selected BT4 characters to the BT3 port.** Extract the TBO character assets (model, skeleton,
animations) from the BT4 ISO and wire them up with roster data, move tables and a character-select entry —
the port's `charslots` branch exists for added characters. Gets a few characters without adopting BT4. Cost:
laborious per character, and each still needs its move/balance data (which BT4's code carries), so a
half-port can behave differently.

## What the BT3 side needs either way

- Character slots beyond BT3's roster (the `charslots` branch / added characters, already outside the data
  folder).
- Character data: stats, move table, skills (BT3's `BattleMember` / roster tables and the action scripts).
- Model / skeleton / animation loading in BT3's TBO formats (the port already loads these for BT3).
- A character-select entry and a name (names for added fighters live in a `fighters.txt`, as BT4 does).

## Caveats

- **Licensing/derivation.** BT4 is Team BT4's derivative fan work; its assets are not freely redistributable.
  BT4decomp is AGPL. Using the user's own BT4 ISO at runtime is how BT4decomp stays clean; redistributing
  pulled assets is not.
- **Need the ISO.** Everything here needs a BT4 B14 Rev2 ISO, which we do not have on this machine — the same
  "no game data here" limit as the SZ extraction.

## Recommended next step

Read BT4decomp's `bt4_*` files and `bt4_disc.py`, diff them against our tree (same lineage), and write a
merge plan. That tells us exactly how much of route **A** is a merge versus new work, and whether route **B**
is worth doing per character. It is research we can do now (GitHub, no game data needed); building and the
ISO come later.

## Found: the BT4 disc is here, and its archive format

The BT4 ISO (`DBZBT4PS2B14REV2.rar` -> `SLUS_219.78.DBZBT4B14REV2.iso`, 5.4 GB) is a **B14 Rev2, Spanish**
image: `port/tools/bt4_disc.py`'s `identify()` returns `es`, and the three base programs match the profile's
SHA-1s. So this is the exact build BT4decomp supports.

**BT4's archives are not plain CRI AFS.** `DATA/PZS4US*.AFS` do not start with `AFS\0`; they are the game's
files **concatenated with no per-file header**. The split table lives in **`BIN/DBZ4.BIN`** (BT4's index): for
each part, find the string `pzs4usN.afs\0`, take the 16-byte header at `string-16` = `{0, 0x11A+count*2,
count, count}`, and a `u16` sector count per entry at `+0x11A`. Entry `i` is `sectors[i]*2048` bytes,
contiguous; it is written as `pzs4usN/0000i.bin`. (This is exactly what BT4decomp's `port/setup/native.cpp`
`step_data` does; its `port/tools/extract_disc.py` is the BT3 AFS one and does not apply.)

Verified by splitting `PZS4US0.AFS`: **50,503 files** (table valid). The other parts parse too:
`PZS4US1` 3,400, `PZS4US2` 32,774, `PZS4US3` 30,000. Extracted to the gitignored `port/build/bt4/`
(`afs_src/` the raw AFS, `afs/pzs4us0/` the loose files). bsdtar reads the ISO fine (7z refuses the AFS);
`SLUS_219.78` extracts as a valid PS2 ELF.

**Next:** extract parts 1..3 the same way, then identify which file ids are characters / models / animations.
The loose files are BT3-engine assets (some are `Bpe_Decode`d at runtime, see `docs/systems/files_and_assets.md`);
the id -> character mapping comes from BT4's roster / move data (`bt4_private_moves.inc`, `bt4_balance.h`) or
content probing.
