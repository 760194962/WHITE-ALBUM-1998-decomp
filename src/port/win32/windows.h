/* The part of Windows that the functions of decomp/ ask for, done by src/port/win32.c on SDL2.
 * Only what is used there is declared.  The names of the functions get a prefix, so that they
 * do not take the place of the real ones where the port itself runs on Windows. */
#ifndef WA_WINDOWS_H
#define WA_WINDOWS_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WINAPI
#define CALLBACK
typedef unsigned char  BYTE;
typedef uint16_t       WORD;
typedef uint32_t       DWORD, COLORREF, MMRESULT, MCIERROR, MCIDEVICEID;
typedef unsigned int   UINT;
typedef int32_t        LONG;
typedef int            BOOL, HFILE;
typedef void           VOID;
typedef uintptr_t      WPARAM, DWORD_PTR, UINT_PTR;
typedef intptr_t       LPARAM, LRESULT;
typedef char          *LPSTR;
typedef const char    *LPCSTR;
typedef void          *LPVOID;
typedef BYTE          *LPBYTE;
typedef DWORD         *LPDWORD;
typedef void *HANDLE, *HGLOBAL, *HWND, *HDC, *HMENU, *HINSTANCE, *HKEY, *HFONT, *HPALETTE, *HGDIOBJ, *HICON, *HCURSOR, *HBRUSH, *HWAVEOUT;

#ifndef NULL
#define NULL 0
#endif
#define TRUE  1
#define FALSE 0
#define LOWORD(l) ((WORD)((uintptr_t)(l) & 0xffff))
#define HIWORD(l) ((WORD)((uintptr_t)(l) >> 16 & 0xffff))
#define MAKEINTRESOURCE(i) ((LPSTR)(uintptr_t)(WORD)(i))
#define RGB(r, g, b) ((COLORREF)((BYTE)(r) | (WORD)(BYTE)(g) << 8 | (DWORD)(BYTE)(b) << 16))
#define INFINITE 0xffffffffu

