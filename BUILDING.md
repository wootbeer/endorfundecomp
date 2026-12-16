# Building

Needs CMake 3.16+, a C compiler and SDL2 (without SDL2 only the game library is built).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This builds `endorfun`. Run it with your game files (the CD's contents, with `ENDORF95.EXE`):
```
build/endorfun --game /path/to/endorfun-cd
```
or set `ENDORFUN_DIR`. Settings and saves go to SDL's per-user folder.

### The original's behaviour
The port changes a few things about how the game plays (each is under
`#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)` in `src/game`, and listed under
Changed in `CHANGELOG.md`): the title's music keeps playing past a click, a tap or a dialog,
and starts again when you come back from another program. To play as the original did:
```
cmake -S . -B build-original -DCMAKE_BUILD_TYPE=Release -DENDORFUN_ORIGINAL=ON
cmake --build build-original --config Release
```
On Android, `./gradlew assembleRelease -PendorfunOriginal`. Fixes that keep the game from
crashing or reading past a buffer (values the EXE leaves unset, an oversized save record)
stay in either way; the matching build (`docs/MATCHING.md`) is the EXE's code exactly.
The tag `decomp-512` marks the decomp as it stood before any of these changes, at 512 of 590
functions matching.

### Scripted tests

`--headless` runs without a window. These options script a run; MS is milliseconds after the
start, and screen coordinates are the game's (800 x 600 by default):

| Option | |
|---|---|
| `--screenshot FILE.bmp --after MS` | save the screen at MS and quit (default 3000) |
| `--shot FILE.bmp@MS` | save the screen and go on (any number) |
| `--press KEY@MS` | a key: F1-F12, LEFT, RIGHT, UP, DOWN, RETURN, ESCAPE, SPACE, TAB, BACK, DELETE, ALT, a letter or digit |
| `--hold KEY@MS`, `--release KEY@MS` | press a key down, let it go |
| `--click X,Y@MS`, `--rclick X,Y@MS` | a left or right click |
| `--move X,Y@MS` | move the pointer (steers the cube while playing) |
| `--type TEXT@MS` | type characters (names in dialogs) |
| `--menu ID@MS` | a menu command, by its `IDM_` number (`src/game/endorfun.h`: 4000 Select New Game, 4004 Save Game As, 4005 Play Saved Game...) |
| `--size WxH@MS` | resize the game's window |
| `--focus out@MS`, `--focus in@MS` | the window loses or gets back the focus (another program switched to and back) |
| `--close MS` | the window's close button (as Alt+F4) |
| `--quit MS` | quit |

`--menu` posts the command straight to the main window, so it gets through even while a modal
dialog is open (a player could not do that); close dialogs first. A key in a message box
(`--type y`) answers it by its underlined letter, as in Windows.

For example, the title, then the first level of the game selected (Beginner1 at first):
```
build/endorfun --game DIR --headless --shot title.bmp@3000 --press ESCAPE@3500 \
    --press F2@4000 --press RETURN@5000 --shot level.bmp@9000 --quit 9500
```

## Windows
Visual Studio 2019 or newer (open the folder, or use the commands above), or MinGW.

With Visual Studio, pass SDL2's VC development package: `-DSDL2_DIR=<SDL2>/cmake`, and put
`SDL2.dll` next to `endorfun.exe`.

To cross-build on Linux (with SDL2's mingw development package unpacked):
```
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake \
  -DCMAKE_PREFIX_PATH=<SDL2>/x86_64-w64-mingw32 -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH
cmake --build build-win
```

## Linux and the Steam Deck
```
sudo apt install build-essential cmake libsdl2-dev
```
Then the commands above. The CI builds in the Steam Runtime (sniper) so the program will run on
the Steam Deck.

## Android
JDK 17 and the Android SDK with NDK 26.3.11579264 and CMake 3.22.1:
```
cd android
./gradlew assembleRelease
```
The APK is `android/app/build/outputs/apk/release/app-release.apk`. CMake fetches SDL2 2.32.10
and builds it for each ABI. Without `ENDORFUN_KEYSTORE` (and `ENDORFUN_KEYSTORE_PASSWORD`,
`ENDORFUN_KEY_ALIAS`, `ENDORFUN_KEY_PASSWORD`) it is signed with the debug key.

## The decomp tools
Python 3 and capstone (`pip install capstone`); see `docs/DECOMP.md`. The matching build needs
your own Visual C++ 2.x: see `docs/MATCHING.md`.
