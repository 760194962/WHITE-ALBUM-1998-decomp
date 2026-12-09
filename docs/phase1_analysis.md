# WHITE ALBUM (1998, PC / LVNS4) — Phase 1 技术分析与分阶段实施计划

## 1. 原始可执行文件分析（`WhiteAlb.org` vs `WhiteAlb.exe`）

| 属性 | `WhiteAlb.org`（未打补丁原版） | `WhiteAlb.exe`（`_inmm` 补丁版） |
|---|---|---|
| 文件大小 | `313,856` bytes (`0x4CA00`) | `313,856` bytes (`0x4CA00`) |
| SHA-1 | `1690172b327b7a60644fb5fcb6f51147f6294020` | `cf6f6493c4d6cff56e55a4139aae39d686bb9888` |
| MD5 | `3731794c0caf7820a0b166a1d730ab9e` | `7f9267b32bed37248ab5045c55a5c2cf` |
| 编译器 / 链接器 | MSVC 5.0 (x86 PE32, Subsystem=Windows GUI) | 同左 |
| PE 时间戳 | `0x353B92AA` (1998-04-21) | 同左 |
| ImageBase / EntryPoint | `0x00400000` / `0x004384F0` (`WinMainCRTStartup`) | 同左 |
| 字节差异 | 仅 `.idata` (`0x4B9E4..0x4BAF8`) 16 字节不同（将 `WINMM.dll` 及 `mciSendCommandA`/`aux*`/`waveOut*` 首字母改为 `_` 重定向至 `_inmm.dll`）。`.text`、`.rdata`、`.data` **完全一致**。 |

> **运行时数据加载策略**：`port/exe_data.c` 同时接受上述两个 SHA-1，在运行时从用户本地的 `WhiteAlb.org` 或 `WhiteAlb.exe` 读取 `.data` 原始映像（偏移 `0x039A00`，大小 `0x011600` 字节，映射至 VA `0x0043C000`），**绝不将任何版权数据提交到 Git 仓库**。

### PE 节表布局

| 节名 | VirtualAddress | VirtualSize | RawOffset | RawSize | 说明 |
|---|---|---|---|---|---|
| `.text` | `0x00401000` | `0x039096` (~233 KB) | `0x000400` | `0x039200` | 991 个直接调用函数（游戏逻辑 955 个 `< 0x4384F0`，MSVC CRT 36 个 `>= 0x4384F0`） |
| `.rdata` | `0x0043B000` | `0x000337` | `0x039600` | `0x000400` | CRT 运行时错误字符串 |
| `.data` | `0x0043C000` | `0x037754` (~227 KB) | `0x039A00` | `0x011600` | 初始化数据 ~71 KB + BSS ~156 KB（含 `.pak` 文件名、脚本/特效/调色板表、全局状态） |
| `.idata` | `0x00474000` | `0x000D0A` | `0x04B000` | `0x000E00` | Win32 IAT（共 125 个导入） |
| `.rsrc` | `0x00475000` | `0x000BE8` | `0x04BE00` | `0x000C00` | 图标、菜单、对话框资源 |

### Win32 IAT 导入（125 个）
- `KERNEL32.dll` (49)：文件 I/O（`OpenFile`/`_lread`/`_llseek`/`_lwrite`/`_lclose`）、内存（`GlobalAlloc`/`GlobalLock`/`GlobalUnlock`/`GlobalFree`/`GlobalReAlloc`）、同步（`CreateSemaphoreA`/`WaitForSingleObject`/`ReleaseSemaphore`）、时间（`GetTickCount`/`GetLocalTime`/`Sleep`）及 CRT 基础 API。
- `USER32.dll` (41)：窗口/消息循环、菜单、对话框（`DialogBoxParamA`）、键盘（`GetKeyboardState`）、全屏分辨率切换（`ChangeDisplaySettingsA`）、IME（`WINNLSEnableIME`）。
- `GDI32.dll` (15)：8 位调色板 DIB 渲染（`CreatePalette`/`SetPaletteEntries`/`SelectPalette`/`RealizePalette`/`AnimatePalette`/`SetDIBitsToDevice`/`StretchDIBits`）、**TrueType 字体光栅化**（`EnumFontFamiliesA`/`CreateFontA`/`GetTextMetricsA`/`GetGlyphOutlineA`）。
- `WINMM.dll` (15)：CD-DA 播放与音量控制（`mciSendCommandA` + `auxGetVolume`/`auxSetVolume`）、PCM 音效（`waveOutOpen`/`waveOutWrite`/`waveOutReset`/`waveOutSetVolume` 等）。
- `ADVAPI32.dll` (5)：注册表配置（`HKCU\SoftWare\Leaf\WhiteAlbum`，含 `font_name` 等设置）。

