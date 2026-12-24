# WhiteAlb.exe in C, by hand

The functions of the exe written as readable C, with names. It is a matching decompilation:
Visual C++ 5.0, the compiler of 1998, turns it into the same bytes as in the exe.

The port (`src/port`) is built from the same files with gcc for 64-bit machines, with
`WA_PORT` and `WA_C` defined. Where the two need something different it stands side by side:

- `ADDR` is a number that also holds an address: `int` for Visual C++, `intptr_t` for the port;
- `#ifdef WA_C`: the C of a function that the exe has in assembly language;
- `#ifdef WA_PORT`: places where the exe reads past the end of a table and gets what happens to
  lie next to it. The table is longer there, or lies with its neighbours (`src/port/vars.c`).

| File | Functions | Contents |
|---|---|---|
| `text.c` | 9 | Shift-JIS strings, the program's own `printf` |
| `data.c` | 0 | the tables and texts of the game, named after the screen and what they hold (`_x`, `_y` places, `_grid` where the keys go, `_words` texts); a name with `t_` is reached only through another table |
| `lz.c` | 1 | unpacking (LZSS) |
| `pak.c` | 9 | loose files, `.pak` archives |
| `pict.c` | 10 | pictures with their place on the screen, loaded data files |
| `cd.c` | 18 | CD music, its volume |
| `screen.c` | 24 | the 8-bit screen and its second copy, clipping, drawing pictures (24 ways), zoom, mosaic, waves, output to the window, data files again |
| `palette.c` | 23 | the 256-colour palette, `.c16` files, fades |
| `wave.c` | 18 | sound effects, volume |
| `sys.c` | 33 | random numbers, clock, timers, copying, registry, tables that turn colours into steps of light, numbered file names |
| `effect.c` | 1 | picks one of those effects |
| `clip.c` | 2 | cutting lines to the clip rectangle |
| `input.c` | 12 | keys and mouse; lines and rectangles |
| `font.c` | 11 | the font the player chooses, a line of text, and `text_run`: the text window, letter by letter, with its marks |
| `log.c` | 8 | the text already read, kept as marked-up text; `text_run` once more, writing it |
| `message.c` | 18 | state of the text window, letters and signs with their shadow, layers that text is written into |
| `tag.c` | 4 | the marks `#` (88 commands in the text: pictures, music, weather, the calendar, love) and `%` (dates and names) |
| `title.c` | 16 | the title menu |
| `weather.c` | 28 | snow, rain, and flakes in the wind |
| `frame.c` | 23 | one frame of the game, waiting for time, keys or sound, effects that go on with the time, sounds by number |
| `state.c` | 6 | the state of a new game, the save files |
| `day.c` | 22 | days and dates, who is met where, and which of the talks are open (`talk_ok`: a condition for each) |
| `stage.c` | 15 | light of the screen by colour and hour, the wipes from one picture to the next, shaking |
| `scene.c` | 179 | the calendar, love points, promises, and `scene_KK_NN`: 150 functions, each asking whether one scene of the story is due |
| `logo.c` | 4 | the mark of the maker at the start |
| `gallery.c` | 80 | the gallery: the list of pictures seen, and its seven screens |
| `view.c` | 13 | the picture behind the text, and the forty ways from one to the next |
| `chara.c` | 13 | who stands in front of the picture, coming and going |
| `ending.c` | 46 | the endings: those who took part, the names rolling up, lines that fade in and out |
| `script.c` | 9 | the script of a scene: load, find a place in it, go back |
| `save.c` | 25 | the screen of the save files |
| `player.c` | 53 | who plays: the names, the birthday, the blood type, and all of it once more |
| `wipe.c` | 2 | from one picture to the next, 14 ways |
| `talk.c` | 34 | the text window, the line and the page of text |
| `choice.c` | 22 | the answers to choose from |
| `sysmenu.c` | 24 | the menu of the right button, a line that waits for a key, yes or no |
| `music.c` | 16 | the room with the music |
| `kana.c` | 27 | a name is put in |
| `opening.c` | 30 | the opening |
| `topic.c` | 15 | what to talk of: the eight signs |
| `week.c` | 21 | the plan for the next seven days: loading, opening, closing, the keys |
| `answer.c` | 10 | a question with two answers in the text window |
| `status.c` | 19 | the date, the tiredness and the face at the left |
| `main.c` | 8 | what comes after what |
| `command.c` | 1 | the commands of a script, one after another: the largest function of the program |
| `weekplan.c` | 5 | the plan on the screen, its loop and its demonstration |
| `win.c` | 20 | start and end, window messages, menu, window size, full screen |
| `game.rc` | 0 | the menus, the two dialogs and the icon (`icon.txt`, a digit for each point); their numbers are in `resource.h` |