typedef struct { LONG x, y; } POINT;
typedef struct { LONG left, top, right, bottom; } RECT, *LPRECT;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG;
typedef struct { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME, *LPSYSTEMTIME;
typedef struct { BYTE cBytes, fFixedDisk; WORD nErrCode, Reserved1, Reserved2; char szPathName[128]; } OFSTRUCT, *LPOFSTRUCT;
typedef struct { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore, fIncUpdate; BYTE rgbReserved[32]; } PAINTSTRUCT;
typedef struct {
    LPVOID lpCreateParams; HINSTANCE hInstance; HMENU hMenu; HWND hwndParent; int cy, cx, y, x; LONG style;
    LPCSTR lpszName, lpszClass; DWORD dwExStyle;
} CREATESTRUCT;

typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL    (CALLBACK *DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL    (CALLBACK *WNDENUMPROC)(HWND, LPARAM);
typedef struct {
    UINT cbSize, style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor;
    HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName; HICON hIconSm;
} WNDCLASSEX;

typedef struct { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY, *LPPALETTEENTRY;
typedef struct { WORD palVersion, palNumEntries; PALETTEENTRY palPalEntry[1]; } LOGPALETTE, *LPLOGPALETTE;
typedef struct { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct { DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage;
                 LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant; } BITMAPINFOHEADER;
typedef struct { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO, *LPBITMAPINFO;
typedef struct { LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight; BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet,
                 lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily; char lfFaceName[32]; } LOGFONT;
typedef struct { LOGFONT elfLogFont; BYTE elfFullName[64], elfStyle[32]; } ENUMLOGFONT;
typedef struct { LONG tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth, tmMaxCharWidth, tmWeight,
                 tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY; BYTE tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar, tmItalic,
                 tmUnderlined, tmStruckOut, tmPitchAndFamily, tmCharSet; } TEXTMETRIC;
typedef struct { TEXTMETRIC tm; DWORD ntmFlags; UINT ntmSizeEM, ntmCellHeight, ntmAvgWidth; } NEWTEXTMETRIC;
typedef int (CALLBACK *FONTENUMPROC)(ENUMLOGFONT *, NEWTEXTMETRIC *, int, LPARAM);
typedef struct { UINT gmBlackBoxX, gmBlackBoxY; POINT gmptGlyphOrigin; short gmCellIncX, gmCellIncY; } GLYPHMETRICS;
typedef struct { WORD fract; short value; } FIXED;
typedef struct { FIXED eM11, eM12, eM21, eM22; } MAT2;
typedef struct { BYTE dmDeviceName[32]; WORD dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra; DWORD dmFields; short dmSpare[13];
                 BYTE dmFormName[32]; WORD dmLogPixels; DWORD dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
                 } DEVMODE;

#define ERROR_SUCCESS 0
#define HFILE_ERROR (-1)
#define GDI_ERROR 0xffffffffu
#define GMEM_MOVEABLE 0x2
#define GMEM_ZEROINIT 0x40
#define GMEM_DDESHARE 0x2000
#define GMEM_SHARE 0x2000
#define GHND 0x42
#define OF_READ 0
#define OF_WRITE 1
#define OF_CREATE 0x1000
#define OF_EXIST 0x4000
#define HKEY_CURRENT_USER ((HKEY)(uintptr_t)0x80000001u)
#define KEY_ALL_ACCESS 0xf003f
#define REG_SZ 1
#define REG_DWORD 4
#define DIB_PAL_COLORS 1
#define BI_RGB 0
#define SRCCOPY 0xcc0020
#define COLORONCOLOR 3
#define BITSPIXEL 12
#define PC_RESERVED 1
#define FW_NORMAL 400
#define DEFAULT_CHARSET 1
#define SHIFTJIS_CHARSET 128
#define TRUETYPE_FONTTYPE 4
#define GGO_METRICS 0
#define GGO_BITMAP 1
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CYCAPTION 4
#define SM_CYMENU 15
#define SM_CXFRAME 32
#define SM_CYFRAME 33
#define CS_VREDRAW 1
#define CS_HREDRAW 2
#define CS_DBLCLKS 8
#define CS_OWNDC 0x20
#define WS_POPUP 0x80000000u
#define WS_CAPTION 0xc00000
#define WS_SYSMENU 0x80000
#define WS_MINIMIZEBOX 0x20000
#define SWP_SHOWWINDOW 0x40
#define HWND_TOPMOST ((HWND)(intptr_t)-1)
#define HWND_NOTOPMOST ((HWND)(intptr_t)-2)
#define IDC_ARROW MAKEINTRESOURCE(32512)
#define CDS_FULLSCREEN 4
#define DM_PELSWIDTH 0x80000
#define DM_PELSHEIGHT 0x100000
#define MB_OK 0
#define MB_OKCANCEL 1
#define IDOK 1
#define IDCANCEL 2
#define PM_REMOVE 1
#define MF_BYCOMMAND 0
#define MF_UNCHECKED 0
#define MF_CHECKED 8
#define LB_ADDSTRING 0x180
#define LB_SETCURSEL 0x186
#define LB_GETCURSEL 0x188
#define LBN_DBLCLK 2
#define WM_CREATE 1
#define WM_DESTROY 2
#define WM_SIZE 5
#define WM_PAINT 0xf
#define WM_CLOSE 0x10
#define WM_QUIT 0x12
#define WM_KEYDOWN 0x100
#define WM_KEYUP 0x101
#define WM_CHAR 0x102
#define WM_SYSKEYDOWN 0x104
#define WM_SYSKEYUP 0x105
#define WM_INITDIALOG 0x110
#define WM_COMMAND 0x111
#define WM_TIMER 0x113
#define WM_MOUSEMOVE 0x200
#define WM_LBUTTONDOWN 0x201
#define WM_LBUTTONUP 0x202
#define WM_RBUTTONDOWN 0x204
#define WM_RBUTTONUP 0x205
#define WM_QUERYNEWPALETTE 0x30f
#define VK_LBUTTON 1
#define VK_RBUTTON 2
#define VK_BACK 8
#define VK_RETURN 0xd
#define VK_CONTROL 0x11
#define VK_ESCAPE 0x1b
#define VK_SPACE 0x20
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_NUMPAD2 0x62
#define VK_NUMPAD4 0x64
#define VK_NUMPAD6 0x66
#define VK_NUMPAD8 0x68

/* The functions: F(result, name, arguments).  Those with an A at the end in the exe are listed without. */
#define WA_API(F) \
    F(LONG, RegOpenKeyEx, (HKEY, LPCSTR, DWORD, DWORD, HKEY *)) \
    F(LONG, RegQueryValueEx, (HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD)) \
    F(LONG, RegCreateKey, (HKEY, LPCSTR, HKEY *)) \
    F(LONG, RegSetValueEx, (HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD)) \
    F(LONG, RegCloseKey, (HKEY)) \
    F(BOOL, DeleteObject, (HGDIOBJ)) \
    F(int, SetStretchBltMode, (HDC, int)) \
    F(int, GetDeviceCaps, (HDC, int)) \
    F(int, EnumFontFamilies, (HDC, LPCSTR, FONTENUMPROC, LPARAM)) \
    F(HGDIOBJ, SelectObject, (HDC, HGDIOBJ)) \
    F(HFONT, CreateFont, (int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR)) \
    F(BOOL, GetTextMetrics, (HDC, TEXTMETRIC *)) \
    F(int, SetDIBitsToDevice, (HDC, int, int, DWORD, DWORD, int, int, UINT, UINT, const void *, const BITMAPINFO *, UINT)) \
    F(int, StretchDIBits, (HDC, int, int, int, int, int, int, int, int, const void *, const BITMAPINFO *, UINT, DWORD)) \
    F(DWORD, GetGlyphOutline, (HDC, UINT, UINT, GLYPHMETRICS *, DWORD, LPVOID, const MAT2 *)) \
    F(HPALETTE, SelectPalette, (HDC, HPALETTE, BOOL)) \
    F(BOOL, AnimatePalette, (HPALETTE, UINT, UINT, const PALETTEENTRY *)) \
    F(HPALETTE, CreatePalette, (const LOGPALETTE *)) \
    F(UINT, SetPaletteEntries, (HPALETTE, UINT, UINT, const PALETTEENTRY *)) \
    F(UINT, RealizePalette, (HDC)) \
    F(void, Sleep, (DWORD)) \
    F(void, GetLocalTime, (LPSYSTEMTIME)) \
    F(DWORD, GetTickCount, (void)) \
    F(int, lstrlen, (LPCSTR)) \
    F(HANDLE, CreateSemaphore, (LPVOID, LONG, LONG, LPCSTR)) \
    F(BOOL, ReleaseSemaphore, (HANDLE, LONG, LONG *)) \
    F(DWORD, WaitForSingleObject, (HANDLE, DWORD)) \
    F(HFILE, OpenFile, (LPCSTR, LPOFSTRUCT, UINT)) \
    F(UINT, _lread, (HFILE, LPVOID, UINT)) \
    F(UINT, _lwrite, (HFILE, LPCSTR, UINT)) \
    F(LONG, _llseek, (HFILE, LONG, int)) \
    F(HFILE, _lclose, (HFILE)) \
    F(HGLOBAL, GlobalAlloc, (UINT, DWORD)) \
    F(HGLOBAL, GlobalReAlloc, (HGLOBAL, DWORD, UINT)) \
    F(LPVOID, GlobalLock, (HGLOBAL)) \
    F(BOOL, GlobalUnlock, (HGLOBAL)) \
    F(HGLOBAL, GlobalFree, (HGLOBAL)) \
    F(LPVOID, LockResource, (HGLOBAL)) \
    F(BOOL, FreeResource, (HGLOBAL)) \
    F(BOOL, GetKeyboardState, (BYTE *)) \
    F(HWND, GetFocus, (void)) \
    F(HDC, GetDC, (HWND)) \
    F(int, ReleaseDC, (HWND, HDC)) \
    F(HDC, BeginPaint, (HWND, PAINTSTRUCT *)) \
    F(BOOL, EndPaint, (HWND, const PAINTSTRUCT *)) \
    F(BOOL, SetRect, (LPRECT, int, int, int, int)) \
    F(BOOL, InvalidateRect, (HWND, const RECT *, BOOL)) \
    F(int, DialogBoxParam, (HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM)) \
    F(BOOL, EndDialog, (HWND, int)) \
    F(LRESULT, SendDlgItemMessage, (HWND, int, UINT, WPARAM, LPARAM)) \
    F(int, MessageBox, (HWND, LPCSTR, LPCSTR, UINT)) \
    F(BOOL, PostMessage, (HWND, UINT, WPARAM, LPARAM)) \
    F(void, PostQuitMessage, (int)) \
    F(BOOL, PeekMessage, (MSG *, HWND, UINT, UINT, UINT)) \
    F(BOOL, GetMessage, (MSG *, HWND, UINT, UINT)) \
    F(BOOL, TranslateMessage, (const MSG *)) \
    F(LRESULT, DispatchMessage, (const MSG *)) \
    F(LRESULT, DefWindowProc, (HWND, UINT, WPARAM, LPARAM)) \
    F(LONG, ChangeDisplaySettings, (DEVMODE *, DWORD)) \
    F(BOOL, SetWindowPos, (HWND, HWND, int, int, int, int, UINT)) \
    F(BOOL, AdjustWindowRect, (LPRECT, DWORD, BOOL)) \
    F(BOOL, GetClientRect, (HWND, LPRECT)) \
    F(UINT, GetMenuState, (HMENU, UINT, UINT)) \
    F(BOOL, DestroyMenu, (HMENU)) \
    F(BOOL, ModifyMenu, (HMENU, UINT, UINT, UINT_PTR, LPCSTR)) \
    F(HMENU, GetMenu, (HWND)) \
    F(HMENU, LoadMenu, (HINSTANCE, LPCSTR)) \
    F(BOOL, SetMenu, (HWND, HMENU)) \
    F(HCURSOR, LoadCursor, (HINSTANCE, LPCSTR)) \
    F(HICON, LoadIcon, (HINSTANCE, LPCSTR)) \
    F(WORD, RegisterClassEx, (const WNDCLASSEX *)) \
    F(HWND, CreateWindowEx, (DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID)) \
    F(int, GetSystemMetrics, (int)) \
    F(BOOL, SetForegroundWindow, (HWND)) \
    F(BOOL, UpdateWindow, (HWND)) \
    F(BOOL, EnumWindows, (WNDENUMPROC, LPARAM)) \
    F(int, GetWindowText, (HWND, LPSTR, int)) \
    F(int, GetWindowTextLength, (HWND)) \
    F(BOOL, WINNLSEnableIME, (HWND, BOOL)) \
    F(int, ShowCursor, (BOOL)) \
    F(DWORD, GetSysColor, (int))
#define WA_API_DECLARE(result, name, args) result w32_##name args;
WA_API(WA_API_DECLARE)
void w32_exit(int code);

#define RegOpenKeyEx w32_RegOpenKeyEx
#define RegQueryValueEx w32_RegQueryValueEx
#define RegCreateKey w32_RegCreateKey
#define RegSetValueEx w32_RegSetValueEx
#define RegCloseKey w32_RegCloseKey
#define DeleteObject w32_DeleteObject
#define SetStretchBltMode w32_SetStretchBltMode
#define GetDeviceCaps w32_GetDeviceCaps
#define EnumFontFamilies w32_EnumFontFamilies
#define SelectObject w32_SelectObject
#define CreateFont w32_CreateFont
#define GetTextMetrics w32_GetTextMetrics
#define SetDIBitsToDevice w32_SetDIBitsToDevice
#define StretchDIBits w32_StretchDIBits
#define GetGlyphOutline w32_GetGlyphOutline
#define SelectPalette w32_SelectPalette
#define AnimatePalette w32_AnimatePalette
#define CreatePalette w32_CreatePalette
#define SetPaletteEntries w32_SetPaletteEntries
#define RealizePalette w32_RealizePalette
#define Sleep w32_Sleep
#define GetLocalTime w32_GetLocalTime
#define GetTickCount w32_GetTickCount
#define lstrlen w32_lstrlen
#define CreateSemaphore w32_CreateSemaphore
#define ReleaseSemaphore w32_ReleaseSemaphore
#define WaitForSingleObject w32_WaitForSingleObject
#define OpenFile w32_OpenFile
#define _lread w32__lread
#define _lwrite w32__lwrite
#define _llseek w32__llseek
#define _lclose w32__lclose
#define GlobalAlloc w32_GlobalAlloc
#define GlobalReAlloc w32_GlobalReAlloc
#define GlobalLock w32_GlobalLock
#define GlobalUnlock w32_GlobalUnlock
#define GlobalFree w32_GlobalFree
#define LockResource w32_LockResource
#define FreeResource w32_FreeResource
#define GetKeyboardState w32_GetKeyboardState
#define GetFocus w32_GetFocus
#define GetDC w32_GetDC
#define ReleaseDC w32_ReleaseDC
#define BeginPaint w32_BeginPaint
#define EndPaint w32_EndPaint
#define SetRect w32_SetRect
#define InvalidateRect w32_InvalidateRect
#define DialogBoxParam w32_DialogBoxParam
#define EndDialog w32_EndDialog
#define SendDlgItemMessage w32_SendDlgItemMessage
#define MessageBox w32_MessageBox
#define PostMessage w32_PostMessage
#define PostMessageA w32_PostMessage
#define PostQuitMessage w32_PostQuitMessage
#define PeekMessage w32_PeekMessage
#define GetMessage w32_GetMessage
#define TranslateMessage w32_TranslateMessage
#define DispatchMessage w32_DispatchMessage
#define DefWindowProc w32_DefWindowProc
#define ChangeDisplaySettings w32_ChangeDisplaySettings
#define SetWindowPos w32_SetWindowPos
#define AdjustWindowRect w32_AdjustWindowRect
#define GetClientRect w32_GetClientRect
#define GetMenuState w32_GetMenuState
#define DestroyMenu w32_DestroyMenu
#define ModifyMenu w32_ModifyMenu
#define GetMenu w32_GetMenu
#define LoadMenu w32_LoadMenu
#define SetMenu w32_SetMenu
#define LoadCursor w32_LoadCursor
#define LoadIcon w32_LoadIcon
#define RegisterClassEx w32_RegisterClassEx
#define CreateWindowEx w32_CreateWindowEx
#define GetSystemMetrics w32_GetSystemMetrics
#define SetForegroundWindow w32_SetForegroundWindow
#define UpdateWindow w32_UpdateWindow
#define EnumWindows w32_EnumWindows
#define GetWindowText w32_GetWindowText
#define GetWindowTextLength w32_GetWindowTextLength
#define WINNLSEnableIME w32_WINNLSEnableIME
#define ShowCursor w32_ShowCursor
#define GetSysColor w32_GetSysColor
#define exit w32_exit
#define CreateWindow(c, t, s, x, y, w, h, p, m, i, l) CreateWindowEx(0, c, t, s, x, y, w, h, p, m, i, l)

/* the debug menu starts over (debug.c, main_run in decomp/main.c) */
#include <setjmp.h>
extern jmp_buf w32_restart;
void dbg_state(void *game);

#endif