---

## 2. `.text` 子系统地址映射（对照 `WhiteAlb.org` 反汇编）

| 地址区间 | 子系统 / 负责模块 | 关键引用 |
|---|---|---|
| `0x00401000..0x00401A00` | Leaf Logo 启动动画、系统图/相册基础 | `leaflogo.pak`, `wasys1.pak`, `wasys2.pak` |
| `0x00404760..0x00405EF0` | 背景/CG/HCG/EDCG 加载与日历模块 | `wabg.pak`, `waeg.pak`, `wahg.pak`, `waed.pak`, `waca.pak` |
| `0x00406050..0x00407B00` | 角色立绘与调色板管理 | `wach.pak` (1860项), `wachp.pak` (60项) |
| `0x00407B00..0x004084C0` | Staff Roll 与日历过渡 | `wastf.pak`, `wacat.pak` |
| `0x004084C0..0x004089E0` | Opening 动画加载 | `waop.pak` |
| `0x004089E0..0x004116F0` | 事件脚本引擎 (`waeve.pak`) 与核心循环 | `waeve.pak` (28个 `.eve`) |
| `0x004116F0..0x00416AE0` | 系统菜单 / 存取档 UI / 鉴赏模式 | `wasys1.pak`, `wasys2.pak` |
| `0x00416AE0..0x0041CD80` | 剧本/对话 VM (`n2mes%03d.mes`) | `wames.pak` (108个 `.mes`) |
| `0x0041CD80..0x0041E480` | Opening 播放控制 | `waop.pak` |
| `0x0041E480..0x004223B0` | 画面转场 / Wipe 遮罩 (`waswp.pak`) | `waswp.pak` (120个 `.grp`) |
| `0x004223B0..0x00424B20` | 日程 / 参数 / 地图 / 日期显示 | `wapar.pak`, `wadat.pak` |
| `0x00424B20..0x004251D0` | 音效 PCM 加载 (`n2pcm%03d.wav`) | `wapcm.pak` (70个 `.wav`) |
| `0x004251D0..0x00427A60` | 存档读写 (`WAsav00..04.sav` + `WAsav99.sav`) | `WAsav%02d.sav` |
| `0x00427A60..0x00429BD0` | 标题画面与标题菜单 | `watit.pak`, `wasys1.pak` |
| `0x00429BD0..0x0042B660` | CD-DA (`cdaudio`) + PAK 二分查找与 LZSS 解压 | `0x42AEF0`, `0x42B240` |
| `0x0042B660..0x0042E880` | 字体枚举与 `GetGlyphOutlineA` 文字光栅化 | `0x42BA8B`, `0x42E114` |
| `0x0042E880..0x00431390` | 天气粒子（雪/雨/大雪）与画面特效 | `snow_wait`, `rain_wait`, `snowex_wait` |
| `0x00431390..0x00436E90` | 图像对象、DIB/调色板 (`.c16`)、WaveOut、注册表 | `0x4314D0`, `0x4347F0`, `0x434860` |
| `0x00436E90..0x004384F0` | `WinMain`、窗口过程、主入口、`cd_semaho` | `SoftWare\Leaf\WhiteAlbum` |

---

## 3. `WA*.pak` 封包与资源格式（对比 LVNS3 / ToHeart）

