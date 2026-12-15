Matching decomp
===============

The optional last step: C that the original compiler turns into the same bytes as
`ENDORF95.EXE`. The port does not need it. It proves the decomp is exact.

**Status: the flags are found: `cl /c /Ox`. 453 of the 590 functions compared match byte for
byte, as verified by `decomp/tools/match.py` and listed in
[decomp/match/STATUS.md](../decomp/match/STATUS.md) (written by the tool; only what it lists is
claimed).**

The compiler
------------
`ENDORF95.EXE` was linked by Microsoft's linker 2.50, which came with **Visual C++ 2.0**
(32-bit `cl` 9.00; Visual C++ 2.2's `LINK.EXE` is 2.55, so not 2.2's; see "Visual C++ 2.2"
below for its compiler). Its C run-time is the static single-threaded `LIBC.LIB` of that
version (memmove, malloc, free, rand, _ftol, the acos and the file functions from 0x0041e9c0
on). The linking was incremental (`/INCREMENTAL`): every call goes through a `jmp` thunk at
0x00401000-0x00401b59, and every object file is padded with `0xCC` (the run of `CC`s between
two functions is where one object file ends).

We can't ship the compiler: you need your own Visual C++ 2.x. Only `BIN` (`CL.EXE`, `C1.DLL`,
`C1XX.DLL`, `C2.DLL`, `LINK.EXE`, `MSPDB*.DLL`) and `INCLUDE` / `LIB` are needed. It runs under
**Wine** on Linux (and natively on Windows).

Visual C++ 2.2
--------------
Visual C++ 2.2's `CL.EXE`, `C1`, `C2` and `LINK.EXE` all differ from 2.0's (its `C2` still
says 9.00; its linker is 2.55.4340 where 2.0's is 2.50.4018 and the EXE's header says 2.50), and
its `INCLUDE` has a newer Win32 SDK (`windows.h` and the rest; the C run-time headers are the
same). Every file of `src/game` was compiled with `/Ox` four ways, each compiler with each
`INCLUDE` (`MSVC_DIR` points at a folder whose `BIN` is one version's and `INCLUDE`/`LIB` the
other's), on the C as of this writing (580 functions compared then):

| Compiler | Headers | Functions matching |
|---|---|---|
| 2.0 | 2.0 | **416** |
| 2.0 | 2.2 | 411 |
| 2.2 | 2.0 | 399 |
| 2.2 | 2.2 | 394 |

- **The compiler is 2.0's.** 17 functions match with 2.0's compiler whichever headers are used
  and with 2.2's with neither (`bld_command`, `bld_default_proc`, `bld_register_main_class`,
  `bld_set_control_font`, `cd_play_from`, `ilbm_get_long`, `ilbm_get_word`, `key_name`,
  `load_string`, `overcoat_register_class`, `score_bld_proc`, `score_register_class`,
  `v3_normalise`, `v3_project`, `v3_to_spherical`, `view_project`, `view_project_f`), most by
  many bytes (2.2 schedules differently); no function matches with 2.2's compiler alone.
- **The headers change register choices, not code.** Four functions match only with 2.2's
  headers, with either compiler (`pal_is_16_colours`, `status_create`, `v3_length`,
  `wm_modeless_message`); nine only with 2.0's (`cd_seconds_left`, `clear_around`,
  `overcoat_create`, `pal_is_palette_device`, `score_create`, `wm_clear_scroll`,
  `wm_draw_icon_button`, `wm_get_scroll`, `wm_set_scroll`). Their differences are of the
  "same instructions" kind: registers and operand order.
- That is because `cl` 9.00's register allocator depends on **how many symbols were declared
  before the function**: an `extern int` (or `typedef`, or an enumerator; any name, any type)
  added before a function changes the registers of that function and the following ones, and of
  no earlier one; a macro, or an unused local, changes nothing. With 2.0, one more declaration
  at the top of math3d.c makes `v3_add` and `v3_length` match; seven before `v3_dot` (or 15, 25
  or 32; not 1-6) make it match. The effect is not periodic, as if the allocator broke ties by
  the symbols' addresses in the compiler's memory. `#define STRICT` (more types) gives 414:
  9 more functions match and 11 fewer.

So a mix of compilers is not plausible: the EXE was compiled by 2.0's compiler (and linked by
2.0's linker). The "unmovable differences" below are not another compiler build: the original
had other declarations before those functions (its own headers, WindowsMAKER's, a different
SDK), which can't be recovered name for name, but whose number can be matched. `match.py` keeps
2.0 as the reference; to run it with another one, set `MSVC_DIR` for that run.

Padding
-------
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/pad.py FILE.c [--max N] [--dry-run]

Since only the number of symbols declared before a function matters, the matching build can
stand in for the original's unknown declarations: `MATCH_PAD(function, n)` on the line before a
function (and its comment) declares `n` dummy `extern int`s (`decomp/match/include/win32.h`); in
the port it is empty (`endorfun.h`). `pad.py` goes through a file's functions in address order
and, for each that differs, tries `n` = 1 to 48 (`--max`) and keeps the smallest that makes the
function match; padding changes the functions after it too, so those are checked again as it
goes on. It keeps nothing that does not match. A pad is never needed after the C is right in
every other way: it only moves registers (the "same instructions" differences), so try it last.

