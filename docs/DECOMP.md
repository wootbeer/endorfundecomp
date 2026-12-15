Decomp
======

Target: `ENDORF95.EXE` (SHA-1 `24262a44ea1ab6dca1808834865c2341eee74fdc`), a PE32 program for
Windows 95 linked by Microsoft's linker 2.50 (Visual C++ 2.x), incrementally (an import thunk
table, ILT, of 581 `jmp`s at 0x00401000), image base 0x00400000. The Windows 3.1 build
`ENDORFUN.EXE` is used for reference (it keeps the graphics library's assert strings).

Tools
-----
All in `decomp/tools`, plain Python 3 with `capstone` (`pip install capstone`):

- `pe.py`: the PE reader (sections, imports, exports, relocations, resources)
- `eftool.py check`: checks the game files' SHA-1s
- `eftool.py funcs`: finds every function and writes `decomp/functions.txt` (address, size,
  game or crt, name). It follows calls and jumps from the entry point, the exports, the ILT and
  the relocated pointers (jump tables, byte index tables, callbacks), stops at the 16-byte
  alignment filler, and splits off the C run-time (from 0x0041e9c0).
- `eftool.py list [ADDR|NAME ...]`: a listing with imports, strings and known names; with no
  argument, all of it into `build/endorf95.lst`
- `eftool.py xref ADDR`: who calls or points at an address (through the ILT too)
- `eftool.py res`: dumps the menus, dialogs and strings into `build/res` (not committed)
- `eftool.py strings`
- `symbols.py scan`: writes `decomp/symbols.txt` from the `/* 0x00401234 */` comments in
  `src/game`; `eftool.py` shows these names
- `symbols.py rename`: replaces `sub_XXXXXX` / `g_XXXXXX` placeholders with the names in
  `symbols.txt`
- `symbols.py protos`: writes `src/game/prototypes.h`; functions not decompiled yet are declared
  without prototypes
- `symbols.py missing`: the game functions not in C yet

Set `ENDORFUN_DIR` to the game's folder, or put the files (or links to them) in `gamefiles/`.

Layout of the C
---------------
`src/game/`: one file per object file of the original (the objects are told apart by the runs
of `0xCC` padding the incremental linker leaves between them), in address order:

| Address | File | Functions | What |
|---|---|---|---|
| 0x004026c0 | polygon.c | 9 | polygon fill, textures (Cinematronics) |
| 0x00403450 | palutil.c | 3 | palette checks |
| 0x00403560 | dib.c | 18 | Microsoft's DIB.C sample |
| 0x00404b90 | board.c | 74 | the 3D board and the cube |
| 0x00407ff0 | view3d.c | 4 | camera and projection |
| 0x004087c0 | math3d.c | 24 | matrices and vectors |
| 0x00408f90 | textsize.c | 1 | text extent |
| 0x00409020 | matrix.c | 2 | transform and product |
| 0x00409290 | ilbm.c | 16 | IFF picture loader |
| 0x0040a2b0 | wm_runtime.c | 90 | WindowsMAKER run-time: owner-draw buttons, scrolled windows, dialogs as child windows and toolbars, control fonts and brushes, help, modeless dialogs; the `BLD_` wrappers |
| 0x0040e300 | strings.c | 1 | string resources |
| 0x0040e370 | sound.c | 17 | music loops, effects, CD |
| 0x0040ef40 | files.c | 55 | level sets, options, saves, scores, messages |
| 0x00411c60 | ui.c | 77 | WindowsMAKER windows and dialogs, status board, menu commands, keyboard map |
| 0x00418300 | game.c | 110 | the rules, levels, timing, high scores |
| 0x0041b850 | memory.c | 3 | allocator (Cinematronics) |
| 0x0041b910 | gdrv.c | 22 | 8-bit bitmaps, palette (Cinematronics) |
| 0x0041c270 | stubs.c | 20 | the level editor's empty hooks |
| 0x0041c400 | window.c | 20 | painting, keys, mouse |
| 0x0041cfd0 | main.c | 24 | WinMain, the main window, the menu commands |
| 0x0041e9c0 | | 435 | Microsoft C run-time: not converted |

Each function and global has its address in a comment. Structures have their fields' offsets.
Globals of files not yet decompiled are `g_XXXXXX`, functions `sub_XXXXXX`, until they are named.

Initialised data tables of the original (in `.data`, 0x00434000 on) are not written out in the
C: the repository holds nothing taken from the game. They are marked `EXE_DATA(address)`, and
the port fills them from the player's EXE at start-up.

Conventions
-----------
- Keep the original's logic, order of operations and bugs (`BUG:` comments).
- `__cdecl` everywhere; floats as in the original (x87, so results can differ in the last bit
  on SSE).
- Win32 calls by their Windows names: `src/sys/win32.h` maps them to the port.