All 987 functions of the game are here. The end of the exe, 0x4395B0 to 0x43B2C0,
is the C library that came with the compiler and needs no source: `libc.py` finds it there piece by piece.

The names are ours; the exe has none. The screens are built alike, and so are the names of their variables:
`_shown` it is on the screen, `_at` the item pointed at, `_now` the item lit, `_drawn` the item lit when last drawn,
`_mx`, `_my` where the mouse was, `_lit` and `_plain` the two pictures of each item, `_row` and `_col` the place
of the keys. What is still called by its address (`g_467dac`) has a purpose we do not know or is never read.
The members of the game state (`game.h`) follow the commands in the texts where there is one: `ev_krm` is karma, `ev_lie` lies.

## Checking

The tools need Python and a 32-bit Visual C++ (not included), and your own game.

    py decomp/check.py --vc <Visual C++ folder> --game <game directory>
    py decomp/match.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [-d NAME]
    py decomp/libc.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [-v]
    py decomp/build.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [--out FILE] [--keep DIR]

All of them want the exe as Leaf's Ver.2.01 patch leaves it; one changed for `_inmm.dll` differs in the calls for
music and sound. `check.py` takes the one in the game directory, or another with `--exe`.

`check.py` runs most functions that can run alone side by side with the exe's own machine code, on random
input and on every entry of every archive, and compares results, memory and messages.
It shows that a function does the same; any 32-bit Visual C++ will do.

`match.py` compares the compiled bytes. It shows that the source is the same, and needs
the right compiler: Visual C++ 5.0 as first released (`cl` 11.00.7022), with `/O2`.

`libc.py` does the same for the C library, with the `LIBC.LIB` of that compiler.

`build.py` links the whole exe again with the `LINK.EXE` of that compiler and compares the files.
Code, C library, resources, import table, sections and addresses come out of the link. What has no source
is read from the original at build time: the build time, and the order and numbers of the import slots, which hang on other
versions of the import libraries. Its report lists that.

## State

- `match.py`: all 987 functions are byte for byte the same (223748 bytes).
- `build.py`: the exe comes out identical, all 318976 bytes. Read from the original for that are only
  the build time and the order and numbers of the import slots. The menus, dialogs and the icon come from
  `game.rc` and `icon.txt`, through the resource compiler (`RC.EXE`) of the same Visual C++. The 61872 bytes of tables and
  texts come from `data.c` and the strings in the other files.
- `libc.py`: all 41 pieces (7440 bytes) are those of the compiler's `LIBC.LIB`, byte for byte, and lead to the same addresses.
- `check.py`: strings, archives (all 20), clock, pictures, effects, lines and rectangles, tables of light, letters, layers, the text log, the text
  window and its marks, the effects over time, a new game and the choice of who is met also run the same.

## What the original source looks like

- Endless loops are `while (1)` with `if (x == 0) break; else if ...`. With `for (;;)` or
  the condition in the `while`, the compiler turns the loop round.
- `str_format` finds its arguments from the address of its first parameter
  (`&out + 2`), not with `va_start`.
- `lz_unpack`, `mem_copy`, `mem_zero` and the fill in `screen_clear` are inline assembly.
- The state of a game is one struct (`game.h`), and so is what is kept for all games. With separate
  globals the compiler joins or splits loops and moves stores otherwise.