Some functions match with no `n`: the pattern repeats every 32 declarations (`sound_set_mode`
differs by 1 byte for `n` = 1-5 mod 32 and 6 bytes otherwise), so what they need is a different
order of earlier declarations, not a different number (the order of the `extern`s in
`prototypes.h` moves `ilbm.c`'s registers too).

The order of a file's declarations in `prototypes.h` can be set from the C file, by comments
that `symbols.py protos` reads (the port is unaffected: only the order of declarations moves):

    /* protos-first: NAME NAME ... */   these first in the file's block, in this order
    /* protos-skip: NAME NAME ... */    these left out (globals only that file uses: declared by
                                        their definitions alone, as the original's C files did)

What matters is a symbol's position, not its neighbours (in `ilbm.c`, `ilbm_pos` after
`ilbm_fill`, or `ilbm_height` after `ilbm_pos`, both take `ilbm_skip_chunk` from 37 differing
bytes to 4), and one order can't suit every function: no order of `ilbm.c`'s globals, in
`prototypes.h` or in `ilbm.c`, matched more of its functions than the order then used (that
was before `ilbm.c` called `memcmp` as a function, below: since then `ilbm_height` declared
after `ilbm_bits` matches `ilbm_load` and `ilbm_load_body`, and loses nothing). Any line
added to or removed from `prototypes.h` shifts every file: one more declaration there loses
5 matches and gains 3. So rerun `pad.py` on a file when its matches change after an unrelated
change to `prototypes.h`.

No real header or declaration order has been found yet that accounts for any of the pads, so
all 21 stay. Taking each out on its own shows the 26 matches that rely on them (a pad also
holds up the functions after it):

| Pad | Matches that depend on it |
|---|---|
| board.c `board_free` 16, `board_select_view` 11 | `board_free`, `board_select_view` |
| dib.c `StretchDibBlt` 8 | `StretchDibBlt`, `CopyDib` |
| files.c `files_load_window_rect` 17 | `files_load_window_rect`, `files_save_window_rect` |
| game.c `clear_around` 1, `life_force_choose_next` 3, `scale_time` 1 | `clear_around`, `life_force_place`, `life_force_choose_next`, `scale_time` |
| gdrv.c `gdrv_blit_sequence` 1, `gdrv_blit_dc` 2 | `gdrv_blit_sequence`, `gdrv_blit_dc` |
| ilbm.c `ilbm_read_crng` 1 | `ilbm_read_crng` |
| main.c `bld_dialog_user_proc` 7, `bld_load_menu` 12 | `bld_dialog_user_proc`, `bld_load_menu` |
| math3d.c top of file 1, `v3_dot` 6, `v3_set_length` 6, `v3_normalise` 1 | `v3_add`, `v3_dot`, `v3_set_length`, `v3_normalise` |
| palutil.c `pal_is_16_colours` 17 | `pal_is_16_colours` |
| sound.c `sound_play_loop` 3 | `sound_play_loop` |
| ui.c `overcoat_bld_proc` 8 | `overcoat_bld_proc` |
| wm_runtime.c `wm_scroll_range` 11, `wm_toolbar_margins` 7 | `wm_scroll_range`, `wm_help_filter`, `wm_toolbar_margins`, `wm_def_proc` |

So 427 of the 453 matches need no padding.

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
- **The flags: `cl /c /Ox`** (CL 9.00 of Visual C++ 2.0). In CL 9.00 `/O2` is `/Ox` with
  `/Gf` (string pooling) and `/Gy` (each function in its own COMDAT section). The EXE has
  neither:
  - without `/Gf` the compiler copies short string literals itself (`mov ax, word ptr
    [literal]` for `"\\"`), as the EXE does in `files_ini_path`, `scores_path` and others: on
    every file, `/Ox` matches 408 functions where `/O2` and `/Ox /Gf` match 401 (`/Ox /Gy`
    408 too; `level_set_wall` and `status_create` match only with `/Gf` so far, their C was
    fitted to `/O2`);
  - with `/Gy` the incremental linker pads every function with `0xCC`; the EXE pads every
    object file (20 runs of `CC`, one after each file), as a whole-EXE link of `/Ox` objects
    does (`decomp/tools/link_exe.py`).

  The first sweep, with `/O2` thought to be the answer, found it by compiling every file of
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

  `/G5` (Pentium scheduling) is clearly not it; `/O2` and `/Ox` differed in one function
  then (before the files with string literals were compared). The functions that differ with `/O2` differ in the C: the order of operands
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
- Inline assembly: `poly_fill`, `poly_copy` and `poly_texture` (polygon.c) have a frame
  pointer and `rep stosb`/`rep movsb` loops in the EXE, the code of `__asm` blocks. The C has
  those blocks under `#ifdef MATCHING` (defined only by the shim) and C for the port.
  `poly_fill` is down to the unmovable bytes below; `poly_copy` differs where CL 9.00 loads
  `x0` once for both branches (the EXE loads it in each), and `poly_texture`'s locals land in
  other frame slots (CL orders the slots by how the locals are used, not declared).
- Some differences have not moved with any C tried or any flag: see "Unmovable differences"
  below.

Code shape
----------
What made functions match, and what did not move (game.c, board.c, ui.c, files.c, gdrv.c,
main.c, wm_runtime.c):
- **The order of declarations decides ties.** Where two operands or two registers are equally
  good, CL 9.00 picks by the symbols' positions in its symbol table, not by the order written:
  `a + b` and `b + a`, `x == y` and `y == x` give the same code. Which way it goes changes
  with the number of symbols declared before, without any pattern a C change can follow: one
  unused `extern` before `high_scores_dialog` makes it match, and the `cmp [mem], reg` (`39`)
  in `bld_load_menu`, `wm_def_proc` and `sound_set_mode` comes and goes with the number of
  declarations before `main_hwnd` (in a test file, 12 to 15 and 29 to 32 declarations before
  it give `39`, the others `3B`). Adding declarations at the top of `prototypes.h` moves about
  15 functions of these files one way or the other, matching ones included, so a match that
  rests on a tie can be lost when `prototypes.h` changes. Moving a global's definition is a
  real C change that does this: `level_set_relative_path` matches with `home_dir` declared
  right after `level_set_path`. Dummy declarations to steer ties are not used.
- Loops that walk an array: the EXE often keeps both an index and a pointer
  (`timed_remove`: `for (i = 0, p = game.timed; p < game.timed + 120; p++, i++)`), and the
  order of the increments is the order of the `inc`/`add`.
- An index kept across calls is a variable in the C: `life_force_place` keeps the Life Force's
  number, not a pointer to it (`game.life_forces[stage].pos`).
- `return x < 0 ? 0 : 1` and `if (x < 0) return 0; return 1;` differ: the first is a branch to
  two returns, the second `mov eax, 0` / `jl` / `mov eax, 1` (`wm_help_key`).
- `x = f(); x = x ? x : NULL;` through a variable of another type
  (`HGDIOBJ obj = GetStockObject(...); brush = obj ? (HBRUSH)obj : NULL;`) gives the `cmp eax, 1`
  / `adc` / `and` the EXE has (`wm_class_brush`).
- A function that falls through to a shared `return` (`if (...) {...} else strcpy(...);
  return name;`) and one with two `return`s differ in whether the returned constant is
  reloaded (`files_random_win_picture`).
- `ATOM` returned as `BOOL`: the class registrations return `BOOL` (`and eax, 0xffff`).
- Types the code shows: `GameEntry` is packed (0xd6 bytes are allocated); the `.ELV` header's
  version is a signed `short` (`jl`/`jge` against 5).
- WindowsMAKER's `*_bld_proc` functions are generated code with no tables: each control is
  its own call, and `WM_CTLCOLOR*` is a `switch` on the control's id with a `case` per control,
  each with its own `SetBkMode` and `return bld_control_brush` (`about_bld_proc`,
  `status_bld_proc`, `keymap_bld_proc`). In `select_game_bld_proc` the frame 0x7d has its own
  jump-table entry that goes to the common exit: `case 0x7d: break;` gives one entry fewer
  (CL merges it with the default), and the table's entries after it differ.
- Static helpers the original doesn't have are written out at each call site
  (`project_quad` / `draw_square_kind` in `board_draw`, `keymap_add` / `keymap_show` in
  `keymap_proc`): the code at each place is the same as the helper's, but the registers and the
  frame are the caller's. `keymap_proc` is `switch (msg)`, and its `WM_COMMAND` cases `break` to
  one `return 1`; with a `return 1` in each case CL writes the epilogue out each time.
- `game.squares[pos].kind` written out each time, not through a `Square *sq` taken first: the
  EXE keeps `pos * 10` in a register and adds the array's address to each access
  (`square_accepts`, `square_land`).
- A `char` field compared with `movsx` + `cmp eax, n` is a `switch`; an `if` gives
  `cmp byte ptr [...], n` (`gdrv_bitmap_palette_changed`, `gdrv_destroy_bitmap`). Short
  `if (x == 0) return a; if (x == 1) return b; ...` chains whose returns come after the tests
  are a `switch` too (`keymap_get`). A value computed into a variable and returned once is
  duplicated at each return (`game_square_frame`: `n = count - 2` then `return n * 2 + base`).
- Each `switch` adds symbols of its own, so it moves the register ties of the functions after
  it like a declaration does: writing `gdrv_destroy_bitmap` as a `switch` loses
  `gdrv_blit_sequence` and `gdrv_blit`, and `square_land`'s locals decide whether
  `level_set_wall` matches.
- Element types show in the loads: `square_colours` is read as dwords (`[eax*4 + ...]`), so it
  is `int[6]`, not `BYTE[24]`; `key_name`'s callers push the key without `and 0xffff`, so it
  takes a `WORD`.
- In `board_draw` and `board_fit`, the cube's three point arrays (0x00434078) are walked with
  one pointer and offsets 0x60 and 0xc0 from it (`lea edi, [esi+0x60]`). CL can do that only for
  one symbol, so they are one struct, `CubePoints cube` (`points`, `view`, `screen`). `board_fit`
  walks it with a `Vec3 *p` alone and finds the view and screen points at `p + 8` and
  `p + 16`, and its "first point" test is `p == cube.points`.
- Locals share stack slots, and the frame's size shows it. Locals of different blocks share
  (`select_game_proc`: `colours[3]` for `WM_DRAWITEM` and `height` for `WM_MEASUREITEM`, each in
  its case's block, give the EXE's 0x8c frame; as function locals the frame is 4 bytes bigger),
  and scalars whose lifetimes do not cross share too (`quick_buttons_show`: CL puts `gap` with
  `w_new` and `dc` with `stacked`; the EXE has `gap` with `dc` and one slot more, not found).
  A frame 4 or 8 bytes off from the EXE's is the first thing to fix: every `[esp + n]` after
  it differs. Buffers have the EXE's size (`quick_buttons_show`'s text is 120 bytes).
