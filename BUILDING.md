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
or set `ENDORFUN_DIR`. Settings and saves go to SDL's per-user folder. For tests without a
display: `--headless --screenshot title.bmp --after 3000`, and `--press KEY@MS` to press keys.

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
