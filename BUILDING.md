# Building

Needs CMake 3.16+ and a C compiler.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

For now this builds the decompiled game as a library, `endorfun_game`; the playable program
comes with the Win32 layer on SDL2 (see `docs/PLAN.md`).

## Windows
Visual Studio 2019 or newer (open the folder, or use the commands above), or MinGW.

To cross-build on Linux:
```
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
cmake --build build-win
```

## Linux and the Steam Deck
```
sudo apt install build-essential cmake
```
Then the commands above. The CI builds in the Steam Runtime (sniper) so the program will run on
the Steam Deck.

## The decomp tools
Python 3 and capstone (`pip install capstone`); see `docs/DECOMP.md`. The matching build needs
your own Visual C++ 2.x: see `docs/MATCHING.md`.
