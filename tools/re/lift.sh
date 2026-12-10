#!/bin/sh
# Regenerates src/x86_logic.c. Needs the original WhiteAlb.exe Ver.2.01: WA_EXE=/path/WhiteAlb.exe
cd "$(dirname "$0")/../.." || exit 1
ROOTS="0x40cdd0 0x40cee0 0x40cf00 0x40cfa0 0x40cfe0 0x40d120 0x424010 0x426890 0x40c6a0
0x411490 0x4114e0 0x411630 0x411660 0x411690 0x4116c0 0x4116f0 0x411720 0x411750
0x40da90 0x40e720 0x410c50 0x426570 0x40c940 0x425cd0 0x40c7f0"
# UI routines reached from the logic; the port implements these screens itself
STUBS="s:0x423a50 s:0x425f70"  # 0x423a50 date banner, 0x425f70 save-block snapshot (port does it)
exec py -3 tools/re/lift.py src/x86_logic.c $ROOTS $STUBS
