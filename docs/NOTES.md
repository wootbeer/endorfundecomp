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
In the manual's terms (`docs/NAMES.md` has the identifiers), checked against the code.

- The Unified Field is 11 x 11 squares (`GameState.squares`, 10 bytes each: kind, colour,
  points, time, count). The Light Body (the cube) rolls on it; its six faces are coloured, and
  the colour on top after a roll comes from the transition table at 0x00435930 (10-byte
  entries: the faces, then the next set for each direction: 0 left, 1 right, 2 up, 3 down).
- The cube can roll onto an empty square, or onto a block or Life Force whose colour is the
  one on top after the roll (`square_accepts`); landing on it merges with it (`square_land`):
  - Simple Block: its points (`Level.points`); only Abundance keeps a score
    (`game_set_score`), so elsewhere Simple Blocks just stand in the way.
  - Multiplier Block: the points times its spots (2..9, `Square.count`); goes away after a while.
  - Timer Block: 10 to 50 seconds (5 a section) on the Timer, no points. It does both things the
    manual offers as alternatives: the seconds go on the Timer, and once the level has started
    speeding up they also come off the speeding up (`ramp_ms`). Outside Abundance they also count
    towards the Challenge Level (`bonus_countdown`).
  - Global Block: every Simple, Multiplier, Timer and Global Block of its colour goes; their
    points count, the Timer Blocks' seconds don't.
  - Life Force: one less to go (`life_force_left`, on the Status Bar); the next one appears at
    once (`life_force_place`, at the LifeForce record's square or anywhere, never in the last
    one's colour). Landing on the last transcends to the next level (`next_level`).
- New Simple Blocks come every `new_min..new_max` tenths of a second, going down to
  `ramp_fastest` over `ramp_time` seconds after `ramp_delay`; each kind of Bonus Block comes on
  its own timer (`Level.multiplier`, `global`, `timer`: when it starts, how often, how long one
  stays).
- The level is lost when the Timer reaches 0 or the cube is trapped (`can_move`: no square it
  could roll to; Bonus Blocks of the wrong colour don't count as trapping, they go away). The
  Unified Field then fills with blocks, one every 20 ms (walls in a Bonus or Challenge Level),
  and the lose screen comes: the level set's lose picture and loop, and one of the positive
  messages from ENDOISMS.TXT (`messages_lose`). After the last level comes the win screen: a
  random picture from ART\WIN and a win message. Five seconds later the title returns.
- The Game Experience is the level set's (the LVTL chunk, `EXP_`):
  - Quickening: the score is the time taken (Elapsed Time, `GameState.seconds`), fewest first in
    Best Times; a lost game counts as 7200 seconds and is listed without a time.
  - Longevity: the levels go round from the first again after the last, so the game ends only
    when it is lost; the time played goes in Best Times, most first. The Status Bar shows no
    level count.
  - Abundance: points; High Scores, most first. Simple Blocks have points.
  The Select Game Experience dialog filters the list by experience (`play_mode`, 3 for all) and
  colours each game by its difficulty (`LevelSetInfo.difficulty`).
- Bonus and Challenge Levels are the same thing in the code (`in_bonus`, the LVBN records): a
  level with `bonus_on` is followed by one when it is earned.
  - Abundance (Bonus Level): when the level's points / 10 reach `bonus_needed`. The Status Bar's
    Score has a star while one can be earned, and lights up once it has been.
  - Quickening (Challenge Level), and Longevity too though the manual doesn't say so:
    `bonus_countdown` starts at `bonus_needed` seconds, goes down each second and up with
    Timer Blocks; finishing the level before it reaches 0 earns it. The Timer has a star while
    it can still be earned (Quickening only).
  - In one, no Bonus Blocks come; walls do, and the Life Force moves about (each LifeForce
    record's `time` and `distance`). The Status Bar says "Bonus Level" or "Challenge!"
    (Longevity: the level number). Afterwards the Unified Field is put back as it was.
- A level can be "continued" (`Level.continued`; not in the manual): when its time is up the
  next level takes over on the same board, and the time of a run of them is pooled.
- With CD music the Timer is the CD track's time left; with the WAV loops it is the level's
  `time`.
- The Status Bar comes in a wide, normal and narrow form to fit the window, and is not shown
  when the window is too small (`status_create`, `score_show`); the Timer blinks in its last 30
  seconds.
- The game state, 0x79b bytes at 0x0042bce0 (state word first: 2 is playing), is what a saved
  game holds, written as it is (`files_save_game`). Leaving a game that is not saved asks first
  when Save Game Alert is on (`game_save_alert`).
- Levels: 463-byte records, an array of them (0xfd34 bytes) for the set's levels and one for its
  Bonus / Challenge Levels; the current level is at 0x0042bcd0.
- High Scores / Best Times: 0x106 bytes, a count then ten 26-byte entries (name, value,
  levels), one file per level set.
- Timing: `game_tick` runs as often as it can and measures the time with `timeGetTime`. The
  game runs while the window has the focus (`window_focus`), and Space / P pause it.

The gambits
-----------
The manual's basic moves for reaching a block of the colour wanted, with the cube's colours as
they are (they follow from the rolling, nothing in the code knows them): the U (beside the
block: round it in a U), the Fence (in line with it: off the line, along, and back on), the
Double-U (diagonal to it: two Us), the 3-Space (three squares away in a line: straight at it)
and the L (diagonal, two apart: two to the side, then towards it).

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
- `random_empty_square` and `next_level`: skip square 0 when they wrap around (`next_level` can
  hang on it)
- `life_force_choose_next`: the target can't jump to the left edge
- `square_land`: a global takes the squares of its colour off the board but not off the list of
  squares that go away
- `levels_from_v5`: each converted level runs over the start of the next one