- CL merges the tails of an `if`/`else` that call the same function with different constants
  (`push 0x46` / `jmp` / `push 0x40` / one `call`); a `?:` in the argument gives `cmp` / `sbb`
  / `and` / `add` instead (`quick_buttons_show`'s Play/Replay label, `scores_proc`'s Clear
  label). Where the EXE has a lone `mov ecx, 0` before a compare, the C is a `?:` whose result
  is a register (`next_level`: `n = bl < bonus_level_count ? bl : 0`).
- A call nested in another call's arguments is evaluated after the other, simpler arguments;
  where the EXE calls it first, its result went through a variable (`next_level`:
  `n = rand_range(...); game.new_square_timer = scale_time(n, ...)`).
- Dialog procs in WindowsMAKER's shape: `switch (msg)` with `default: return <x>_bld_proc(...)`
  as the first label, each case `break`ing to one `return 1`, and the same for the
  `switch (LOWORD(wparam))` in `WM_COMMAND`; `HIWORD(wparam)` is taken into a `WORD` before that
  switch (`shr ecx, 0x10` before the jump table, then `cmp cx, n`). `scores_proc` and
  `select_game_proc` match this way. `main_wnd_proc` has its default code after the first leaf
  of the compare tree, which neither order of the labels gives.
- Float constants: `x += 1.0` (a double) gives `fld1` / `fadd dword ptr [x]`; `1.0f` or `1` gives
  `fld [x]` / `fadd` of a constant. `-= 10.0` is `fsub qword ptr` (`board_fit`).
- A RECT whose fields are kept in registers still has its slots in the frame, loaded before the
  loop (`board_fit`'s extent, of which only `left` is set first: four separate ints give a
  smaller frame).
- `WinMain` passes `&show, cmdline` to `bld_init_app` (`lea ecx, [esp+0x74]`), so its parameters
  are `(hinst, prev, int *show, LPSTR cmdline)`; and an accelerator `continue`s the message loop
  (the cursor check and `game_tick` are skipped for that message).
- The menu toggles (`ui_toggle_option`, `ui_toggle_textured_cube`,
  `ui_toggle_colour_animation`) are an `if`/`else` that sets `check` and `on` in both arms,
  with `int on; UINT check; UINT id = LOWORD(wparam);` declared in that order; starting from
  `check = MF_UNCHECKED, on = 0` and an `if` gives a `mov reg, 0` in the wrong place.
- Arguments the callee never reads are still pushed: `select_fill` passes `select_unused` to
  `games_fill_listbox` (a fourth parameter, unused), and `scores_save` / `scores_load` push
  nothing for `scores_buffer` (no parameter). A parameter's name in `prototypes.h` is a
  symbol, so adding or removing a named parameter moves ties in every file after it; an
  unnamed one or `...` does not. Here one is added and one removed, so the count is the same.
- `strcpy(text, "")` is inlined as a one-byte copy of the literal (`mov al, [lit]` /
  `mov [text], al`); `text[0] = 0` is `mov byte ptr [text], 0` (`scores_fill`).
- A loop's condition is tested in the order written after the first pass: `i < 6 && ok` tests
  `ok` at the top and the count at the bottom; `ok && i < 6` does the reverse
  (`board_make_textures`). Where a texture's x is `i * 0x40` the C has no separate `x`; the
  loops with a row break have one, and the order of `x += 0x40, i++` is the order of the adds.
