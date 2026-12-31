# WhiteAlb.exe Ver.2.01 — what the port works from

Everything in the port and in `white-album-recomp` is taken from Leaf's official
Ver.2.01 program (`wa_201pg.exe`, 1998-05-26). Ver.1.00 (the disc as sold,
1998-04-21) has its code and data at other addresses and is refused with a note
to apply the official patches `wa_201pg.exe` and `wa_201dt.exe` first.

The repository holds none of the game's files: both programs read the user's own
`WA*.pak` files at run time, and `white-album-recomp` the exe too. The port does not
need the exe, since its code, tables, texts and icon stand in `decomp/` as source.

## The executable

| | Ver.2.01 `WhiteAlb.exe` |
|---|---|
| Size | 318,976 bytes |
| SHA-1 | `4041676dc83a9ce40d57c11a57126617e6540b38` |
| `_inmm` variant | differs only in the import names (`WINMM.dll` → `_inmm.dll`); `.data` SHA-1 `2aa4d659211c1ff993e9475dc2ed01716c451d05` |
| PE timestamp | `0x356A5BD7` (1998-05-26), MSVC 5.0 |
| Image base / entry | `0x00400000` / `0x00439720` (CRT start; `WinMain` at `0x4384B0`) |

| Section | VA | Virtual size | Raw offset | Raw size |
|---|---|---|---|---|
| `.text`  | `0x00401000` | `0x3A2C6` | `0x00400` | `0x3A400` |
| `.rdata` | `0x0043C000` | `0x00337` | `0x3A800` | `0x00400` |
| `.data`  | `0x0043D000` | `0x38734` | `0x3AC00` | `0x11800` |
| `.idata` | `0x00476000` | `0x00D20` | `0x4C400` | `0x00E00` |
| `.rsrc`  | `0x00477000` | `0x00BD8` | `0x4D200` | `0x00C00` |

126 imports: KERNEL32 49, USER32 42, GDI32 15, WINMM 15, ADVAPI32 5
(`src/recomp/win32_imports.h` lists them all with their import-table slots).

## How the program runs

- `WM_CREATE` of the main window (procedure `0x438680`) calls the set-up at
  `0x438250` and then `0x438010` → `0x423C30`, and the whole game runs inside
  that message: every wait pumps messages itself (`0x438880`).
- The screen is an 8-bit DIB shown through a palette; `0x433B70` invalidates
  the window and `WM_PAINT` (`0x433C90`) draws it with `SetDIBitsToDevice` /
  `StretchDIBits` (`DIB_PAL_COLORS`). The compositor is `0x424C20`.
- Keys are read by polling `GetKeyboardState` (`0x432960`); edges become the
  trigger bits at `0x467DA9..0x467DAB` (`0x432ED0`). The mouse position comes
  from `WM_MOUSEMOVE`, scaled to 640×480 (`0x468910` x, `0x468908` y).
- Text is drawn from `GetGlyphOutlineA` (`GGO_BITMAP`) in the font picked from
  the Shift-JIS TrueType families (registry `SoftWare\Leaf\WhiteAlbum`).
- Music is CD audio through MCI (track times in TMSF, the mode polled every
  second to loop); sound effects are 22,050 Hz 16-bit mono `waveOut` buffers.

## The archives

`LEAFLOGO.pak` and nineteen `WA*.pak`. Each starts with a `uint32` count, then
`count` entries of 28 bytes in name order:

```c
struct { char name[16]; uint32_t size; uint32_t compressed; uint32_t offset; };
```

The exe looks a name up by binary search (`0x42BE00`) and expands compressed
entries with its LZSS decoder (`0x42A9B0`). Empty entries (size and offset 0)
exist: `WAMES.pak` has 108 slots, not all of them used.

| Archive | Contents |
|---|---|
| `WAMES.pak` | scenario text, `n2mes%03d.mes` |
| `WAEVE.pak` | event programs, `.eve` |
| `WABG` / `WAEG` / `WAHG` / `WAED` | backgrounds and event, H and ending CGs (`.grp` + `.c16` palettes) |
| `WACH` / `WACHP` | character sprites and their palettes |
| `WACA` / `WACAT` / `WAPAR` / `WADAT` | calendar, parameters and schedule data |
| `WASWP` | wipe masks |
| `WAOP` / `WATIT` / `WASTF` | opening, title, staff roll |
| `WASYS1` / `WASYS2` | system screens |
| `WAPCM` | sound effects, `n2pcm%03d.wav` |

Saves: `WAsav00..04.sav` (6,004 bytes each) and `WAsav99.sav` (19,640 bytes,
album and global record).
