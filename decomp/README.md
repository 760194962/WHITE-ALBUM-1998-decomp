# WhiteAlb.exe in C, by hand

The program itself runs on the exe translated instruction by instruction
(`src/recomp/wa_exe.c`). This folder is something else: the same functions written as
readable C, with names, one group at a time. Nothing here is used by the port.

The aim is a matching decompilation: C that Visual C++ 5.0, the compiler of 1998,
turns into the same bytes as in the exe.

| File | Functions | Contents |
|---|---|---|
| `text.c` | 8 | Shift-JIS strings, the program's own `printf` |
| `pak.c` | 9 | loose files, `.pak` archives, LZSS |
| `sys.c` | 5 | random numbers, clock, timers, copying |

22 of 1028 functions (the 1028 include the C library).

## Checking

Both tools need Python and a 32-bit Visual C++ (not included), and your own game.

    py decomp/check.py --vc <Visual C++ folder> --game <game directory>
    py decomp/match.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [-d NAME]

`check.py` runs every function side by side with the exe's own machine code, on random
input and on every entry of every archive, and compares results, memory and messages.
It shows that a function does the same; any 32-bit Visual C++ will do.

`match.py` compares the compiled bytes. It shows that the source is the same, and needs
the right compiler: the exe's linker version is 5.0. With Visual C++ 4.2 two functions
match already, the others come out with other registers.

## State

- `check.py`: all 22 functions the same, all 20 archives (built with Visual C++ 4.2).
- `match.py`: not tried with Visual C++ 5.0 yet.

## Found on the way

- `file_check` creates a missing file and never closes it.
- `pak_load_res` never frees its copy of the directory.
- `%d` is unsigned: -1 prints as 4294967295.
- A loose file with the name of an archive entry is taken before the archive.
