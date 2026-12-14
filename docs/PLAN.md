Plan
====

Where the work stands, and what comes next. Kept exact: update it with every commit that changes
the status.

1. Map the original (done)
--------------------------
- [x] PE reader, listing, cross references, resource dump (`decomp/tools/pe.py`, `eftool.py`)
- [x] Function finder: 1025 functions, 590 in the game, 435 in the C run-time
  (`decomp/functions.txt`)
- [x] Object file boundaries from the incremental linker's padding (the table in `docs/DECOMP.md`)
- [x] `decomp/symbols.txt` generated from the C (`symbols.py scan`), names shown in the listings

2. Readable C (in progress: 256 of 590 game functions)
--------------------------------------------------------
- [x] polygon.c, palutil.c, dib.c, board.c, view3d.c, math3d.c, textsize.c, matrix.c, ilbm.c
- [x] strings.c, sound.c, files.c, memory.c, gdrv.c, window.c
- [ ] game.c, 0x00418300-0x0041ae10 (110): rules, timing, scores, the cube's moves. Started:
  `game_init`, `game_move`, `rand_range`, `random_empty_square` understood (see the comments in
  the listing notes in docs/NOTES.md), not written yet
- [ ] main.c, 0x0041cfd0-0x0041e483 (24): WinMain, the frame window, the menu commands
- [ ] ui.c, 0x00411c60-0x00416e70 (77): child windows, dialogs (options, level-set editor,
  high scores)
- [ ] wm_runtime.c, 0x0040a2b0-0x0040d620 (90): the WindowsMAKER run-time (`BLD_` functions)
- [ ] stubs.c, 0x0041c270-0x0041c3a0 (20 empty hooks)
- [x] `docs/FORMATS.md`, `docs/DECOMP.md`; `docs/NOTES.md` and `docs/NAMES.md` started

3. The port (not started)
-------------------------
The game C calls Windows by name; `src/sys/win32.h` maps every call to a `w32_` function
(declared, none written yet). To do, on SDL2:
- [ ] `exe_data_load()`: read the initialised tables marked `EXE_DATA` from the player's
  `ENDORF95.EXE` (checked by SHA-1), plus its menu, dialogs and strings
- [ ] window and GDI: one 8-bit framebuffer with a palette, DIBs blitted into it, `TextOut` with
  a built-in font, scaled to the window
- [ ] messages, timers, keyboard, mouse (relative, for the mouse steering), gamepad
- [ ] sound: WAV loops and effects through SDL audio; the CD audio from the player's ripped
  tracks if present
- [ ] the menu and dialogs drawn by the port from the EXE's resources
- [ ] files: the CD's mangled names (`path_join`), any letter case, saves in the user's folder
- [ ] CMake target `endorfun`; Linux (sniper), Windows (MSVC, MinGW), Android (SDL2's project, the
  player picks the game files, as in micromandecomp)
- [ ] headless run on Linux with screenshots of the title and a level

4. Matching (tooling only)
--------------------------
- [x] `docs/MATCHING.md`, `decomp/tools/match.py` (needs `MSVC_DIR` with Visual C++ 2.x and Wine)
- [ ] find the compiler flags; no function is claimed to match yet

5. Project
----------
- [x] README, BUILDING, CHANGELOG, COPYING (GPL-3), `licenses/`
- [x] CI (`.github/workflows/build.yml`): the game C built on Linux (sniper), Windows (MSVC) and
  MinGW; `symbols.txt` and `prototypes.h` checked to be up to date

Next
----
1. game.c (the rules), then main.c: with these the game's flow is all in C.
2. `src/sys`: enough of the Win32 layer to draw the board offscreen from the player's files and
   check `board.c`, `ilbm.c` and `polygon.c` against screenshots of the original under Wine.
3. ui.c and the WindowsMAKER run-time, or the port's own menu and dialogs in their place.
