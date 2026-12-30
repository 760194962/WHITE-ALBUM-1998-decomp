# WHITE ALBUM (1998, PC) — decompilation and port

A matching decompilation of Leaf's 1998 PC visual novel **WHITE ALBUM**
(Ver.2.01) and a port of it to Windows, Linux and Nintendo Switch.

## The programs

`white-album` (`whitealbum-nx.nro` on the Switch): the game's own source, as
`decomp/` has it, compiled for today's machines. Visual C++ 5.0 builds the exe of
1998 from the same files, byte for byte. Here it runs on a small Windows of SDL2
(`src/port/win32.c`) that answers its Win32 calls.

`white-album-recomp`: the program that came before, and what the other one is
compared with: `WhiteAlb.exe` translated to C instruction by instruction
(`tools/re/lift.py`, `tools/re/recomp.sh` → `src/recomp/wa_exe.c`). Given the same
keys on the same clock, both draw the same pictures. Windows and Linux only.

`port/` holds the pieces they share: CD audio, sound and the font.

## Legal and asset policy

The repository contains **no** game data. At run time the programs read the user's
own `WA*.pak` archives and CD audio (disc image as BIN+CUE, or a `music/` folder)
from the game directory. `white-album-recomp` also needs `WhiteAlb.exe` Ver.2.01
(SHA-1 `4041676dc83a9ce40d57c11a57126617e6540b38`, or the `_inmm` variant with `.data`
SHA-1 `2aa4d659211c1ff993e9475dc2ed01716c451d05`). The disc as sold is Ver.1.00: apply Leaf's official patches
`wa_201pg.exe` and `wa_201dt.exe` first; Ver.1.00 is refused.

## Building

### Windows (MinGW + Ninja)
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSDL2_ROOT=/path/to/SDL2/x86_64-w64-mingw32 \
  -DCMAKE_EXE_LINKER_FLAGS="-static-libgcc"
cmake --build build
```

### Linux
```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Nintendo Switch (devkitPro)
```bash
make -f Makefile.switch -j$(nproc)
```

## Running

```bash
white-album --dir "<game directory>" [--save <dir>] [--scale <n>]
```

It writes its saves and settings to `--save` (default
`wa-save`), never into the game directory. On the Switch the game files go in
`sdmc:/switch/whitealbum-nx` and saves in its `save` folder.

### The port's own menus (`src/port/overlay.c`)

Drawn over the game; while one is open the game hears no keys.

- **F1 / pad Start: settings** — BGM and SE volume, auto-read and its wait (half a second to five),
  skip mode (seen only, the default, or all), seen text fast or normal, the
  original's own five options (no rain or snow, fast palette, background,
  character and message),
  scaling (smooth, sharp, integer), fullscreen (not on the Switch), and the controls: OK, cancel,
  right click, message log, hold to skip and auto-read, each on a key and a pad button.
  Both sticks work as the d-pad.
  It looks like the game's own menus: the picture darkened, the game's letters in white,
  the lit line in red; OK steps a value up and round, left and right change it both ways.
  The lines come in three groups: the values that left and right change, ending with the
  language of the settings, Japanese (the default) or English; the two pages of their own, the
  game's options and the controls; and the way back.
  A key or button that another action already has changes places with the one it replaces.
  Saved in `<save>/recomp.cfg`.
- **B / pad X: message log** (`src/port/history.c`) — the messages read so far, with who said
  them, in the game's own letters over the darkened picture. Up and down go by a message, left
  and right by a screen, cancel leaves. It opens on the text, a choice or the conversation
  panel, goes back over earlier scenes too (the original's own paging does not), and is
  emptied at the title and by loading. Nothing of it is kept in the saves.
- **F9 / pad ZL+ZR+Start (Plus): debug menu** (`src/port/debug.c`) — the makers left the
  names of their debug menu in the exe's resources (`MENU_DEBUG` in `decomp/game.rc`),
  but not the code behind it. This one has their pages, filled with what the game
  keeps under those names: go to a scene of any script or to any day, the week's
  plan, the hero, topics, love points, each heroine's flags; and force skip
  (unread text too) and the weather.

Default keys: Enter OK, Esc cancel, Backspace right click, left Ctrl hold to
skip, A auto-read. Skipping is the game's own (its right-click menu has it for
read text): changes of the picture go by as fast as the text. Auto-read presses OK for
you while the game waits on a message. Choices and menus stop both.
On the text, any button but hold to skip turns auto-read off; it is also off
after a return to the title and at each start. OK, cancel or hide stops a
running skip mode and does nothing else. The skip mode also ends at unread
text (unless set to all), a choice or a menu.
OK, cancel, a mouse button or hold to skip also ends the Leaf logo at once.

## Decompilation

`decomp/` holds all of the exe's functions as readable C. Visual C++ 5.0 builds the same exe from it, byte for byte.
See [decomp/README.md](decomp/README.md).

## Documentation
- [WhiteAlb.exe Ver.2.01: what the port works from](docs/exe-analysis.md)
- `docs/index.html`: a browser page that packs the Switch build with the
  user's own files (needs GitHub Pages, run by hand: `pages` workflow)