| 特性 | LVNS3 (ToHeart, 1997) | LVNS4 (WHITE ALBUM, 1998) |
|---|---|---|
| PAK 文件数量 | 3~4 个大 `LEAFPACK` (`LVNS3*.PAK`) | **20 个分功能 PAK**（`LEAFLOGO.pak` + 19 个 `WA*.pak`） |
| PAK 头部与加密 | `"LEAFPACK"` + 尾部 11 字节加法密钥加密目录 | **无加密！** 头部 `uint32_t count` + `count × 28` 字节按字典序排列目录（游戏用二分查找 `0x42B240`） |
| 目录条目结构 | 24 字节（8.3 文件名 + offset + len + next） | **28 字节**：`char name[16]`, `uint32_t size`, `uint32_t compressed` (0/1), `uint32_t offset` |
| 图像格式 | `.LFG` / `.LF2`（内嵌调色板） | **分离式**：`.grp`（位图，前 4 字节 `uint16 w, h`）+ `.c16`（独立调色板：`uint16 count` + `count × {idx, B, G, R}`）+ `.gad`（动画/精灵组） |
| 字体渲染 | 自定义点阵字库 `.KNJ` | **Win32 `GetGlyphOutlineA` TrueType 字体**（移植版需内建/加载日文字体或 TTF/点阵光栅化） |
| 音效格式 | `.P16`（22050Hz 原始 PCM） | 标准 `.wav`（`WAPCM.pak`，70 个 `n2pcm%03d.wav`） |
| 剧本格式 | `.SCN` / `.SDT` | `.mes`（`WAMES.pak` 108 个剧本）+ `.eve`（`WAEVE.pak` 28 个事件表） |
| 存档格式 | `LVNS3_*.SAV` | `WAsav00..04.sav` (6,004 B) + `WAsav99.sav` (19,640 B 全局/相册记录) |
| 光盘音轨 | CD-DA | CD-DA（Redump 25 轨：1 数据轨 + 24 音轨，支持 BIN+CUE 流式播放及 `music/` 回退） |

---

## 4. 分阶段实施计划（Phase 1 → Phase 6）

- **Phase 1（已完成）**：`WhiteAlb.org` PE/IAT/函数/资源逆向分析；搭建 `WHITE-ALBUM-1998-decomp` 骨架（CMake + `Makefile.switch` + GitHub Actions 三端 CI + `exe_data` SHA-1 加载 + `pak.c` + `disc.c`/`audio.c` + `debug_menu.c` 骨架）。
- **Phase 2（核心底层引擎与资源解码）**：精确反编译 `0x42AEF0..0x42B660`（PAK + LZSS 解压）、`0x4314D0..0x4350C0`（`.grp`/`.gad`/`.c16` 解码、8 位调色板与淡入淡出、矩形混合）、`0x42B660..0x42E880`（文字渲染，支持 SDL/FreeType 或 stb_truetype 加载日文字体）、`0x429BD0..0x42A500` & `0x435420..0x435B60`（CD-DA 与 WAV 音频桥接），实现 **Leaf Logo + 标题画面 + OP** 可运行。
- **Phase 3（剧本/事件 VM 与对话系统）**：逐指令对照反汇编实现 `wames.pak` (`.mes`) 与 `waeve.pak` (`.eve`) 虚拟机、逐字输出、立绘合成（`wach.pak`/`wachp.pak`）、背景/CG 加载（`wabg`/`waeg`/`wahg`/`waed`）、选项分支、快进（`Ctrl`/`L`/`R` 强制快进）。
- **Phase 4（SLG 日程/参数/日历、转场与天气特效）**：实现 `wapar.pak`/`wadat.pak`/`waca.pak`/`wacat.pak` 日历与行动选择系统、`waswp.pak` 120 种 Wipe 遮罩与所有转场、雪/雨/大雪 (`snow_wait`/`rain_wait`/`snowex_wait`) 粒子与震动特效。
- **Phase 5（存档、系统菜单、相册/音乐室、Staff Roll 与完整 Debug 菜单）**：实现 `WAsav00..04.sav` & `WAsav99.sav`（与原版 100% 二进制兼容）、CG/回想/音乐鉴赏、`wastf.pak` Staff Roll、`F9` / `ZL+ZR` 全功能 Debug 菜单（场景/剧本跳转、转场/天气测试、Staff Roll 测试）。
- **Phase 6（原版自动化同屏对照验证、三端 CI 与部署）**：隔离复制原版 `WhiteAlb.exe` 至临时目录，使用 Win32 `PrintWindow(..., 3)` 与移植版逐场景自动截图同屏比对（标题、OP、立绘、CG、对话、菜单、存档、相册、音乐室、天气），确认零崩溃与视觉一致，验证 GitHub Actions Windows/Linux/Switch 三端产物并部署至 `E:\Games\Leaf\WHITE ALBUM\_port\`。
