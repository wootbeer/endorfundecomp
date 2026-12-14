# Changelog

## Unreleased

### Added
- Tools to map `ENDORF95.EXE`: PE reader, function finder, listings, cross references,
  resource dump, symbols from the C
- The decompiled C of the graphics (polygon fill, DIBs, IFF pictures, 8-bit bitmaps), the 3D
  board and cube, the camera and vector maths, the sound and CD music, the files (level sets,
  options, saved games, high scores, the ENDOISMS messages) and the game window's input
- The Win32 header of the port, file format notes, matching tooling
- The game's rules, WinMain and the main window, part of the windows and dialogs (ui.c)
- The port's Win32 layer on SDL2 (`src/sys`) and the `endorfun` program: reads the player's
  ENDORF95.EXE, runs to the title screen; headless screenshots for tests
- CI builds the program for Linux (Steam Runtime), Windows (Visual Studio) and MinGW
