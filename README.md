# WHITE ALBUM (1998, PC / LVNS4) — decompilation and port

A clean-room decompilation of Leaf's 1998 PC visual novel **WHITE ALBUM**
(Ver.2.01) and a port of it to Windows, Linux and Nintendo Switch.

## Two programs

- **`white-album-recomp`**: the whole of `WhiteAlb.exe` translated to C
  (`tools/re/lift.py`, `tools/re/recomp.sh` → `src/recomp/wa_exe.c`), running on
  a small Windows of SDL2 (`src/recomp/win32.c`) that answers its Win32 calls.
  Nothing of the game is rewritten: it draws, plays and saves as the exe does.
  It runs the logo, the opening, the title, the save screens, loading a save,
  events and the week planner; sound, saving and the later days are still being
  checked. Built and run on Windows so far.
- **`white-album-port`**: the earlier port, in which parts of the exe are
  lifted (`src/x86_logic.c`) and the rest written by hand (`src/`, `port/`).
  It is the one built for Linux and Switch. Its hand-written parts are to be
  replaced by the recompiled exe.

## Legal and asset policy

The repository contains **no** game data. At run time both programs check the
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
white-album-port   --dir "<game directory>"
```

`white-album-recomp` writes its saves and settings to `--save` (default
`wa-save`), never into the game directory.

## Documentation
- [WhiteAlb.exe Ver.2.01: what the port works from](docs/exe-analysis.md)
- [Port gap scan](docs/port-gap-scan.md)
- `docs/index.html`: a browser page that packs the Switch build with the
  user's own files (needs GitHub Pages, run by hand: `pages` workflow)
