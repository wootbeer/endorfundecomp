Matching decomp
===============

The optional last step: C that the original compiler turns into the same bytes as
`ENDORF95.EXE`. The port does not need it. It proves the decomp is exact.

**Status: tooling only. No function has been compiled with the original compiler yet, so no
function is claimed to match.**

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
`$MSVC_DIR/BIN/CL.EXE` exists. Install Wine (`wine` on the PATH) and capstone
(`pip install capstone`).

What is known
-------------
- Functions are `__cdecl`, frame pointer omitted, optimised for speed (`/O2`-like: `/Ox` with
  `/Oy`), register variables everywhere, x87 floats; a few functions keep an `ebp` frame and
  `rep movs`/`stos` from inline `memcpy`/`memset`/`strcpy`/`strlen` (`/Oi`).
- Functions are aligned to 16 bytes with `lea`/`mov` filler, as `cl` 9 does with `/O2`.
- The game state (0x79b bytes, ints at offsets of 2 mod 4) shows that structures were packed
  to 1 byte, by `/Zp1` or a `#pragma pack`; the C packs the file records and the game state.
- The flags still have to be found: start with `cl /c /O2 /Gz-`, then `/Ox /Oy /Ob1 /G4`,
  `/G5`, and compare.

Matching functions
------------------
`decomp/tools/match.py FILE.c FUNCTION [FLAGS]` compiles one C file with the real compiler under
Wine (into `build/match/`), finds the function in the object file and compares its bytes with
the original's, ignoring the relocated fields (call targets, addresses of data). It prints
`MATCH` or the first differences side by side. It needs `MSVC_DIR`; without it, it says so and
stops.

`decomp/match/` is for the C converted for the matching build (the port's C uses `win32.h` and
fixed-size types; for the original these are the SDK's `windows.h` and `int`).
