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

## What was compared, and what was not

The checks were run by hand with scripts that are not in this repository; what is
here are the seven routes they followed (`tools/re/route_*.txt`: Yuki, Rina, Haruka,
Misaki, Mana, Yayoi and the bad ending).

`white-album-recomp` against the original `WhiteAlb.exe`, both on the same virtual
clock and given the same input, every picture drawn (the whole 640x480) and every
sound call compared:

- 9 whole playthroughs, among them all 7 endings with the staff roll, snow, rain and
  the transitions: no picture and no sound call differed.
- each of the 1243 scenes of `WAEVE.pak` that are not empty, started directly and
  run for up to 400 seconds of the virtual clock, one path through its choices:
  about 1.75 million pictures, none different. The other paths through the choices
  of a scene were not run this way.

`white-album` against `white-album-recomp`, the same way (the keys and mouse
messages of one replayed in the other, every picture and every sound call
compared): whole routes, single scenes and random input. The faults this found were
fixed; how many runs there were, and which routes, was not written down.

Not covered by any of this:

- sound as it is heard: the calls are compared, not the samples that come out, and
  nobody compared loudness or timing by ear. The 24 music tracks were only checked
  to decode as ffmpeg decodes them.
- saves: the files written were not compared byte for byte with the original's.
- the port's own additions (settings, message log, debug menu, the pad): they do
  not exist in the original, and were tried by hand on a PC.
- the Switch: all of the above ran on a PC. On the console the port was only played
  by hand.
- the music room, which the original has no way into.

## Legal and asset policy

The repository contains none of the game's files: no `.pak` archives (pictures, script,
sound), no CD audio, no saves and no `WhiteAlb.exe`. It does contain what was worked out
from the exe: its code as C (`decomp/`, and instruction by instruction in
`src/recomp/wa_exe.c`), and in `decomp/` also its tables, texts, menus and icon. The route
notes in `tools/re/` quote the texts of the choices. All of that remains Leaf's.

At run time the programs read the user's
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

The finished folder, to be copied as it is into `switch/` on the SD card, is
`dist/switch/whitealbum-nx` (not in git: it holds the game's files). It is made by the
packager page (`docs/index.html`), opened by a script in a headless Edge or Chrome, so
it has what the page's zip has:
```bash
node tools/pack.mjs --game "<game directory>" --exe "<WhiteAlb.exe Ver.2.01>" \
  --font C:/Windows/Fonts/msgothic.ttc --nro whitealbum-nx.nro
```
`--exe` is for a game directory whose `WhiteAlb.exe` is not the official one, `--font` may
be left out (the Switch's own font is used then), and without `--nro` the one already in
the folder is packed again. Saves and settings are never packed. Needs Node 22 or later.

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
  scaling (smooth, sharp, integer), fullscreen (not on the Switch), and the controls: OK,
  cancel / hide the text (cancel in every menu, on the story it hides the text), the game's menu,
  message log (in the lists of saves: copy and delete),
  auto-read, hold to skip and the skip mode, each on a key and a pad button
  (the Switch shows the buttons alone, laid out as the other pages). Cancel itself is Escape
  and has no line.
  Both sticks work as the d-pad.
  It looks like the game's own menus: the picture darkened, the game's letters in white,
  the lit line in red; OK steps a value up and round, left and right change it both ways.
  The lines come in three groups: the values that left and right change, ending with the
  language of the settings, Japanese (the default) or English; the two pages of their own, the
  game's options and the controls; and a line that puts the values of the first group back as
  they were at first (not the language, the controls or the game's options), above the way back.
  The page of the game's options has such a line for its five, which are all turned off, as the game
  starts with them, and the controls have one for theirs.
  A key or button that another action already has changes places with the one it replaces.
  Saved in `<save>/port.cfg` (the settings of an older `recomp.cfg` are taken over where there is none yet).
  The game's five options are kept the way the game keeps them: written to its registry key,
  which here is `<save>/registry.bin`, and read back by the game when it starts.
- **B / pad X: message log** (`src/port/history.c`) — the messages read so far, with who said
  them, in the game's own letters over the darkened picture. Up and down go by a message, left
  and right by a screen, cancel leaves. It opens on the text, a choice or the conversation
  panel, goes back over earlier scenes too (the original's own paging does not), and is
  emptied at the title and by loading. Nothing of it is kept in the saves.
- **The same button in the lists for saving and loading: copy or delete a save** (`more_run` in
  `decomp/save.c`) — a small menu beside the save that is lit; on an empty place nothing happens.
  A copy is the same file, byte for byte, with the time it was saved at; a place that is taken is
  asked about first, as when saving. Deleting asks too, and then writes zeros into that one file,
  as the original does to all of them when it puts everything back (`save_delete`). The original reads both.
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
  user's own files (on GitHub Pages, by the `pages` workflow); `tools/pack.mjs` runs
  the same page on this machine