- `if ((err = f()) == 0 && (err = g()) == 0)` and the same as two statements give the same
  code but different registers for the parameters (`board_init`); the error messages there
  are chosen by `if`/`else` into a local before `MessageBox` (the `load_string` call comes
  before `MessageBox`'s other arguments are pushed).
- A byte loop `*p++ = colour` is compiled as `rep stosd` / `rep stosb`, with `p` moved past
  the row afterwards; `gdrv_fill_bitmap` is such a loop followed by `p += stride - width`
  (`add esi, edx` / `sub esi, edx`), not `memset` and `p += stride`.
- A walk down a list that frees as it goes reads the global head each time (`games_free`:
  `while (games) { next = games->next; mem_free(games); games = next; }`), and a backward scan
  with the work inside the loop is `while (p > start) { if (...) { ...; break; } p--; }`
  (`files_init`).
- The flags of `board_load_level_art` are `strcmp`'s results themselves (`bg_changed =
  strcmp(...)`), not `strcmp(...) != 0`. `board_cycle_colours`' cycle rate and accumulator are
  `WORD`s (the compare is `jb`), `c->acc = c->rate + c->acc` loads the rate first, and `lo` /
  `hi` are not set before the first range that moves (the port sets them under
  `#ifndef MATCHING`).
- Where the EXE adds two globals in the opposite order to the C, their declarations are in the
  other order: CL loads the operands of `+` in the order of their symbols, whatever the order
  written (`messages_load`: `win_message_count` is declared before `lose_message_count`).
  The test of a file handle is `if ((f = _lopen(...)) < 0)` where the EXE has `cmp eax, reg`
  before the `mov` (`messages_load`, `files_load_level_set`); `f = ...; if (f < 0)` gives
  `test`.
- A load that succeeds or fails as a whole is one `if` whose `else` sets `err = 1` and reports
  (`mov edi, 0` before the last `cmp`, then the `else`): `files_load_game`, `scores_load`.
  `files_load_level_set` ends its level checks with `goto bad` / `bad: err = 1;` and reads the
  bonus levels under `if (!err && ...)` after the label.
- After `zero_memory` the EXE sets every field of the `OPENFILENAME` again, the zeros too
  (`files_choose_level_set`). `path_join`'s length is a `short` (`movsx` where it is used).
- Frame sizes give the buffers away: `files_load_options` reads the INI path into 256 bytes
  and the FLGS chunk into a 20-byte buffer of its own just below it (a longer chunk runs over
  into the path; the port skips it under `#ifndef MATCHING`), and the ECFG header is a chunk
  of its own. `games_init` picks the first Quickening level set with
  `if (best == NULL) best = ...; else if (strcmp(...) < 0) best = ...;` (`current_game` is
  read again in each arm).
- `gdrv_create_bitmap_dib` stores `CreateDib`'s result in `bmp->dib` and reads it back from
  there (no local). `level_wall` reads the wall byte as a `char` and shifts and masks it by
  hand (`sar`, `and 0xf`); a 4-bit field gives `and 0xff` on the even half.
- A loop whose first condition the EXE tests once, before the loop, is
  `n = 0; if (cond) while (n < 10) { ... }` (`cube_measure_speed`), and its count is
  incremented after the call in the body, not before: CL schedules the `inc` before the
  call's `push`es either way, but with `n++` first it comes before the `mov eax, 1` of the
  two flag stores, and with `n++` after the stores it becomes `add ebx, eax`.
- Where the EXE's success path is the fall-through and the failure `return 0` comes last, the
  C is `if (font) { ...; return 1; } return 0;` (`wm_set_control_font`,
  `wm_free_control_font`, and `wm_mdi_command`'s whole body under `if (mdi_client)`). `wm_add_modeless` moves the locked pointer to the new entry
  (`list += modeless_count`) and stores through it. `add_new_square` keeps
  `rand_range`'s result in `pos` before `scale_time` (the call comes before the
  `ramp_fastest` push). `board_setup_view` writes `(fov * 3.14159265359) * (1.0 / 180.0)`:
  without the parentheses CL folds the two constants into one `fmul`. `wm_ctl_colour`'s
  class buffer is 24 bytes (the frame is `0x18`) though it asks `GetClassName` for 20.
- `wm_message_box`'s text buffer is 204 bytes (frame `0xcc`) though `LoadString` is given
  200, and the length test keeps the first `lstrlen` in a local:
  `(len = lstrlen(text)) + lstrlen(extra) + 1 <= 200` (without it CL calls `lstrlen(extra)`
  first). It needs 5 pads; `pad.py` then gives `wm_draw_bitmap_button` 6, `wm_clear_scroll`
  20 and `wm_def_proc` 3.
- `BitmapFromDib` passes its third `CreateDIBitmap` argument in a variable: `CBM_INIT`, or 6
  for an uncompressed or bit-field DIB when `usage` is -1, and it sets the stretch mode to
  `HALFTONE`; the old palette is not set to `NULL` first. `CreateDib` writes the 16 VGA
  colours out one by one in its loop (no table), with `rgb` declared last.
- `m3_multiply` copies `b`'s twelve values into locals, declared in the order the EXE loads
  them (`b00, b20, b01, b21, b02, b22, ...`), and writes the three rows out with no loop. That
  gets it to 80 bytes: the operands of each sum still come in another order.
  `DibMapRle8` tests the run count's byte with the run case in the `else` (79 bytes: the EXE
  loads both bytes into registers first).
- `m3_transform_h` compares `w` with 0 as a double (a qword compare), so `w` is copied into
  the double `k` before the test; `k` is declared with the floats at the top, since a new
  local declared later shifts the other `math3d.c` functions' code. 4 bytes stay off: the
  operand order of `out->y`'s sum. `ReadDibBitmapInfo` declares the `BITMAPCOREHEADER` inside
  the `if` block, so it shares a stack slot and the frame matches; only the `GlobalAlloc`
  size (`lea ecx,[eax+ebp*4]`) differed until `OpenDIB` matched: with no change of its own
  it now matches too, like the other operand orders below that move with the file.
- Five more `dib.c` functions came from code shape. `OpenDIB` keeps the image size in one
  local and the new block's size in another (`total`, worked out before the unlock), and sets
  `bi = NULL` when the resize fails. `CreateDibPalette` has a single `return hpal` (the
  halftone palette in an `else`), walks `rgb++` in its loop, and declares `rgb` last.
  `DibSetUsage` is a `switch` (`DIB_PAL_COLORS` and `DIB_PAL_INDICES` both write indices,
  `default` the colours), `*idx++ = i`, `n >= 256`, and `int i, n`; with `int n, i` the loop
  compare turned round once `OpenDIB` changed. `DibToDib`'s `bits` is a `UINT` and `p` is set
  in an `else`. `DibFromBitmap` also takes `UINT bits`, uses `HALFTONE`, keeps `ncol = 0`,
  switches on `bits`, saves the old palette in `hpal`, and sets `p = NULL` in the `else`, so
  both failure paths share their tail. Only one jump is left (244 bytes, all a 1-byte shift):
  the EXE tests `biSizeImage` the second time with `mov eax; test eax,eax`, so the first
  test's `jne` lands on it; CL turns every form tried into `cmp [mem],0` and jumps past.
- The EXE's `ilbm.c` calls `memcmp` (at 0x0041ee30) where CL 9.00 /Ox expands it inline
  (`repe cmpsb`), as it still does in `files.c` and `game.c`. `#pragma function(memcmp)` at the
  top of `ilbm.c` (under `MATCHING`) makes it a call, which matched `ilbm_load_palette` and took
  `ilbm_load` from 387 differing bytes to 2. `ilbm_load_body` returns a local that is 0 (set to
  0 again in a last `else`), which the EXE also passes as `OF_READ`.
- `sound_effect` indexes `sound_effects[first]` for each field (`[ecx + 0x434ca4]`, no
  pointer), like `poly_edges[y]` in `polygon.c`. `poly_scan` reads each point's `y` into a
  local once (268 bytes to 253); its compares with `poly_ymax`/`poly_ymin` still come the other
  way round, and the EXE's clearing loop compares `y` with `poly_ymax` each time where CL makes
  it a counted loop.
- `DibMapToPalette` (called by nothing) keeps the old pointers after resizing the block: the
  EXE drops `GlobalLock`'s result and writes the new colour table through the `rgb` it took at
  the start; `npal` starts at 0. That leaves registers (`bi` and `rgb` swapped, 526 bytes);
  `MATCH_PAD(DibMapToPalette, 8)` would give 410 with no loss, but it is not kept, as it
  matches nothing.
- `scores_add` tests `holding` with the search first (`if (!holding) {...} else` the swap),
  sets `holding` and `at` before copying the entry into `held`, and sets `i` and `e` in
  statements of their own before `at` and `holding` (in the `for`'s first clause, `e` got
  `ebx` and `value` a register, which made the frame 4 bytes bigger): 259 bytes to 4, the
  compares of `value` with `e->value`, which `MATCH_PAD(scores_add, 3)` turns round.
- A block-scoped `RECT` at the end of `wm_create_dialog` shares its slot with the template
  handle, as in the EXE (frame 0x14); the switch's `default` still comes first in CL's code
  and last in the EXE's, wherever it is written (378 bytes).
