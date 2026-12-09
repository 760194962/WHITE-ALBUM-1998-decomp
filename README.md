# WHITE ALBUM (1998, PC / LVNS4) Decompilation & Modern Port

Clean-room decompilation and cross-platform port of Leaf's 1998 PC visual novel **WHITE ALBUM** (LVNS4) targeting:
- **Windows** (MinGW GCC + SDL2)
- **Linux** (GCC/Clang + SDL2)
- **Nintendo Switch** (devkitPro / devkitA64 + libnx + switch-sdl2)

## Legal & Asset Policy
This repository contains **zero** copyrighted game assets or extracted binary tables. At runtime, the port verifies the user's own official **Ver.2.01 `WhiteAlb.exe`** (`wa_201pg.exe`, SHA-1 `4041676dc83a9ce40d57c11a57126617e6540b38`, or `_inmm`-patched v2.01 with matching `.data` SHA-1 `2aa4d659211c1ff993e9475dc2ed01716c451d05`) — with fallback detection for Ver.1.00 `WhiteAlb.org` (`1690172b327b7a60644fb5fcb6f51147f6294020`) — and dynamically loads `.data` tables alongside the user's `WA*.pak` archives and CD-DA / BIN+CUE disc image.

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

## Documentation
- [Phase 1 Technical Analysis & Roadmap](docs/phase1_analysis.md)
