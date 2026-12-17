Endorfun Decomp
===============

Endorfun (1995, Windows) decompiled to C and ported to Windows, Linux, Steam Deck and Android.

You will need the game files from a licensed copy in order to play it.

Unofficial fan project, not affiliated with the rights holders. **No game data is included.**

What's new in each release is in [CHANGELOG.md](CHANGELOG.md).

Features
--------
- Runs on Windows, Linux, Steam Deck and Android, no Windows 95 needed
- Window or full screen, scaled to fit
- Game controllers with no setup, including handhelds like the Steam Deck
- Touch controls on Android, with finger-sized menus
- The CD's music from your own rips of its audio tracks
- The game's menus and dialogs, drawn from your copy of the game
- The whole game decompiled to readable C, 512 of 590 functions matching the original byte for byte

Game Files
----------
You need the Windows 95 version from the Endorfun CD. Copy these from the CD:
- `ENDORF95.EXE`, `ENDORFUN.BVW`, `ENDOISMS.TXT`
- the `ART`, `ELVRL`, `RLOOPS` and `SFX` folders

The port checks `ENDORF95.EXE` (SHA-1 `24262a44ea1ab6dca1808834865c2341eee74fdc`) and reads
the game's menus, dialogs and tables from it.

### CD music
The music is in the CD's audio tracks. To hear it, rip them to Ogg Vorbis or WAV and put them in
a `MUSIC` folder with the game files, named by track number: `TRACK02.OGG`, `TRACK03.OGG` and
so on (track 1 is the data track). Then choose CD music when you start a game. By default
the game plays its own music loops, which need no CD.

Windows and Linux
-----------------
Unzip the release and put the game files next to `endorfun`, or in a `gamefiles` or `Endorfun`
folder next to it. You can also give the folder: `endorfun --game path/to/Endorfun`.

F11 or Alt+Enter switches full screen. `--fullscreen` starts in full screen.

Settings, saved games and high scores are kept in your user folder, so the game folder can be
read only:
- Windows: `%APPDATA%\EndorfunDecomp\Endorfun`
- Linux: `~/.local/share/EndorfunDecomp/Endorfun`

The Linux build is made in Valve's Steam Runtime, so it runs on most distros from 2019 on.

Steam Deck
----------
1. In Desktop Mode, unzip `endorfun-0.1-linux-x86_64.tar.gz` somewhere, for example `~/Games/Endorfun`.
2. Put the game files in a `gamefiles` folder next to `endorfun`.
3. In Steam, **Add a Non-Steam Game**, browse to `endorfun` and add it. `endorfun.png` can be used as its icon.
4. Go back to Game Mode and play.

It starts in full screen and the Deck's controls work as a controller.

Android
-------
Install the APK and open Endorfun. The first time, it asks for the game files: choose the CD's
folder, a copy of it, or a zip of it. The files are copied into the app.
To pick other files later, long-press the icon and choose **Change game files**.

Back is Esc. A controller works too.

Controls
--------
| | Keyboard | Mouse |
|---|---|---|
| Roll the cube | Arrow keys (set in Options > Keyboard Controls) | Move the mouse while playing |
| Start or go on playing | Enter | Click |
| Stop playing | Esc, Space | |
| Menus | Alt, F10, Alt and a letter | Click the menu bar |

Controller:

| | Button |
|---|---|
| Roll the cube, move in menus and dialogs | D-pad, left stick |
| Start or go on playing, OK | A, Start |
| Stop playing, Cancel | B |
| Menu bar | Back |
| Select New Game (F2) | X |
| Resume Game (F3) | Y |
| Next or previous field in dialogs | RB, LB |

Touch (Android): tap and drag work as the mouse in the menus and dialogs. While playing, drag
from where you touch to roll the cube that way, and tap to start or go on.

Building
--------
    cmake -S . -B build
    cmake --build build --config Release

SDL2 is downloaded and built in if it isn't installed. More in [BUILDING.md](BUILDING.md),
including Android, the byte-matching build and `-DENDORFUN_ORIGINAL=ON`, which plays exactly
as the original did.

`tools/release.sh` makes the release packages:
- Linux: built in the Steam Runtime if Docker or Podman is installed
- Windows: needs MinGW-w64
- Android: needs `ANDROID_HOME`

Releases
--------
GitHub builds every push. Pushing a version tag (`v0.1`, the same as the `VERSION` file) also
publishes a release with the Linux, Windows and signed Android builds, and that version's part
of the changelog. The APK is signed with these repository secrets (Settings > Secrets and
variables > Actions):
- `ENDORFUN_KEYSTORE_BASE64`: the .jks file in base64
- `ENDORFUN_KEYSTORE_PASSWORD`, `ENDORFUN_KEY_ALIAS`, `ENDORFUN_KEY_PASSWORD`

Source
------
- `src/game`: the decompiled game, one file per original object file, each function marked
  with its address. The original's bugs are kept and marked `BUG:`. The port's few changes
  are marked `#ifndef MATCHING`
- `src/sys`: the port's Windows layer on SDL2: windows, drawing, menus, dialogs, sound
- `android`: the Android app
- `decomp`: the tools to study the EXE and to check the byte matching. See
  [docs/DECOMP.md](docs/DECOMP.md) and [docs/MATCHING.md](docs/MATCHING.md)

The tag `decomp-512` is the decompilation before the port changed anything about how the game
plays.

Credits
-------
- Onesong Partners and Time Warner Interactive, for the original game
- [SDL2](https://libsdl.org/)
- [font8x8](https://github.com/dhepper/font8x8) by Daniel Hepper (public domain)
- [stb_vorbis](https://github.com/nothings/stb) by Sean Barrett (public domain or MIT)

Their licenses are in [licenses](licenses).

License
-------
The project's own code is GPL-3.0, see [COPYING](COPYING). The game itself belongs to its
rights holders.
