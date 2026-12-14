How Endorfun is put together
============================

What is known about the original, from the binaries. Addresses are in `ENDORF95.EXE`.

The files
---------

| File | What it is |
|---|---|
| ENDORF95.EXE | The game for Windows 95 / NT, PE32, plus its resources (menu, dialogs, strings) |
| ENDORFUN.EXE | The same game for Windows 3.1 (NE, 16-bit); same code, kept for reference |
| CD_EFUN.EXE | The CD's launcher |
| ENDORFUN.BVW | Defaults and the list of level sets (chunks, `docs/FORMATS.md`) |
| ENDOISMS.TXT | The "Endoisms": the messages shown on winning or losing a level |
| ELVRL/*.ELV | 42 level sets (title, description, pictures, music, levels) |
| ART/ | IFF ILBM / PBM pictures: textures, title, the win and lose pictures |
| RLOOPS/ | The music: WAV loops, played over and over |
| SFX/ | The sound effects |

The CD has mangled names (`X102RHYT.WAV` for `!102RHYT.WAV`): `path_join` in files.c turns the
names the game asks for into the CD's.

The program
-----------
Microsoft Visual C++ 2.x, linked incrementally (`docs/MATCHING.md`). It is built from:

- the Cinematronics graphics library also found in Microsoft's 3D Pinball (`gdrv`, `memory`,
  the polygon filler): 8-bit DIBs with an identity palette, blitted to the window
- Microsoft's `DIB.C` sample (loading and drawing DIBs)
- the WindowsMAKER run-time (`BLD_` names in the Windows 3.1 build): the dialogs and child
  windows, generated from a design file (the resources' `#LINE` entries keep the generated
  `.RC`, with the `IDM_` names of the menu commands)
- the game itself: the board and cube drawn in 3D with a software texture mapper, an IFF
  loader, the rules, the sound and CD music, files

The game
--------
- The board: 11 x 11 squares, an array of 10-byte entries at 0x0042be4e (+0 kind, +1 colour, +2,
  +8). The cube rolls on it; its six faces are coloured, and the colour on top after a roll comes
  from the transition table at 0x00435930 (10-byte entries: the faces, then the next set for each
  direction: 0 left, 1 right, 2 up, 3 down).
- The game state, 0x79b bytes at 0x0042bce0 (state word first: 2 is playing), is what a saved
  game holds, written as it is (`files_save_game`).
- Levels: 463-byte records, an array of them (0xfd34 bytes) for the set's levels and one for its
  bonus levels; the current level is at 0x0042bcd0.
- High scores: 0x106 bytes, a count then ten 26-byte entries (name, score), one file per level
  set.
- Timing: a Windows timer; the game runs while the window has the focus (`window_focus`), and
  Space / P pause it.

Bugs of the original
--------------------
Kept in the C, marked `BUG:`:

- `files_load_level_set`: the LVDS chunk ID is only checked after an error
- `gdrv_fill_bitmap`: rows stepped by the width, not the stride (as in Pinball)
- `ilbm_load_body`: the picture's height is compared with the bitmap's width
- `v3_to_spherical`: `z * x` where `x * x` was meant
- `poly_scan`: a step is used uninitialised when a row has a single point
- `sound_shutdown`: closes MCI device 0, not the CD's
- `cd_play_from`: the start's frames are worked out wrong
- `sound_effect`: allows one variant past a kind's effects
- `wav_load`: leaves the file open on an error
- `view_look_at`: a NULL eye would be read (never called so)
- `random_empty_square` (game, to be written): skips square 0 when it wraps around