- `levels_from_v7` uses a `LifeForce *` beside each inner count, set before the inner `for`
  in the first loop and in its first clause in the second, and the second loop's counters are
  the other way round (`k` outside, `i` inside), declared `int k; int i;` first; with
  `MATCH_PAD(levels_from_v7, 9)` it matches. `levels_from_v5` reads the old 12-byte life
  forces' `points` and `pos` as ints (`(short)*(int *)src`), starts `dst` at the last one
  (`*dst-- = st`), counts `k++` right after `pos` (the loop has no third clause), declares
  `int i, k` before `dst`, and matches with `MATCH_PAD(levels_from_v5, 3)` (the later pads
  stay). `game_new` counts the levels with `levels[i].continued` and an up-counting `i` (CL's
  own down-counter and pointer then match the EXE's) and divides `cd_play`'s result as an
  int: 97 bytes to 12, all the zero kept in `edi` where the EXE keeps it in `esi` (no pad up
  to 48 moves it).
- A local that is not used still moves the code after it: taking `game_new`'s unused `lv`
  out loses `scores_add` and `levels_from_v5` (CL 9.00 counts it with the symbols, though
  `pad.py`'s notes say locals do not count), so it stays.
- `can_move` reads `game.squares[pos]` for each field (no pointer), tests `found` with a
  `break` at the top of a `for (dir = 0; dir < 4; dir++)`, and clears `dy = dx = 0`: it
  matches. `game_move` works out `pos` before the cube's next top and reuses `top` for the
  roll-table index (a new local `pos` beside `next` cost `rand_range` and
  `life_force_choose_next` their match; with `next` gone the count of locals is the same).
- `cube_landed` (161 bytes, a 4-byte shift): the EXE reads `game.cube_set` back from memory
  after storing it, for `cube_rolls[game.cube_set].top`; CL reuses `ax`.
- `wm_select_brush` copies the brush origin's fields to two locals before
  `bld_get_scroll` (`x = org.x; y = org.y;`, then `hs = x - hs; vs = y - vs;`): the EXE
  loads `org` into `ebx` and `ebp` before the call, and with `ebp` taken it calls
  `SetBrushOrgEx` through a register. It matches.
- `board_face_hidden` takes the six corner values as floats in the order `x0, x1, y0, y1,
  z0, z1` (CL keeps the first four on the FPU stack and copies the two `z`s through
  memory), compares a `float` result with `0.0f` (a `double` compares with a qword
  constant) and needs a pad of 3; `board_select_view`'s pad is then 7.
- `cube_compute_steps` (102 bytes): the EXE keeps `ms` in `ecx` and divides by 10 in `esi`
  where CL takes `ebp`, and it keeps the first `roll_steps = frames` that CL drops as dead.
  The loop written as `for`, `while` or with the steps swapped, and the clamp written four
  ways, all give the same code.
- `wm_remove_modeless` (150 bytes): the EXE compares `i < modeless_count` with the global
  second, and copies the list down through one pointer to `list[i - 1]`; a pointer local,
  field-by-field copies and pads up to 16 give no closer code.
- `quick_buttons_show` (147 bytes): the EXE's frame is 4 bytes bigger (0x9c): `dc` and
  `gap` share one slot, and `stacked` and `w_new` have their own; ours shares two pairs.
  The EXE also tests `stacked` twice at the end (`if (!stacked) x += w + gap; if
  (stacked) y += h;`), but that is only right once the frame is.
- `wm_scroll` (777 bytes to 24): the EXE keeps `units` in `ecx`, so every case that sets a
  step also sets `units = 0` again after its `MulDiv` (the flag is set to 0 once after
  `bld_scroll_range`, not at its declaration); the client `RECT` is declared in each page
  case's block, so `negy` shares its slot and the frame is 0x20; `dy` is declared before
  `dx` and `negy` before `negx`; both "nothing to do" tests jump to the one `return 1` at
  the end (a `goto done`); and the scroll bar positions go through `dx` and `dy` before
  `SetScrollPos` (the EXE calls `MulDiv` before it pushes `TRUE`). Left: the first two
  calls' arguments are loaded into `eax` and `ecx` the other way round, which no
  declaration order or pad up to 16 changes. The new locals move `wm_mdi_command`, which
  needs a pad of 12.
- `wm_fit_client` (225 bytes to 6): `int extra, dw, dh;`. Left: CL adds `cr.left` before
  `cr2.right` in `dw` and `dh`, whichever way round the C writes the four terms.
- `wm_draw_3d_frame` writes every corner as its sum (`x + w + 4`, `y + h + 3`) at each call:
  with the sums in locals (`right = x + w + 4`) CL keeps `x + w` in `ebp` and the frame is 4
  bytes smaller, while the EXE adds afresh each time and keeps `h` in `ebp`. It matches. The
  four locals stay declared, unused: taking them out loses `wm_clear_scroll`,
  `wm_scroll_range` and `wm_def_proc` and puts `wm_fit_client` back to 225 bytes.
- Pads past 16 repeat: scanning 17 to 96 dummy externs before `wm_fit_children`,
  `wm_ctl_colour`, `wm_fit_client`, `wm_scroll`, `cube_update_rect`,
  `board_update_window_origin`, `board_draw`, `level_set_wall`, `game_new`, `poly_fill` and
  `poly_copy` gives the counts of 0 to 16 again, about every 17 pads, and nothing new.
- `select_game_bld_proc` (38 bytes): the EXE's jump table has a 12th entry, for control
  0x7d, that points at the same exit as the default; `break`, `goto` to the final
  `return`, an empty statement and `handled = handled` all share the default's entry,
  and `return handled` gives the case its own copy of the epilogue.
- `quick_buttons_show`: with `stacked = 0` before `GetClientRect` and no `else`, the frame
  is the EXE's 0x9c (`stacked` then lives across `dc`), but the EXE stores the 0 in an
  `else`, and with the `else` the early store is dropped as dead.
- `window_mouse_move` (178 bytes): the EXE loads `mouse_dir` in each arm of the
  `ady < adx` test and copies `mouse_pos` one field at a time through `eax`; loading `d`
  in each arm and assigning the fields give the same code as before.
- `cube_update_rect` (24 bytes): the EXE loads `screen_h` once and copies it for the
  second sum; a local copy is propagated back to two loads.
- `files_load_level_set` still matches with `levels_buffer(void)`, but the two parameters
  dropped from `prototypes.h` cost 40 functions over all the files.
- `wm_layout_toolbars` (622 bytes): `child`, `cx` and `cy` are in `edi`, `ebx` and `ebp`
  where the EXE has `ebp`, `edi` and `ebx`; no declaration order or loop form changes it.
- `wm_fit_children` (568 bytes): the EXE compares `right` with `cr.right` (and `bottom` with
  `cr.bottom`) with the local first; CL puts it second, whichever way round the C writes
  the tests. Pads up to 16 do not change it.
- `wm_draw_button` (153 bytes) and `high_scores_bld_proc` (173): registers only (the
  rectangle's corners, and `esi` and `edi` swapped all through the long list of
  `GetDlgItem` calls); no declaration order or pad helps.
- The same holds for a compare of two globals: `board_tick` loads `cube_row` before
  `cube_row_to` and compares `cube_col_to` with `cube_col` in memory, whichever way round
  the C writes them, so `cube_row` and `cube_col` are defined (and so declared in
  `prototypes.h`) in the place of `cube_row_to` and `cube_col_to`, out of address order. No
  other file uses the four, so no other file's code changes.
- `score_on_create` centres the score window over the overcoat from two widths in locals
  (`w = r.right - r.left; ow = oc.right - oc.left;`, then `(ow - w) / 2`), with
  `SWP_NOSIZE | SWP_NOACTIVATE`; written in one expression CL subtracts the four fields in
  another order. The two locals move `scores_fill`'s pad to 3.
- `status_proc` copies `lparam` to a local control handle at the top of the `WM_CTLCOLOR*`
  cases, before the `WM_CTLCOLORDLG` test (the EXE loads it there), and needs 4 pads;
  `select_fill`'s pad is then 1 and `select_game_proc`'s 15. (With these `overcoat_proc` is
  7 bytes off without a pad of its own.)
- WindowsMAKER's create functions take the four arguments of the function that calls them:
  `score_create` and `overcoat_create` are `(parent, msg, wparam, lparam)`, as
  `status_create` is (the callers push all four). The three named parameters each add a
  symbol to `prototypes.h`; to keep the count, six of `ui.c`'s file-local globals (the window
  handles and the quick play buttons' state, used by no other file) are left out of it with
  `protos-skip`, which leaves every other file's code unchanged. `status_dialog`'s first
  failure returns its (null) `hwnd`, not `NULL`.
- Fixes the port needs where the EXE's code is wrong on a 64-bit host or with host paths are
  under `#ifndef MATCHING` (the matching build defines `MATCHING`), or written so that the
  matching build's code does not change: `level_set_set_path` copies with `memmove` (it is
  called with `level_set_path` itself), `remove()` of a failed save goes through the port's
  path mapping, `board_fit` sets `off.z`, and the modeless list is sized with
  `sizeof(ModelessEntry)` (same code in the matching build).
- Not matched, and why:
  - `files_ask_open_name` / `files_ask_save_name` (two copies of the same dialog code in the
    EXE): `strcat(file, ".ESG")` is, in the EXE, `repne scasb` / `dec edi` and a 5-byte copy of
    the literal; CL 9.00 always takes the literal's length with another `repne scasb` and copies
    with `rep movs`. (Both match now, with C that 2.0's compiler compiles this way: not a sign
    of a later compiler.)
  - Same instructions, other registers, no pad (up to 48) or order of locals helps: `WinMain`
    (the cached API pointers in the message loop), `next_level` (which of the loop index and
    the `Square` pointer gets `ecx` and which `eax`, and `i` against `n` in the keep loop),
    `select_game_proc` without its pad (`IDOK`'s list and index swap `esi` and `edi`).
  - `overcoat_proc` (7 bytes with 11 pads): `cr.top - wr.top - dx` is computed as
    `cr.top - dx - wr.top` whatever the order or the parentheses in the C.
  - `keymap_proc`: CL keeps `SendDlgItemMessage` in `edi` where the EXE keeps the loop's `last`
    there, so `last` goes to the frame and every offset after it differs.
  - `game_tick`: the EXE loads `title_countdown` into `eax`, subtracts and stores it; the C's
    `title_countdown -= ms` is `sub [mem], esi` with any form tried (a local copy too).
  - `mouse_sensitivity_bld_proc` (`hwnd` and `lparam` swap `esi` and `edi`; no pad, local
    order or cast form moves them), `select_game_bld_proc`, `high_scores_bld_proc`.
  - `cube_roll`: in each case the EXE loads the global it changes (`cube_col`, `cube_row`)
    into `ecx` and `roll_steps` into `eax`; CL takes `eax` for the first. The order of the
    globals in `prototypes.h`, pads and statement orders do not change it.
  - `board_build`: the EXE keeps both loop counters counting up (`inc` / `cmp 11`) beside the
    square pointer; CL turns them into down-counters whatever the loop form (`int`,
    `unsigned`, `while`, an index into `board_squares`). `gap` and `inset` are ints there
    (`fild`), and each row's `y - gap + size` is computed once.
  - `board_set_palette`: the EXE loads `rgb` before `sub esp, 0x400`; otherwise the 16-colour
    loop now has the EXE's shape (pointers beside `k`, `k` tested).
  - `gdrv_fill_bitmap`: the EXE keeps `colour` in `ebx` (a dword load, then `movsx eax, bl`)
    and saves the row's count in a frame slot for `rep stosb`; the C's `char colour` is read
    from the stack each row.
  - `files_load_level_set` matches with `levels_buffer()` and `bonus_levels_buffer()` taking
    no argument (the EXE pushes the size once, for `_lread`) and `char` level counts in the
    `.ELV` header (`movsx`). Dropping the two `size` parameters takes two symbols out of
    `prototypes.h` between `game.c` and `ui.c`; with any balance found in this file's own
    sections, `cd_seconds_left` (`sound.c`) loads `cd_track_start` and `cd_track_length` the
    other way round, so the parameters stay and the function does not match. The rest of the
    C above is the EXE's shape.
  - `games_fill_combo`: `cb`, `SendMessage` and `want` rotate among `ebx`, `esi` and `edi`
    (115 bytes; 27 with 28 pads, where the list pointer gets `ebp`); no order of the locals,
    form of the loop or of the test, or parameter names moves them.
  - `level_set_wall`: the 4-bit fields give the EXE's code for the odd half but `old ^ v`
    where the EXE has `v ^ old`; written out by hand, `*b` is loaded before the branch.
  - Register rotations or commutative operand order only, with no pad up to 48 or order of
    locals found: `ui_sound_mode`, `overcoat_show_continue` (the window and the cached
    `GetMenu` / `CheckMenuItem` pointers), `wm_focus_client`, `wm_modeless_message`,
    `wm_move_on_screen` (2 bytes with 11 pads: `x + w`'s operands), `game_lost` (8 bytes:
    the index and `timeGetTime`'s pointer swap `ebx` and `ebp`), `ui_center_dialog` (14
    bytes: the width and height, and the order of the subtractions), `cube_update_rect`
    (the `cmp [mem], reg` direction and the two results of the flip),
    `wm_free_control_font` (14 bytes: `id`, the control and the font get `edi`, `ebx`,
    `ebp` in the EXE, as in `wm_set_control_font`, and `ebp`, `edi`, `ebx` here).
  - `gdrv_display_palette` (12 bytes; 6 with 25 to 28 pads, not kept): with a pointer to the
    entry (`e = &...entry[i]`) the loop has the EXE's registers only with the pads, and then
    the entry pointer's first value is still loaded after `pal` where the EXE loads it before.
    No order of the locals or form of the loop moves it.
  - `levels_from_v6` (matched later with `MATCH_PAD(levels_from_v6, 1)`, once `scores_add`
    had its pad): with `i++` in the `for` (CL then schedules the `inc` just before the first
    `memmove` call, as the EXE does) and `old` declared after `i`, only the loops' bottom
    tests differed: the EXE has `cmp edi, [level_count]` / `jl`, CL `cmp [level_count], edi`
    / `jg`. The pad turned them round, as pads do such compares.
  - `keymap_direction` (84 bytes): the EXE loads each `key_map[i]` into `eax` once and
    compares `key` (in `ecx`) with it; CL compares memory directly, with a local copy too,
    and with the operands either way round.
  - `wm_focus_toolbars` (66 bytes): the EXE keeps `GetWindow`, `SendMessage` and `SetFocus`
    in registers and loads `kind` once for both tests; CL keeps `&kind` in a register
    instead. Reusing `hwnd` for the walk, a `while` loop and a range written `> 0 && < 6` do
    not change it.
  - `wm_ctl_colour` (3 bytes): the EXE has two `return 0` blocks after the shared tail, one
    for a `STATIC` control without its grey bit and one for any other class. The `if` /
    `else` chain gives the bit's `return 0` in line; `lstrcmpi(...) || !(bit)` gives one
    block for both.
  - `gdrv_copy_bitmap` / `gdrv_copy_bitmap_transparent`: the EXE keeps the row count in
    `ecx` and reads `src` from the stack in each row; CL keeps both pointers' bitmaps in
    registers whatever the order of the declarations, the statements or the row step.
  - `random_empty_square`: the EXE keeps the walk's result in another register
    (`mov ecx, -1` / `mov ecx, eax` / `mov eax, ecx`) and loads the 0 for the first loop's test
    after the `pos < 0` check; no form of the `?:` or of the returns gives either.
  - `board_update_window_origin`: the EXE computes `r.bottom - r.top` before loading
    `board_origin_y`; every grouping of the sum, and a field reused for it, gives the other
    order.
  - `games_fill_listbox` matches with 18 pads (the count loop's `cmp` direction).
  - `gdrv_flip_bitmap`: the EXE loads the stride, the height and the bits into `esi`, `edi`
    and `ebp` and turns the height into the high row's pointer in place; CL keeps the height in
    `eax` for the halving, whatever the order of the declarations or of the expression.
  - (`board_black_palette`, which animates 491 entries from 10 as the EXE does, matches since
    the port's `AnimatePalette` changes only the `PC_RESERVED` entries, as Windows does.)

What is left
------------
The 78 functions that differ at 512 of 590, ranked by the kind of difference, easiest first
(bytes off in brackets; the notes above say what was tried). Kinds 1 and 2 are where a
rewrite can still win; the rest have so far given way only to pads, if at all.

1. Code or frame not yet as the EXE's, worth another look (a local the C has and the EXE
   does not is one cause: see `wm_draw_3d_frame`):
   `quick_buttons_show` (147: frame 4 bytes short, and the tail's two `stacked` tests),
   `cube_compute_steps` (102: a dead store the EXE keeps), `DibFromBitmap` (244: one jump),
   `wm_create_dialog` (395: the `switch` default and the copy loop), `poly_scan` (253:
   counted loop), `wm_remove_modeless` (150: the copy loop's pointer), `keymap_proc`
   (1521) and `main_wnd_proc` (470: helpers written out in the EXE),
   `SetPaletteStatic` (171), `DibMapRle8` (79), `board_fit` (527), `cube_roll` (196),
   `board_build` (327), `board_set_palette` (284), `files_load_level_set` (211),
   `games_fill_combo` (110), `window_mouse_move` (178), `window_create` (78).
2. Loads kept in registers or reloaded from memory: `cube_landed` (161), `keymap_direction`
   (84), `wm_focus_toolbars` (66), `wm_focus_client` (23), `game_tick` (345),
   `next_level` (58), `level_set_wall` (17), `random_empty_square` (36), `cube_update_rect`
   (24), `board_update_window_origin` (35), the `gdrv_*` bitmap functions (57-96).
3. Compare direction or commutative order: `wm_fit_children` (568), `wm_fit_client` (6),
   `board_draw` (18), `m3_multiply` (80), `m3_transform_h` (4), `poly_fill` (6),
   `poly_copy` (5), `wm_ctl_colour` (3), `overcoat_proc` (7), `select_game_bld_proc` (38),
   `window_draw_text` (10).
4. Registers only: `wm_scroll` (24), `wm_draw_button` (153), `wm_layout_toolbars` (622),
   `wm_user_proc` (555), `high_scores_bld_proc` (173), `mouse_sensitivity_bld_proc` (23),
   `wm_free_control_font` (14), `window_start_playing` (27), `DibMap4` (11),
   `DibMapToPalette` (526), the `ilbm_read_*` functions and `ilbm_skip_chunk` (37-260),
   `poly_add_point`, `poly_scan_edge` and `poly_texture` (inline assembly).
5. Same instructions (see "Unmovable differences"): `WriteDIB`, `DibMap8`, `game_new`,
   `game_lost`, `gdrv_display_palette`, `WinMain`, `v3_cross`, `m3_transform`,
   `sound_free_effects`, `sound_set_mode`, `overcoat_show_continue`, `ui_sound_mode`,
   `ui_center_dialog`, `window_key_up`, `window_input_tick`, `wm_move_on_screen`,
   `wm_modeless_message`.

Matching functions
------------------
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/match.py src/game/game.c game_cube_pos
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/match.py src/game/game.c --all
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/match.py --status

`match.py` compiles a C file with the real compiler under Wine (into `build/match/`, with
`/Ox` unless other flags are given), finds each function in the object file and compares it
with the original at its address from `decomp/symbols.txt`:
- every byte outside the relocated fields must be the same (the filler `cl` puts after a
  function is not compared);
- every relocated field must point at the same thing: a global or function from
  `symbols.txt` plus the same offset (a call may go through the incremental linker's `jmp`
  thunk), or the same import (checked by name in the EXE's import table). Fields whose target
  the tool cannot know (static data, string literals, the C library) are counted and shown.
  A `switch`'s jump table (and the `jmp [table + reg*4]` into it) points at labels inside the
  function: those fields must point at the same place in the EXE's copy, so a `MATCH` also says
  that every `case` goes where the EXE's does.

With a function name it prints `MATCH` or both listings side by side, differing lines marked
`*`; a `DIFFER` line ends in `same instructions` when the two have the same mnemonics in
the same order (only registers or operands differ). `--all` prints a line per function of the
file. `--status` does every file in `src/game`
and writes `decomp/match/STATUS.md`, the list of verified matches; run it after changing the
C (it takes a minute or two). Only functions in that list are claimed to match.

The whole EXE
-------------
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/link_exe.py
    python3 decomp/tools/pe_compare.py gamefiles/ENDORF95.EXE build/match/endorf95.exe

`link_exe.py` compiles every file of `src/game` with `/Ox`, in the order of the original's
objects, and links them incrementally with LINK 2.50, `LIBC.LIB` and the system libraries into
`build/match/endorf95.exe`. It writes, in `build/match` only (made from your EXE each time,
never committed): the `.def` of the nine exported window and dialog procedures (their
WindowsMAKER names from your EXE's export table, the C functions from `decomp/symbols.txt`),
the globals no C file defines yet, an object per C file with its `EXE_DATA` tables (your EXE's
bytes in `.data`, linked after the file's object; their pointers get relocations to the
functions and globals they point at), and `endorf95.res` from your EXE's resources.

`pe_compare.py` compares the linker's headers (version, entry point), the sections (address,
sizes, contents, the bytes under base relocations left out unless `--exact`), the imports and
the exports; `--section .text --from 4026c0 --to 41e9c0` narrows it down. First link:

| | Built | Original |
|---|---|---|
| linker | 2.50 | 2.50 |
| imports | the same 203 functions of the 5 DLLs, in another order | |
| exports | the same 9 | |
| `.text` | 0x23a06 bytes | 0x25be6 |
| `.data` | 0x37d8, 48% the same bytes at the same offsets | 0x39c0 |
| `.bss` | 0xa464 | 0xb104 |
| `.rsrc` | 0x73f9 (the same size; at another address) | 0x73f9 |
| padding | one run of `CC` after each object, 20 | 20 |

The game's code is 0x1a13c bytes built against 0x1c300: the functions that still differ, and
seven static helpers the C has where the original has the code written out (`project_quad`,
`draw_square_kind`, `write_int`, `use_game`, `about_has_font`, `keymap_add`, `keymap_show`),
which also add ILT entries (590 against 581).

Now (453 functions matching): `.text` 0x2573a against 0x25be6, `.data` 0x3950 against 0x39c0
(55% the same), `.bss` 0xa494 against 0xb104.

- Imports: LINK writes each DLL's imports in the order the objects' external symbols come, and
  an object's order is the compiler's symbol table, not the order of the calls in the file
  (sound.obj gives `timeGetTime`, `mciGetErrorStringA`, `mciSendCommandA`; the EXE has
  `sndPlaySoundA`, `mciSendCommandA`, `timeGetTime`, ...). So the import order follows from the
  declarations each file sees, like the registers do.
- `.bss`: the uninitialised globals are communal (`<common>` in the map), which LINK lays out in
  its own order, so the files' globals interleave in the original as in ours and the order is
  not the objects'. 3088 bytes of the 3184 missing are one gap in the original, 0x0042ac40 to
  0x0042b850 (after `poly_tex_h`, before `string_buffers`), that no code reads or writes: globals
  the original defined and never used. The last 4884 bytes are the C run-time's. The rest are
  small gaps of 4 to 28 bytes between globals.

Still to do for a whole match: every function, the static helpers written out as in the
original, the order of the imports, and the `.data` and `.bss` layouts (`EXE_DATA` tables
between a file's other globals, string literals).

The C run-time
--------------
    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/crt.py [--write]

finds `LIBC.LIB`'s functions in the EXE by their code (relocated fields left out): 149 of them
are found once each, from `memcpy` at 0x0041e9c0 to `_freebuf`, covering 19147 of the 33344
bytes from 0x0041e9c0 to the end of `.text` (the rest: functions shorter than 8 bytes, static
ones, and those found in more than one place). The imports of a whole-EXE link with this
`LIBC.LIB` are the same 203 functions as the EXE's, so the run-time is this version's.

Unmovable differences
---------------------
Functions whose difference from the EXE stayed the same through every C rewrite and flag tried,
kept here byte for byte. Visual C++ 2.2's compiler does not explain them (see "Visual C++ 2.2":
`v3_length` and `pal_is_16_colours` match with its headers, with either compiler); the number
of symbols declared before each function does. `CopyDib`, `v3_add`, `v3_dot`, `v3_length` and
`pal_is_16_colours`, once listed here, match with `MATCH_PAD` (see "Padding"); those below match
with no number of pads before them (up to 64). All have the same instructions as the EXE in
the same order; only registers, the order of the operands of a commutative operation, or the direction of a `cmp`
differ. What was tried for each: every order of the operands of `+` and `*` written in the C,
every order of the locals' declarations (and of their assignments), K&R parameter lists, other
integer types for the parameters and globals, `while`/`for`/`do` forms of the loops, and the
flags `/Op`, `/Oa`, `/Ow`, `/G3`, `/G4`, `/G5`, `/Gs`, `/Gf`, `/Ob0`, `/Zi` with `/O2` or `/Ox`
(and `/O1`, `/Os`, `/Ot`, `/Og` alone). The lines below are those that differ other than in
relocated fields (zeros in the object file); `match.py FILE FUNCTION` lists them in full.

### DibMap8 (dib.c)
5 of 34 bytes, first at +0x1, same instructions
```
CL 9.00 /Ox                                      | ENDORF95.EXE
8b4c2408 mov ecx, dword ptr [esp + 8]            | 8b542408 mov edx, dword ptr [esp + 8]
85c9 test ecx, ecx                               | 85d2 test edx, edx
8b542414 mov edx, dword ptr [esp + 0x14]         | 8b4c2414 mov ecx, dword ptr [esp + 0x14]
8a1c16 mov bl, byte ptr [esi + edx]              | 8a1c0e mov bl, byte ptr [esi + ecx]
49 dec ecx                                       | 4a dec edx
```
### sound_set_mode (sound.c)
1 of 120 bytes, first at +0xb, same instructions
```
CL 9.00 /Ox                                      | ENDORF95.EXE
3b3500000000 cmp esi, dword ptr [0]              | 3935cc4b4300 cmp dword ptr [0x434bcc], esi
```
### sound_free_effects (sound.c)
50 of 91 bytes, first at +0xc, same instructions
```
CL 9.00 /Ox                                      | ENDORF95.EXE
bd08000000 mov ebp, 8                            | bea84c4300 mov esi, 0x434ca8
8b3500000000 mov esi, dword ptr [0]              | 8b3d28854300 mov edi, dword ptr [0x438528]
8b3d00000000 mov edi, dword ptr [0]              | 8b1d30854300 mov ebx, dword ptr [0x438530]
8b1d00000000 mov ebx, dword ptr [0]              | 8b2d3c854300 mov ebp, dword ptr [0x43853c]
8b4500 mov eax, dword ptr [ebp]                  | 8b06 mov eax, dword ptr [esi]
ffd6 call esi                                    | ffd7 call edi
ffd7 call edi                                    | ffd3 call ebx
8b4500 mov eax, dword ptr [ebp]                  | 8b06 mov eax, dword ptr [esi]
ffd6 call esi                                    | ffd7 call edi
ffd3 call ebx                                    | ffd5 call ebp
c7450000000000 mov dword ptr [ebp], 0            | c70600000000 mov dword ptr [esi], 0
83c50c add ebp, 0xc                              | 83c60c add esi, 0xc
81fdd4000000 cmp ebp, 0xd4                       | 81fe744d4300 cmp esi, 0x434d74
```
### m3_transform (matrix.c)
8 of 96 bytes, first at +0x8, same instructions
```
CL 9.00 /Ox                                      | ENDORF95.EXE
d94008 fld dword ptr [eax + 8]                   | d94004 fld dword ptr [eax + 4]
d94004 fld dword ptr [eax + 4]                   | d94008 fld dword ptr [eax + 8]
d94004 fld dword ptr [eax + 4]                   | d94008 fld dword ptr [eax + 8]
d94008 fld dword ptr [eax + 8]                   | d94004 fld dword ptr [eax + 4]
d8ca fmul st(2)                                  | d8c9 fmul st(1)
d8ca fmul st(2)                                  | d8cb fmul st(3)
d84828 fmul dword ptr [eax + 0x28]               | d84824 fmul dword ptr [eax + 0x24]
d94024 fld dword ptr [eax + 0x24]                | d94028 fld dword ptr [eax + 0x28]
```
### poly_fill (polygon.c)
6 of 153 bytes, first at +0x20
```
CL 9.00 /Ox                                      | ENDORF95.EXE
391500000000 cmp dword ptr [0], edx              | 3b15b4774200 cmp edx, dword ptr [0x4277b4]
7c6a jl 0x402df2                                 | 7f6a jg 0x402df2
8d1c9500000000 lea ebx, [edx*4]                  | 8d1c9518704200 lea ebx, [edx*4 + 0x427018]
8d348504000000 lea esi, [eax*4 + 4]              | 8d3485bc774200 lea esi, [eax*4 + 0x4277bc]
8b0e mov ecx, dword ptr [esi]                    | 8b0b mov ecx, dword ptr [ebx]
030b add ecx, dword ptr [ebx]                    | 030e add ecx, dword ptr [esi]
391500000000 cmp dword ptr [0], edx              | 3b15b4774200 cmp edx, dword ptr [0x4277b4]
7dad jge 0x402d9f                                | 7ead jle 0x402d9f
```
