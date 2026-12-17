# Building

Needs CMake 3.16 or later and a C compiler. SDL2 is used if it is installed, otherwise it is
downloaded and built in.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run it with your game files: `build/endorfun --game path/to/Endorfun`.

Options:
- `-DENDORFUN_STATIC_SDL2=ON`: always build SDL2 in (the release builds do this)
- `-DENDORFUN_ORIGINAL=ON`: play exactly as the original did. The port's changes to how the
  game plays are left out (they are marked `#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)`
  in `src/game`). Fixes that stop crashes stay in

## Windows
Visual Studio 2019 or later: open the folder, or use the commands above.

To build on Linux with MinGW-w64:
```
cmake -S . -B build-win -DCMAKE_BUILD_TYPE=Release -DENDORFUN_STATIC_SDL2=ON -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
cmake --build build-win
```

## Linux and the Steam Deck
```
sudo apt install build-essential cmake libsdl2-dev
```
Then the commands above. The release build is made in Valve's Steam Runtime (sniper) so it runs
on the Steam Deck and older distros; `tools/release.sh` does that with Docker or Podman.

## Android
Needs the Android SDK with NDK 26.3.11579264 and CMake 3.22.1 (Android Studio installs them),
and Java 17 or later:
```
cd android
./gradlew assembleDebug
```
The APK is in `android/app/build/outputs/apk/debug`. Add `-PendorfunOriginal` for the
original's behaviour.

For a signed release build, copy `android/keystore.properties.example` to
`android/keystore.properties`, fill it in, then run `./gradlew assembleRelease`.
Keep the keystore and that file out of the repo.

## The decomp tools
Python 3 and capstone (`pip install capstone`), see [docs/DECOMP.md](docs/DECOMP.md). The
byte-matching build needs your own Visual C++ 2.0, see [docs/MATCHING.md](docs/MATCHING.md).

After changing a function's name, address comment or globals in `src/game`, run
```
python3 decomp/tools/symbols.py scan
python3 decomp/tools/symbols.py protos
python3 decomp/tools/symbols.py port
```
GitHub checks these files are up to date.

## Scripted tests
`--headless` runs without a window. These options script a run. MS is milliseconds after the
start, and X,Y are in the game's screen (800 x 600 by default):

| Option | |
|---|---|
| `--screenshot FILE.bmp --after MS` | save the screen at MS and quit |
| `--shot FILE.bmp@MS` | save the screen and go on |
| `--press KEY@MS` | a key: F1-F12, LEFT, RIGHT, UP, DOWN, RETURN, ESCAPE, SPACE, TAB, BACK, DELETE, ALT, a letter or digit |
| `--hold KEY@MS`, `--release KEY@MS` | press a key down, let it go |
| `--click X,Y@MS`, `--rclick X,Y@MS` | a left or right click |
| `--move X,Y@MS` | move the pointer (rolls the cube while playing) |
| `--type TEXT@MS` | type characters |
| `--menu ID@MS` | a menu command by its `IDM_` number (see `src/game/endorfun.h`) |
| `--size WxH@MS` | resize the window |
| `--focus out@MS`, `--focus in@MS` | the window loses or gets back the focus |
| `--close MS` | the window's close button |
| `--quit MS` | quit |

For example, the title, then the first level:
```
build/endorfun --game DIR --headless --shot title.bmp@3000 --press ESCAPE@3500 \
    --press F2@4000 --press RETURN@5000 --shot level.bmp@9000 --quit 9500
```
