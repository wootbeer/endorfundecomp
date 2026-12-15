File formats
============

All numbers are little-endian unless said otherwise. The chunked formats share one chunk
header, 6 bytes: a 4-character ID and a 16-bit size of the data that follows (no padding).
Readers in `src/game/files.c` and `src/game/ilbm.c`.

Level sets: `ELVRL\*.ELV`
------------------------
`files_load_level_set` (0x0040f2f0).

| Offset | Size | |
|---|---|---|
| 0 | 4 | `ELVD` |
| 4 | 2 | version: 5 to 8; 5-7 are converted on load (0x0041aad0, 0x0041abc0, 0x0041ad50) |
| 6 | 1 | number of levels |
| 7 | 1 | number of bonus levels |

Then chunks:

- `LVTL` (257 bytes, `LevelSetInfo`): title[30], win picture[13], lose picture[13], win
  loop[13], lose loop[13], texture[13], experience, difficulty, description[160]. The names are 8.3
  file names in `ART` and `RLOOPS`; defaults `ef_win.lbm`, `ef_nowin.lbm`, `!93RHYT.WAV`,
  `!200RHYT.WAV`, `texture.lbm`.
- `LVDS`: the levels, 463 (0x1cf) bytes each.
- `LVBN`: the bonus levels, the same records.

A level record (463 bytes, `Level` in `src/game/endorfun.h`; times in tenths of a second
unless said otherwise):

| Offset | Size | |
|---|---|---|
| 0x00 | 1 | nonzero: the squares are drawn without gaps |
| 0x01 | 1 | nonzero: "continued", it goes on from the level before on the same board, their times pooled |
| 0x02 | 2 | the level's time, seconds |
| 0x04 | 2 | the cube's roll time, ms |
| 0x06 | 2 | the Light Body's start square (-1: anywhere) |
| 0x08 | 2+2 | a new Simple Block every min..max tenths |
| 0x0c | 2 | a Simple Block's points |
| 0x0e | 2 | percent of the blocks kept from the level before |
| 0x10 | 2 | seconds before the blocks come faster |
| 0x12 | 2 | seconds to get to the fastest ... |
| 0x14 | 2 | ... a new block every this many tenths |
| 0x16 | 12 | Multiplier Blocks: on, delay (s), min, max, life min, life max (`LevelSpecial`) |
| 0x22 | 12 | Global Blocks, the same |
| 0x2e | 12 | Timer Blocks, the same |
| 0x3a | 2 | nonzero: a Bonus Level (Abundance) or Challenge Level (otherwise) can follow |
| 0x3c | 2 | what earns it: points / 10 (Abundance), or seconds to finish in |
| 0x3e | 2 | which LVBN record it is |
| 0x40 | 2 | the board view (`ENDORFUN.BVW`) |
| 0x42 | 13 | background picture (`ART`) |
| 0x4f | 13 | palette picture (`ART`) |
| 0x5c | 13 | texture picture (`ART`) |
| 0x69 | 13 | music loop (`RLOOPS`) |
| 0x76 | 2 | CD track |
| 0x78 | 40 | message shown when the level starts (empty: a random one from ENDOISMS.TXT) |
| 0xa0 | 61 | the 121 squares, 4 bits each, low nibble first: the walls |
| 0xdd | 2 | the number of Life Force |
| 0xdf | 30 x 8 | the Life Force (`LifeForce`): points, square (-1: anywhere), sound variant, distance to the next (-1: anywhere), time before it moves (Bonus and Challenge Levels) |

The reader checks the LVDS ID only after an error, so in a good file the chunk after LVTL is
taken as the levels whatever its ID (kept as in the original).

Board views: `ENDORFUN.BVW`
---------------------------
`files_load_options` (0x0040fba0). Chunks only, no header:

- `ECFG`, size 1: must be first (its data is not read; the next chunk header follows at once)
- `EANI`, 2 bytes, read and not used
- `EBVW`: the board views, 20 bytes each (`BoardView`): rotation x, y, z (radians), field of
  view (degrees), distance, all 32-bit floats. Up to 30.
- `FLGS`: read and not used

A chunk with another ID is not skipped: its data is read as the next header.

Saved games: `*.ESG`
--------------------
`files_save_game` / `files_load_game` (0x0040fef0, 0x0040fff0). Header `ESVG` + version 9
(16-bit), then one chunk `EGST` of 1947 (0x79b) bytes: the game's state at 0x0042bce0 as it is
in memory.

High scores: `<level set>.ehs`
------------------------------
In the install directory (INI `Options` / `Install Directory`). Header `EHSC` + version 1, then
a chunk `HISC` of 262 bytes: a 16-bit count and 10 entries of 26 bytes (name[20], time
(32-bit), a 16-bit value).

Pictures: `ART\*.BBM`, `*.LBM`
-----------------------------
IFF `FORM` / `PBM ` (Deluxe Paint II Enhanced's chunky form), one byte a pixel. Chunks read:
`BMHD` (big-endian width, height, planes, compression), `CMAP` (256 RGB triples; the loader
keeps the top 6 bits), `CRNG` (colour-cycling ranges: rate, flags (bit 1 reverse), low, high;
up to 16), `BODY` (ByteRun1). The texture picture `texture.lbm` holds the 64 x 64 textures of the
cube and the squares. A picture half the size of the bitmap is drawn mirrored into its four
quarters.

ENDOISMS.TXT
------------
Text lines (CR LF). Lines before `[Win Messages]` are said at random on losing (and when a
level has no message), the lines after it on winning.

Endorfun.ini
------------
In the Windows directory, section `Endorfun Options`: `Show Game Status`, `Save Game Alert`,
`Sound Status` (0 music loops, 1 off, 2 effects), `Color Animation`, `Textured Cube`, `Record
Winning Times`, `Mouse Sensitivity` (pixels, default 10), `Play Mode Showing`, `Quick Play
Buttons`, `Cube Left`, `Cube Right`, `Cube Up`, `Cube Down` (virtual-key codes), `Last Game
Played` (a level set's title, a leading space written as `_`). Section `Options`: `Install
Directory`. Next to the program, section `Window`: `Maximized`, `Left`, `Top`, `Right`,
`Bottom`.

File names on the CD
--------------------
`!` and `-` are not ISO 9660 characters: the CD has `X102RHYT.WAV` for `!102RHYT.WAV`. If
`RLOOPS\!102RHYT.WAV` is not found, `path_join` writes `X` for `!` and `_` for `-` in every file
name.
