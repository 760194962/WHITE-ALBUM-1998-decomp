#!/bin/sh
# Regenerates src/recomp/wa_exe.c: all of WhiteAlb.exe Ver.2.01 lifted to C, from
# the CRT entry point, the window procedures and the callbacks the program hands
# to Windows (EnumWindows 0x438410, the class 0x438680, 0x42c650 / 0x42c870).
# Needs the original exe: WA_EXE=/path/WhiteAlb.exe (plain or _inmm).
cd "$(dirname "$0")/../.." || exit 1
exec py -3 tools/re/lift.py src/recomp/wa_exe.c 0x439720 0x438410 0x438680 0x42c650 0x42c870 full
