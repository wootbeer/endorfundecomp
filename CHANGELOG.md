# Changelog

## Unreleased

### Changed
- The title's music (and an end screen's) keeps playing when you click or tap past it or
  open a dialog such as Select New Game; the original stopped it until the next game.
  Starting a game, or switching to another program, still stops it

### Added
- Help > About Endorfun Port...: the port's version and credits, with a button that opens
  https://github.com/wootbeer
- `ENDORFUN_ORIGINAL` CMake option (`-PendorfunOriginal` on Android): leaves out the port's
  changes to the game's behaviour, so it plays as the original did
- Tag `decomp-512`: the decomp before the port changed any of the game's behaviour

### Fixed
- Android: the game had the phone's whole resolution (2400 x 1080, say), so the play field
  and the menus were tiny. It now gets a screen 480 high, as wide as the phone's in
  proportion, scaled up to fill it, and the menu bar and items are finger-sized
- Android: the game closed as soon as it started. Painting the menu bar told `snprintf` the
  accelerator buffer was 128 bytes (it is 64); Android's fortified C library stops the
  program on that
- Switching to another program and back: the window is told it lost and regained the
  focus as on Windows (the game pauses, and the palette is restored on return), and the
  title's or an end screen's music starts again
- Alt+Tab to another program no longer opens the menu bar unseen (SDL sends Alt's release
  after the focus has gone), where the arrow keys and Enter then changed options such as
  Color Animation
- A dialog, message box or menu opened while the mouse steers (Save current game? on
  Alt+F4 or closing the window) gives the mouse back; it stayed locked and hidden

### Added
- `--focus out@MS` / `--focus in@MS`, `--hold KEY@MS` / `--release KEY@MS`, `--close MS` test options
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
- All 590 game functions in C: the rest of ui.c (menu commands, status board, dialogs) and
  the WindowsMAKER run-time
- The port draws the EXE's dialogs and menus with its own controls and a built-in font, clips
  windows by z-order, and runs levels
- CD music from ripped tracks (`MUSIC\TRACKnn.OGG` or `.WAV`), gamepads, relative mouse
- Android: SDL2's project with an importer for the game files (SHA-1 checked) and touch
  controls; CI builds the APK