- In a `do ... while (!done)` around a `switch`, `continue` leads to the test at the end and `break` to what
  stands before it. When the last `case` ends with `continue` and `default` with something else, the
  compiler puts the `case`s behind the end of the function (`sys_menu`).
- Many branches end with the same statements, written out in each of them (`text_run`, `text_draw`). Written
  once after the `if`, the machine code is as long but the registers differ.
- What only one file uses is `static` there (it lies in the part of the memory where the linker
  puts each file's own). With `extern` in its place the compiler takes other registers, and reads
  a value again from somewhere else: `chara_change` and `letter_get` came out right only so.
  With all but two of the others changed as well (`LOCAL` where `check.c` needs to reach them) every function stayed the same.
- `day_from` and `state_update` leave a variable without a value for input that should not occur.
- Tables are copied byte by byte in a loop, which the compiler turns into a copy of its own;
  `memcpy` gives other registers.
- A `switch` over `i & 15` lists its cases in one group for each kind of flake; the compiler
  gives every run of neighbouring numbers an entry of its own in the table.
- The binary search over a directory was pasted into three functions.
- The compiler's choice of registers depends on what stands before a function, so the
  functions of a file are in the order of their addresses.
- It also depends on how many names were declared before (the order in which the two sides
  of a sum are taken; it goes round in 32, 64 and 512 names). `names.h` makes up for names that the
  headers of the original must have had: with it `day.c` comes out right. So new declarations go into small headers
  (`line.h`, `win.h`, `sys.h`, `effect.h`, `font.h`, `title.h`, `weather.h`, `frame.h`), and a file includes only what it needs.

## Found on the way

- `file_check` creates a missing file and never closes it.
- `pak_load_res` never frees its copy of the directory.
- `%d` is unsigned: -1 prints as 4294967295.
- A loose file with the name of an archive entry is taken before the archive.
- `volume_devices` means to take only devices with a volume control, but tests with `|`
  in place of `&`, so it takes all.
- `wave_shut_device` returns a value that is not set when no device is open.
- `pal_fade_run` hands on a device context that is not set yet when waiting is off from the start.
- The game takes only Japanese TrueType fonts, and asks again until there is one.
- In the text, `c` and `b` without a number take the colour from whatever was on the stack; so does
  `t` for the time when the music was stopped.
- The mark `#event` calls an empty function.
- `text_run` has the test for a double-byte letter wrong when it looks at the next one:
  every letter from 0x80 passes. It does no harm, as no single-byte letter stands in its list.
- The title has a hidden place, 21 x 19 points at 310, 76, that gives a sixth answer.
- `rain_step` also works out the other end of every drop, but `rain_draw` never uses it.
- `sound_init` asks for sound 1 twice; the second time does nothing.
- `layer_put` returns 1 when it draws nothing, and no set value after drawing.
- `cd_exit` promises a result and gives none after closing.
- `cd_watch` starts a track again through `g_cd_numbers`, although it already has the number
  from that table. It does no harm: from 2 on the table gives each number itself.
- `pict_draw` in one colour without a shape always draws colour 0 (`and` where `or` was meant).
- `pict_draw` with a pattern and a table of 2 x 2 points, not transparent, crashes: a `push`
  without its `pop`.
- `screen_zoom_out` steps by the width of the right side in the quarter to the left and below,
  so that quarter fits only when the middle of the screen is the centre.
- `line_pattern` from right to left writes until it crashes: the length stays negative.
- `line_dither` has up and down the wrong way round; the game only draws level lines with it.
- `input_take` clears the bit of the enter key where it means the space key.
- The exe still holds the makers' menu with a debug window (a page for each heroine, date, love points,
  commands) and a dialog to choose an event. Nothing loads them, and no code answers them.
- `WinMain` has no message loop: the whole game runs inside `WM_CREATE`.
- `save_delete` writes a file of zeros; nothing is removed from the disk.
- The random numbers can run into a circle of only 136, 182 or 302 numbers, from about one start
  in 1800. A loop that draws until something fits could then go on for ever.
- `meet_mark` looks beyond the 120 days in the last week: there it reads the number of today.
