# WHITE ALBUM (1998, PC) — static recompilation and port

A static recompilation of Leaf's 1998 PC visual novel **WHITE ALBUM**
(Ver.2.01) and a port of it to Windows, Linux and Nintendo Switch.

## The program

`white-album-recomp`: the whole of `WhiteAlb.exe` translated to C
(`tools/re/lift.py`, `tools/re/recomp.sh` → `src/recomp/wa_exe.c`), running on
a small Windows of SDL2 (`src/recomp/win32.c`) that answers its Win32 calls.
Nothing of the game is rewritten: it draws, plays and saves as the exe does.
Built for Windows, Linux and Nintendo Switch (the Switch build has not been run
on hardware yet). `port/` holds the pieces it shares: the exe check, CD audio,
sound and the font.

## Legal and asset policy

The repository contains **no** game data. At run time the program checks the
user's own Ver.2.01 `WhiteAlb.exe` (SHA-1
`4041676dc83a9ce40d57c11a57126617e6540b38`, or the `_inmm` variant with `.data`
SHA-1 `2aa4d659211c1ff993e9475dc2ed01716c451d05`) and read it, the `WA*.pak`
archives and the CD audio (disc image as BIN+CUE, or a `music/` folder) from the
game directory. The disc as sold is Ver.1.00: apply Leaf's official patches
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
white-album-recomp --dir "<game directory>" [--save <dir>] [--scale <n>]
```

It writes its saves and settings to `--save` (default
`wa-save`), never into the game directory. On the Switch the game files go in
`sdmc:/switch/whitealbum-nx` and saves in its `save` folder.

### The recomp's own menus (`src/recomp/overlay.c`)

Drawn over the game; while one is open the game hears no keys.

- **F1 / pad Start: port settings** — BGM and SE volume, auto-read and its speed,
  skip mode (seen only, the default, or all), seen text fast or normal, the
  original's own five options (no rain or snow, fast palette, background,
  character and message),
  scaling (smooth, sharp, integer), fullscreen, and the controls: OK, cancel,
  right click, hold to skip and auto-read, each on a key and a pad button.
  Saved in `<save>/recomp.cfg`.
- **F9 / pad ZL+ZR+Start (Plus): debug** — day, EVE/BLK/MES, music track and weather of the
  running game; force skip (unread text too); weather now (the exe's own
  snow, rain and heavy snow); HP and karma.

Default keys: Enter OK, Esc cancel, Backspace right click, left Ctrl hold to
skip, A auto-read. Skip and auto-read press OK for you while the game waits
on a message, so choices and menus still stop them.
On the text, any button but hold to skip turns auto-read off; it is also off
after a return to the title and at each start. OK, cancel or hide stops a
running skip mode and does nothing else. The skip mode also ends at unread
text (unless set to all), a choice or a menu.
OK, cancel, a mouse button or hold to skip also cuts the Leaf logo short.

## Decompilation

`decomp/` holds all of the exe's functions rewritten as readable C. Visual C++ 5.0 builds the same exe from it, byte for byte.
The port does not use it. See [decomp/README.md](decomp/README.md).

## Documentation
- [WhiteAlb.exe Ver.2.01: what the port works from](docs/exe-analysis.md)
- `docs/index.html`: a browser page that packs the Switch build with the
  user's own files (needs GitHub Pages, run by hand: `pages` workflow)
