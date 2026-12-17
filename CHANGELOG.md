# Changelog

## 0.1 - first release

### Added
These are new, not in the original game.
- Runs on Windows, Linux, Steam Deck and Android, no Windows 95 needed
- Window or full screen (F11 or Alt+Enter), with the picture scaled to fit; full screen on its own on the Steam Deck
- Game controllers work with no setup: D-pad or stick rolls the cube and moves in menus, A / Start plays, B stops, Back opens the menu bar, X and Y are Select New Game and Resume Game
- Touch controls on Android: tap and drag work as the mouse, and while playing a drag rolls the cube. The screen is scaled up and the menus are finger-sized
- Android: pick the CD's folder or a zip of it once and the app copies the game files in
- The CD's music from your own rips of its audio tracks (`MUSIC/TRACK02.OGG` and so on, or WAV)
- The title's music keeps playing when you click past it or open a dialog
- Help > About Endorfun Port, with a link to https://github.com/wootbeer
- Settings, saved games and high scores are saved in your user folder, so the game folder can be read only
- The full game decompiled to C, 512 of 590 functions matching the original program byte for byte, with a build that plays exactly as the original did (`-DENDORFUN_ORIGINAL=ON`)

### Fixed
These are fixes to the original game.
- Reading `ENDORFUN.BVW` no longer writes past its buffer when a FLGS block is bigger than 4 bytes
- The board and cube drawing no longer use values that were never set (palette cycling ranges, the cube's offset, texture steps on the first row)
