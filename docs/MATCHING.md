Matching decomp
===============

The optional last step: C that the original compiler turns into the same bytes as
`ENDORF95.EXE`. The port does not need it. It proves the decomp is exact.

**Status: the flags are found: `cl /c /O2`. 393 of the 580 functions compared match byte for
byte, as verified by `decomp/tools/match.py` and listed in
[decomp/match/STATUS.md](../decomp/match/STATUS.md) (written by the tool; only what it lists is
claimed).**

The compiler
------------
`ENDORF95.EXE` was linked by Microsoft's linker 2.50, which came with **Visual C++ 2.0 / 2.2**
(32-bit `cl` 9.00 / 9.10). Its C run-time is the static single-threaded `LIBC.LIB` of that
version (memmove, malloc, free, rand, _ftol, the acos and the file functions from 0x0041e9c0
on). The linking was incremental (`/INCREMENTAL`): every call goes through a `jmp` thunk at
0x00401000-0x00401b59, and every object file is padded with `0xCC` (the run of `CC`s between
two functions is where one object file ends).

We can't ship the compiler: you need your own Visual C++ 2.x. Only `BIN` (`CL.EXE`, `C1.DLL`,
`C1XX.DLL`, `C2.DLL`, `LINK.EXE`, `MSPDB*.DLL`) and `INCLUDE` / `LIB` are needed. It runs under
**Wine** on Linux (and natively on Windows).

Setting up
----------
Copy the CD's `MSVC20` (or `MSVC`) folder somewhere and set `MSVC_DIR` to it, so that
`$MSVC_DIR/BIN/CL.EXE` (or `$MSVC_DIR/MSVC20/BIN/CL.EXE`) exists. Keep it outside the
repository (it must never be committed). Install Wine (`wine` on the PATH, 32-bit support
included) and capstone (`pip install capstone`, for the side-by-side listings).

Wine 9.0 (Ubuntu 24.04's) aborts at start with `free(): invalid pointer` when `TMPDIR` is
set; `match.py` runs `cl` with a small environment (PATH, HOME, WINEPREFIX, INCLUDE, LIB),
so this does not matter there. `cl` 9.00 runs headless under Wine; no display is needed.

What is known
-------------
- Functions are `__cdecl`, frame pointer omitted, optimised for speed (`/O2`-like: `/Ox` with
  `/Oy`), register variables everywhere, x87 floats; a few functions keep an `ebp` frame and
  `rep movs`/`stos` from inline `memcpy`/`memset`/`strcpy`/`strlen` (`/Oi`).
- Functions are aligned to 16 bytes with `lea`/`mov` filler, as `cl` 9 does with `/O2`.
- The game state (0x79b bytes, ints at offsets of 2 mod 4) shows that structures were packed
  to 1 byte, by `/Zp1` or a `#pragma pack`; the C packs the file records and the game state.
- **The flags: `cl /c /O2`** (CL 9.00 of Visual C++ 2.0). Found by compiling every file of
  `src/game` with each candidate and counting the functions that match (game.c, board.c,
  dib.c, polygon.c, sound.c, math3d.c, wm_runtime.c; 223 functions match with `/O2`):

  | Flags | Functions matching |
  |---|---|
  | `/O2` (also `/O2 /G3`, `/O2 /G4`, `/O2 /Gs`, `/O2 /Ob1`) | 223 |
  | `/Ox` | 222 |
  | `/O2 /Oi-` | 216 |
  | `/O2 /G5` | 166 |
  | `/O1` | 106 |

  and on game.c, dib.c, polygon.c and sound.c (150 functions):

  | Flags | Functions matching |
  |---|---|
  | `/O2` (also `/O2 /Op`, `/O2 /Zp1`) | 92 |
  | `/Oxs` | 68 |
  | `/Og` | 62 |
  | `/Od`, `/Ot`, `/Os` | 0 |

  `/G5` (Pentium scheduling) is clearly not it; `/O2` and `/Ox` differ in one function, where
  `/O2` matches. The functions that differ with `/O2` differ in the C: the order of operands
  of `+`, which variable lands in which register, a loop written another way. That is work on
  the C, function by function.
- The game C is compiled as is, against the compiler's own SDK: `decomp/match/include/win32.h`
  takes the place of the port's `src/sys/win32.h` (it includes `windows.h`, `mmsystem.h`,
  `commdlg.h` and `shellapi.h`, and gives the fixed-size types). Window and dialog procedures
  must be `CALLBACK` (they are `__stdcall`, `ret 10h`).
- The EXE calls winmm through its import table (`call [__imp_...]`), as a later SDK's
  `WINMMAPI` (`dllimport`) declares it; Visual C++ 2.0's `mmsystem.h` declares the functions
  `APIENTRY` alone, which calls a `jmp` stub. The shim includes `mmsystem.h` with `APIENTRY`
  made `dllimport` (8 more functions match). comdlg32 is called through `jmp` stubs in the EXE,
  so `commdlg.h` stays as it is.
- Some differences have not moved with any C tried or any flag added to `/O2`: in `CopyDib`
  the EXE adds `[esi+14h]` before `[esi]` whatever the order of the three terms written, and
  in `sound_set_mode` it compares `cmp [mem], esi` (`39`) where CL 9.00 writes `cmp esi, [mem]`
  (`3B`). They may come from a different build of the compiler (Visual C++ 2.1 or 2.2, CL 9.10)
  rather than from the C.

Matching functions
------------------
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/match.py src/game/game.c game_cube_pos
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/match.py src/game/game.c --all
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/match.py --status

`match.py` compiles a C file with the real compiler under Wine (into `build/match/`, with
`/O2` unless other flags are given), finds each function in the object file and compares it
with the original at its address from `decomp/symbols.txt`:
- every byte outside the relocated fields must be the same (the filler `cl` puts after a
  function is not compared);
- every relocated field must point at the same thing: a global or function from
  `symbols.txt` plus the same offset (a call may go through the incremental linker's `jmp`
  thunk), or the same import (checked by name in the EXE's import table). Fields whose target
  the tool cannot know (static data, string literals, the C library) are counted and shown.

With a function name it prints `MATCH` or both listings side by side, differing lines marked
`*`. `--all` prints a line per function of the file. `--status` does every file in `src/game`
and writes `decomp/match/STATUS.md`, the list of verified matches; run it after changing the
C (it takes a minute or two). Only functions in that list are claimed to match.
