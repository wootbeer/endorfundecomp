/* win32.h: the part of Win32 that Endorfun uses.
 *
 * The game calls these by their Windows names. The names are macros for w32_ functions
 * (src/sys/w32_*.c) so they never clash with a real Windows SDK, and the port runs the same
 * way on every system. Handles are opaque pointers. WPARAM, LPARAM and LRESULT are
 * pointer-sized, as on Win64, so the game's code works unchanged on 64-bit systems; structures
 * the game reads from files are declared in endorfun.h with fixed-size fields.
 */
#ifndef WIN32_H
#define WIN32_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* renamed so it does not replace SDL's WinMain, which runs the port's main */
#define WinMain game_WinMain

/* --- types --------------------------------------------------------------------------------- */

typedef int BOOL;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef unsigned int UINT;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef uintptr_t DWORD_PTR;
typedef intptr_t INT_PTR;
typedef int HFILE;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef char *HPSTR;
typedef void *LPVOID;
typedef DWORD COLORREF;

typedef struct w32_object *HANDLE;
typedef HANDLE HWND, HDC, HGLOBAL, HPALETTE, HMENU, HINSTANCE, HICON, HCURSOR, HACCEL, HRSRC,
    HGDIOBJ, HBRUSH, HFONT, HPEN, HBITMAP, HMMIO, HRGN, HMODULE;

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef INT_PTR (*DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef uintptr_t UINT_PTR;
typedef void (*TIMERPROC)(HWND, UINT, UINT_PTR, DWORD);
typedef void *FARPROC;

#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef WINAPI
#define WINAPI
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
#define FAR
#define NEAR
#define TRUE 1
#define FALSE 0
#define HFILE_ERROR (-1)
#define MAX_PATH 260

#define LOWORD(l) ((WORD)((DWORD_PTR)(l) & 0xffff))
#define HIWORD(l) ((WORD)(((DWORD_PTR)(l) >> 16) & 0xffff))
#define MAKELONG(lo, hi) ((LONG)(((WORD)(lo)) | ((DWORD)((WORD)(hi))) << 16))
#define MAKEINTRESOURCE(i) ((LPCSTR)(uintptr_t)(WORD)(i))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)((c) >> 8))
#define GetBValue(c) ((BYTE)((c) >> 16))

typedef struct { LONG x, y; } POINT;
typedef struct { LONG cx, cy; } SIZE;
typedef struct { LONG left, top, right, bottom; } RECT;

typedef struct {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG;

typedef struct {
    HDC hdc;
    BOOL fErase;
    RECT rcPaint;
    BOOL fRestore;
    BOOL fIncUpdate;
    BYTE rgbReserved[32];
} PAINTSTRUCT;

typedef struct {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
} WNDCLASS;

typedef WORD ATOM;

typedef struct {
    UINT length;
    UINT flags;
    UINT showCmd;
    POINT ptMinPosition;
    POINT ptMaxPosition;
    RECT rcNormalPosition;
} WINDOWPLACEMENT;

typedef struct {
    POINT ptReserved;
    POINT ptMaxSize;
    POINT ptMaxPosition;
    POINT ptMinTrackSize;
    POINT ptMaxTrackSize;
} MINMAXINFO;

typedef struct {
    LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
    BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet;
    BYTE lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily;
    char lfFaceName[32];
} LOGFONT;

typedef struct {
    BYTE peRed, peGreen, peBlue, peFlags;
} PALETTEENTRY;

typedef struct {
    WORD palVersion;
    WORD palNumEntries;
    PALETTEENTRY palPalEntry[1];
} LOGPALETTE;

typedef struct {
    BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved;
} RGBQUAD;

typedef struct {
    BYTE rgbtBlue, rgbtGreen, rgbtRed;
} RGBTRIPLE;

typedef struct {
    DWORD biSize;
    LONG biWidth;
    LONG biHeight;
    WORD biPlanes;
    WORD biBitCount;
    DWORD biCompression;
    DWORD biSizeImage;
    LONG biXPelsPerMeter;
    LONG biYPelsPerMeter;
    DWORD biClrUsed;
    DWORD biClrImportant;
} BITMAPINFOHEADER;

typedef struct {
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD bmiColors[1];
} BITMAPINFO;

typedef struct {
    DWORD bcSize;
    WORD bcWidth;
    WORD bcHeight;
    WORD bcPlanes;
    WORD bcBitCount;
} BITMAPCOREHEADER;

#pragma pack(push, 2)
typedef struct {
    WORD bfType;
    DWORD bfSize;
    WORD bfReserved1;
    WORD bfReserved2;
    DWORD bfOffBits;
} BITMAPFILEHEADER;
#pragma pack(pop)

typedef struct {
    LONG bmType;
    LONG bmWidth;
    LONG bmHeight;
    LONG bmWidthBytes;
    WORD bmPlanes;
    WORD bmBitsPixel;
    LPVOID bmBits;
} BITMAP;

typedef struct {
    BYTE cBytes;
    BYTE fFixedDisk;
    WORD nErrCode;
    WORD Reserved1;
    WORD Reserved2;
    char szPathName[128];
} OFSTRUCT;

typedef struct {
    DWORD lStructSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    LPCSTR lpstrFilter;
    LPSTR lpstrCustomFilter;
    DWORD nMaxCustFilter;
    DWORD nFilterIndex;
    LPSTR lpstrFile;
    DWORD nMaxFile;
    LPSTR lpstrFileTitle;
    DWORD nMaxFileTitle;
    LPCSTR lpstrInitialDir;
    LPCSTR lpstrTitle;
    DWORD Flags;
    WORD nFileOffset;
    WORD nFileExtension;
    LPCSTR lpstrDefExt;
    LPARAM lCustData;
    void *lpfnHook;
    LPCSTR lpTemplateName;
} OPENFILENAME;

/* MCI */
typedef UINT MCIDEVICEID;
typedef struct {
    DWORD_PTR dwCallback;
    MCIDEVICEID wDeviceID;
    LPCSTR lpstrDeviceType;
    LPCSTR lpstrElementName;
    LPCSTR lpstrAlias;
} MCI_OPEN_PARMS;
typedef struct {
    DWORD_PTR dwCallback;
    DWORD_PTR dwReturn;
    DWORD dwItem;
    DWORD dwTrack;
} MCI_STATUS_PARMS;
typedef struct {
    DWORD_PTR dwCallback;
    DWORD dwTimeFormat;
    DWORD dwAudio;
} MCI_SET_PARMS;
typedef struct {
    DWORD_PTR dwCallback;
    DWORD dwFrom;
    DWORD dwTo;
} MCI_PLAY_PARMS;
typedef struct {
    DWORD_PTR dwCallback;
} MCI_GENERIC_PARMS;

/* owner-drawn controls */
typedef struct {
    UINT CtlType, CtlID, itemID, itemAction, itemState;
    HWND hwndItem;
    HDC hDC;
    RECT rcItem;
    DWORD_PTR itemData;
} DRAWITEMSTRUCT;
typedef struct {
    UINT CtlType, CtlID, itemID, itemWidth, itemHeight;
    DWORD_PTR itemData;
} MEASUREITEMSTRUCT;

typedef struct {
    LPVOID lpCreateParams;
    HINSTANCE hInstance;
    HMENU hMenu;
    HWND hwndParent;
    int cy, cx, y, x;
    LONG style;
    LPCSTR lpszName;
    LPCSTR lpszClass;
    DWORD dwExStyle;
} CREATESTRUCT;

/* --- constants ----------------------------------------------------------------------------- */

#define OF_READ 0x0000
#define OF_WRITE 0x0001
#define OF_READWRITE 0x0002

#define GMEM_FIXED 0x0000
#define GMEM_MOVEABLE 0x0002
#define GMEM_ZEROINIT 0x0040
#define GMEM_SHARE 0x2000
#define GHND (GMEM_MOVEABLE | GMEM_ZEROINIT)

#define PC_RESERVED 0x01
#define PC_EXPLICIT 0x02
#define PC_NOCOLLAPSE 0x04
#define SYSPAL_STATIC 1
#define SYSPAL_NOSTATIC 2
#define DIB_RGB_COLORS 0
#define DIB_PAL_COLORS 1
#define BI_RGB 0
#define BI_RLE8 1
#define BI_RLE4 2
#define BI_BITFIELDS 3
#define SRCCOPY 0x00CC0020
#define CBM_INIT 0x04
#define LTGRAY_BRUSH 1
#define BLACK_BRUSH 4
#define WHITE_BRUSH 0
#define NULL_BRUSH 5
#ifndef SC_KEYMENU
#define SC_KEYMENU 0xF100
#define WM_NCLBUTTONDOWN 0x00A1
#define HTMENU 5
#define MF_POPUP 0x0010
#define MF_SEPARATOR 0x0800
#define MF_END 0x0080
#define MF_MENUBARBREAK 0x0020
#define WM_INITMENUPOPUP 0x0117
#define VK_F10 0x79
#endif
#ifndef WHITE_PEN
#define WHITE_PEN 6
#define BLACK_PEN 7
#define NULL_PEN 8
#define OEM_FIXED_FONT 10
#define ANSI_FIXED_FONT 11
#define ANSI_VAR_FONT 12
#define SYSTEM_FONT 13
#define DEVICE_DEFAULT_FONT 14
#define SYSTEM_FIXED_FONT 16
#define DEFAULT_GUI_FONT 17
#define PS_DASH 1
#define PS_DOT 2
#define PS_NULL 5
#define DSTINVERT 0x00550009
#define PATINVERT 0x005A0049
#define BLACKNESS 0x00000042
#define WHITENESS 0x00FF0062
#define NOTSRCCOPY 0x00330008
#define SRCINVERT 0x00660046
#define SRCAND 0x008800C6
#define SRCPAINT 0x00EE0086
#define DT_BOTTOM 0x0008
#define DT_EXPANDTABS 0x0040
#define DT_NOCLIP 0x0100
#endif
#define TRANSPARENT 1
#define OPAQUE 2
#define NUMCOLORS 24
#define SIZEPALETTE 104
#define RASTERCAPS 38
#define RC_PALETTE 0x0100
#define BITSPIXEL 12
#define PLANES 14

#define DT_TOP 0x0000
#define DT_LEFT 0x0000
#define DT_CENTER 0x0001
#define DT_RIGHT 0x0002
#define DT_VCENTER 0x0004
#define DT_WORDBREAK 0x0010
#define DT_SINGLELINE 0x0020
#define DT_NOPREFIX 0x0800
#define DT_CALCRECT 0x0400

#define MB_OK 0x0000
#define MB_OKCANCEL 0x0001
#define MB_YESNOCANCEL 0x0003
#define MB_YESNO 0x0004
#define MB_ICONHAND 0x0010
#define MB_ICONQUESTION 0x0020
#define MB_ICONEXCLAMATION 0x0030
#define MB_ICONASTERISK 0x0040
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7

#define MF_ENABLED 0x0000
#define MF_GRAYED 0x0001
#define MF_DISABLED 0x0002
#define MF_UNCHECKED 0x0000
#define MF_CHECKED 0x0008
#define MF_BYCOMMAND 0x0000
#define MF_BYPOSITION 0x0400

#define WS_OVERLAPPED 0x00000000
#define WS_POPUP 0x80000000
#define WS_CHILD 0x40000000
#define WS_VISIBLE 0x10000000
#define WS_CAPTION 0x00C00000
#define WS_SYSMENU 0x00080000
#define WS_THICKFRAME 0x00040000
#define WS_MINIMIZEBOX 0x00020000
#define WS_MAXIMIZEBOX 0x00010000
#define WS_CLIPCHILDREN 0x02000000
#define WS_CLIPSIBLINGS 0x04000000
#define WS_BORDER 0x00800000
#define WS_OVERLAPPEDWINDOW 0x00CF0000
#define CW_USEDEFAULT ((int)0x80000000)

#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_SHOWMAXIMIZED 3
#define SW_SHOW 5
#define SW_RESTORE 9

#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_NUMPAD2 0x62
#define VK_NUMPAD4 0x64
#define VK_NUMPAD6 0x66
#define VK_NUMPAD8 0x68
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_F1 0x70
#ifndef VK_F4
#define VK_F4 0x73
#endif

#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_ENABLE 0x000A
#define WM_SETTEXT 0x000C
#define WM_GETTEXT 0x000D
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUERYENDSESSION 0x0011
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_SHOWWINDOW 0x0018
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_MOUSEACTIVATE 0x0021
#define WM_GETMINMAXINFO 0x0024
#define WM_DRAWITEM 0x002B
#define WM_SETFONT 0x0030
#define WM_GETFONT 0x0031
#define WM_NCDESTROY 0x0082
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_INITDIALOG 0x0110
#define WM_COMMAND 0x0111
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_HSCROLL 0x0114
#define WM_VSCROLL 0x0115
#define WM_INITMENU 0x0116
#define WM_INITMENUPOPUP 0x0117
#define WM_MENUSELECT 0x011F
#define WM_CTLCOLORMSGBOX 0x0132
#define WM_CTLCOLOREDIT 0x0133
#define WM_CTLCOLORLISTBOX 0x0134
#define WM_CTLCOLORBTN 0x0135
#define WM_CTLCOLORDLG 0x0136
#define WM_CTLCOLORSCROLLBAR 0x0137
#define WM_CTLCOLORSTATIC 0x0138
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_MDICREATE 0x0220
#define WM_MDIDESTROY 0x0221
#define WM_MDIACTIVATE 0x0222
#define WM_PALETTEISCHANGING 0x0310
#define WM_PALETTECHANGED 0x0311
#define WM_QUERYNEWPALETTE 0x030F
#define WM_USER 0x0400

#define LB_ADDSTRING 0x0180
#define LB_INSERTSTRING 0x0181
#define LB_DELETESTRING 0x0182
#define EM_LIMITTEXT 0x00C5
#define BN_CLICKED 0
#define CBN_SELCHANGE 1
#define LB_RESETCONTENT 0x0184
#define LB_SETCURSEL 0x0186
#define LB_GETCURSEL 0x0188
#define LB_GETTEXT 0x0189
#define LB_GETCOUNT 0x018B
#define LB_DIR 0x018D
#define LB_GETITEMDATA 0x0199
#define LB_SETITEMDATA 0x019A
#define CB_GETLBTEXT 0x0148
#define CB_ADDSTRING 0x0143
#define CB_GETCURSEL 0x0147
#define CB_RESETCONTENT 0x014B
#define CB_SETCURSEL 0x014E
#define CB_FINDSTRINGEXACT 0x0158
#define BM_GETCHECK 0x00F0
#define BM_SETCHECK 0x00F1

#define IDC_ARROW MAKEINTRESOURCE(32512)
#define IDI_APPLICATION MAKEINTRESOURCE(32512)
#define IDC_WAIT MAKEINTRESOURCE(32514)

#define OFN_READONLY 0x00000001
#define OFN_OVERWRITEPROMPT 0x00000002
#define OFN_HIDEREADONLY 0x00000004
#define OFN_PATHMUSTEXIST 0x00000800
#define OFN_FILEMUSTEXIST 0x00001000

#define SND_SYNC 0x0000
#define SND_ASYNC 0x0001
#define SND_NODEFAULT 0x0002
#define SND_MEMORY 0x0004
#define SND_LOOP 0x0008
#define SND_NOSTOP 0x0010

#define MCI_OPEN 0x0803
#define MCI_CLOSE 0x0804
#define MCI_PLAY 0x0806
#define MCI_STOP 0x0808
#define MCI_SET 0x080D
#define MCI_STATUS 0x0814
#define MCI_WAIT 0x00000002
#define MCI_FROM 0x00000004
#define MCI_TO 0x00000008
#define MCI_TRACK 0x00000010
#define MCI_OPEN_SHAREABLE 0x00000100
#define MCI_OPEN_TYPE 0x00002000
#define MCI_STATUS_ITEM 0x00000100
#define MCI_SET_TIME_FORMAT 0x00000400
#define MCI_STATUS_LENGTH 1
#define MCI_STATUS_POSITION 2
#define MCI_STATUS_MEDIA_PRESENT 5
#define MCI_FORMAT_MILLISECONDS 0
#define MCI_FORMAT_TMSF 10
#define MCI_MSF_MINUTE(msf) ((BYTE)(msf))
#define MCI_MSF_SECOND(msf) ((BYTE)(((WORD)(msf)) >> 8))
#define MCI_MSF_FRAME(msf) ((BYTE)((msf) >> 16))
#define MCI_MAKE_TMSF(t, m, s, f) \
    ((DWORD)(((BYTE)(t) | ((WORD)(m) << 8)) | ((DWORD)(BYTE)(s) | ((WORD)(f) << 8)) << 16))

#define LPTR 0x0040
#define DEFAULT_PALETTE 15
#define COLORONCOLOR 3
#define HALFTONE 4
#define RT_BITMAP MAKEINTRESOURCE(2)
#define OF_CREATE 0x1000
#define NUMRESERVED 106
#define DIB_PAL_INDICES 2
#define OF_SHARE_DENY_NONE 0x0040
#define OF_EXIST 0x4000
#define CS_DBLCLKS 0x0008
#define CS_HREDRAW 0x0002
#define CS_VREDRAW 0x0001
#define MA_ACTIVATEANDEAT 2
#define MA_ACTIVATE 1
#define GWL_STYLE (-16)
#define SW_MAXIMIZE 3
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define SWP_SHOWWINDOW 0x0040
#define PM_REMOVE 0x0001

/* --- functions ----------------------------------------------------------------------------- */
/* Each is a macro for the port's w32_ function, declared below. */

#define AnimatePalette w32_AnimatePalette
#define BeginPaint w32_BeginPaint
#define CheckMenuItem w32_CheckMenuItem
#define ClientToScreen w32_ClientToScreen
#define CreateDIBitmap w32_CreateDIBitmap
#define CreatePalette w32_CreatePalette
#define CreateWindowEx w32_CreateWindowEx
#define DeleteObject w32_DeleteObject
#define DestroyWindow w32_DestroyWindow
#define DrawText w32_DrawText
#define EnableMenuItem w32_EnableMenuItem
#define EndPaint w32_EndPaint
#define FillRect w32_FillRect
#define GetClientRect w32_GetClientRect
#define GetCursorPos w32_GetCursorPos
#define GetDC w32_GetDC
#define GetDlgItem w32_GetDlgItem
#define GetDlgCtrlID w32_GetDlgCtrlID
#define DialogBoxParam w32_DialogBoxParam
#define EndDialog w32_EndDialog
#define GetDesktopWindow w32_GetDesktopWindow
#define GetDeviceCaps w32_GetDeviceCaps
#define GetDIBits w32_GetDIBits
#define GetFileAttributes w32_GetFileAttributes
#define GetKeyState w32_GetKeyState
#define GetMenu w32_GetMenu
#define GetModuleFileName w32_GetModuleFileName
#define GetObject w32_GetObject
#define GetOpenFileName w32_GetOpenFileName
#define GetPaletteEntries w32_GetPaletteEntries
#define GetPrivateProfileInt w32_GetPrivateProfileInt
#define GetPrivateProfileString w32_GetPrivateProfileString
#define GetSaveFileName w32_GetSaveFileName
#define GetStockObject w32_GetStockObject
#define GetSystemPaletteEntries w32_GetSystemPaletteEntries
#define GetTextExtentPoint32 w32_GetTextExtentPoint32
#define GetWindowRect w32_GetWindowRect
#define GetWindowsDirectory w32_GetWindowsDirectory
#define GlobalAlloc w32_GlobalAlloc
#define GlobalFree w32_GlobalFree
#define GlobalHandle w32_GlobalHandle
#define GlobalLock w32_GlobalLock
#define GlobalReAlloc w32_GlobalReAlloc
#define GlobalSize w32_GlobalSize
#define GlobalUnlock w32_GlobalUnlock
#define InvalidateRect w32_InvalidateRect
#define LoadCursor w32_LoadCursor
#define LoadString w32_LoadString
#define MessageBox w32_MessageBox
#define MoveWindow w32_MoveWindow
#define OpenFile w32_OpenFile
#define RealizePalette w32_RealizePalette
#define ReleaseDC w32_ReleaseDC
#define ResizePalette w32_ResizePalette
#define SelectObject w32_SelectObject
#define SelectPalette w32_SelectPalette
#define SendMessage w32_SendMessage
#define SetBkMode w32_SetBkMode
#define SetCursor w32_SetCursor
#define SetCursorPos w32_SetCursorPos
#define SetDIBits w32_SetDIBits
#define SetFocus w32_SetFocus
#define SetPaletteEntries w32_SetPaletteEntries
#define SetSystemPaletteUse w32_SetSystemPaletteUse
#define SetTextColor w32_SetTextColor
#define ShowCursor w32_ShowCursor
#define StretchDIBits w32_StretchDIBits
#define UnrealizeObject w32_UnrealizeObject
#define WritePrivateProfileString w32_WritePrivateProfileString
#define _lclose w32__lclose
#define _lcreat w32__lcreat
#define _llseek w32__llseek
#define _lopen w32__lopen
#define _lread w32__lread
#define _lwrite w32__lwrite
#define lstrcpy w32_lstrcpy
#define lstrlen w32_lstrlen
#define mciGetErrorString w32_mciGetErrorString
#define mciSendCommand w32_mciSendCommand
#define mmioClose w32_mmioClose
#define mmioOpen w32_mmioOpen
#define mmioRead w32_mmioRead
#define mmioSeek w32_mmioSeek
#define sndPlaySound w32_sndPlaySound
#define timeGetTime w32_timeGetTime
#define wsprintf w32_wsprintf
#define CreateCompatibleDC w32_CreateCompatibleDC
#define DeleteDC w32_DeleteDC
#define CreateBitmap w32_CreateBitmap
#define BitBlt w32_BitBlt
#define StretchBlt w32_StretchBlt
#define SetStretchBltMode w32_SetStretchBltMode
#define SetDIBitsToDevice w32_SetDIBitsToDevice
#define CreateDIBPalette w32_CreateDIBPalette
#define _hread w32__hread
#define _hwrite w32__hwrite
#define FindResource w32_FindResource
#define LoadResource w32_LoadResource
#define LockResource w32_LockResource
#define LocalAlloc w32_LocalAlloc
#define LocalFree w32_LocalFree
#define GetNearestPaletteIndex w32_GetNearestPaletteIndex
#define GetModuleHandle w32_GetModuleHandle
#define GetActiveWindow w32_GetActiveWindow
#define CreateHalftonePalette w32_CreateHalftonePalette
#define UnionRect w32_UnionRect
#define IntersectRect w32_IntersectRect
#define _itoa w32_itoa
#define IsIconic w32_IsIconic
#define SetForegroundWindow w32_SetForegroundWindow
#define GetWindowPlacement w32_GetWindowPlacement
#define PeekMessage w32_PeekMessage
#define TranslateMessage w32_TranslateMessage
#define DispatchMessage w32_DispatchMessage
#define PostQuitMessage w32_PostQuitMessage
#define FindWindow w32_FindWindow
#define RegisterWindowMessage w32_RegisterWindowMessage
#define TranslateAccelerator w32_TranslateAccelerator
#define IsDialogMessage w32_IsDialogMessage
#define LoadAccelerators w32_LoadAccelerators
#define lstrcmpi w32_lstrcmpi
#define SetMenu w32_SetMenu
#define DrawMenuBar w32_DrawMenuBar
#define DestroyMenu w32_DestroyMenu
#define LoadMenu w32_LoadMenu
#define OffsetRect w32_OffsetRect
#define SetWindowPos w32_SetWindowPos
#define GetWindowLong w32_GetWindowLong
#define GetParent w32_GetParent
#define GetFocus w32_GetFocus
#define PostMessage w32_PostMessage
#define LoadIcon w32_LoadIcon
#define RegisterClass w32_RegisterClass
#define DefWindowProc w32_DefWindowProc
#define ShowWindow w32_ShowWindow
#define UpdateWindow w32_UpdateWindow
#define SetWindowText w32_SetWindowText

BOOL w32_AnimatePalette(HPALETTE, UINT, UINT, const PALETTEENTRY *);
HDC w32_BeginPaint(HWND, PAINTSTRUCT *);
DWORD w32_CheckMenuItem(HMENU, UINT, UINT);
BOOL w32_ClientToScreen(HWND, POINT *);
HBITMAP w32_CreateDIBitmap(HDC, const BITMAPINFOHEADER *, DWORD, const void *, const BITMAPINFO *, UINT);
HPALETTE w32_CreatePalette(const LOGPALETTE *);
HWND w32_CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
BOOL w32_DeleteObject(HGDIOBJ);
BOOL w32_DestroyWindow(HWND);
int w32_DrawText(HDC, LPCSTR, int, RECT *, UINT);
BOOL w32_EnableMenuItem(HMENU, UINT, UINT);
BOOL w32_EndPaint(HWND, const PAINTSTRUCT *);
int w32_FillRect(HDC, const RECT *, HBRUSH);
BOOL w32_GetClientRect(HWND, RECT *);
BOOL w32_GetCursorPos(POINT *);
HDC w32_GetDC(HWND);
HWND w32_GetDlgItem(HWND, int);
int w32_GetDlgCtrlID(HWND);
INT_PTR w32_DialogBoxParam(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM);
BOOL w32_EndDialog(HWND, INT_PTR);
HWND w32_GetDesktopWindow(void);
int w32_GetDeviceCaps(HDC, int);
int w32_GetDIBits(HDC, HBITMAP, UINT, UINT, void *, BITMAPINFO *, UINT);
DWORD w32_GetFileAttributes(LPCSTR);
short w32_GetKeyState(int);
HMENU w32_GetMenu(HWND);
DWORD w32_GetModuleFileName(HINSTANCE, LPSTR, DWORD);
int w32_GetObject(HGDIOBJ, int, void *);
BOOL w32_GetOpenFileName(OPENFILENAME *);
UINT w32_GetPaletteEntries(HPALETTE, UINT, UINT, PALETTEENTRY *);
UINT w32_GetPrivateProfileInt(LPCSTR, LPCSTR, int, LPCSTR);
DWORD w32_GetPrivateProfileString(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR);
BOOL w32_GetSaveFileName(OPENFILENAME *);
HGDIOBJ w32_GetStockObject(int);
UINT w32_GetSystemPaletteEntries(HDC, UINT, UINT, PALETTEENTRY *);
BOOL w32_GetTextExtentPoint32(HDC, LPCSTR, int, SIZE *);
BOOL w32_GetWindowRect(HWND, RECT *);
UINT w32_GetWindowsDirectory(LPSTR, UINT);
HGLOBAL w32_GlobalAlloc(UINT, DWORD);
HGLOBAL w32_GlobalFree(HGLOBAL);
HGLOBAL w32_GlobalHandle(const void *);
void *w32_GlobalLock(HGLOBAL);
HGLOBAL w32_GlobalReAlloc(HGLOBAL, DWORD, UINT);
DWORD w32_GlobalSize(HGLOBAL);
BOOL w32_GlobalUnlock(HGLOBAL);
BOOL w32_InvalidateRect(HWND, const RECT *, BOOL);
HCURSOR w32_LoadCursor(HINSTANCE, LPCSTR);
int w32_LoadString(HINSTANCE, UINT, LPSTR, int);
int w32_MessageBox(HWND, LPCSTR, LPCSTR, UINT);
BOOL w32_MoveWindow(HWND, int, int, int, int, BOOL);
HFILE w32_OpenFile(LPCSTR, OFSTRUCT *, UINT);
UINT w32_RealizePalette(HDC);
int w32_ReleaseDC(HWND, HDC);
BOOL w32_ResizePalette(HPALETTE, UINT);
HGDIOBJ w32_SelectObject(HDC, HGDIOBJ);
HPALETTE w32_SelectPalette(HDC, HPALETTE, BOOL);
LRESULT w32_SendMessage(HWND, UINT, WPARAM, LPARAM);
int w32_SetBkMode(HDC, int);
HCURSOR w32_SetCursor(HCURSOR);
BOOL w32_SetCursorPos(int, int);
int w32_SetDIBits(HDC, HBITMAP, UINT, UINT, const void *, const BITMAPINFO *, UINT);
HWND w32_SetFocus(HWND);
UINT w32_SetPaletteEntries(HPALETTE, UINT, UINT, const PALETTEENTRY *);
UINT w32_SetSystemPaletteUse(HDC, UINT);
COLORREF w32_SetTextColor(HDC, COLORREF);
int w32_ShowCursor(BOOL);
int w32_StretchDIBits(HDC, int, int, int, int, int, int, int, int, const void *, const BITMAPINFO *, UINT, DWORD);
BOOL w32_UnrealizeObject(HGDIOBJ);
BOOL w32_WritePrivateProfileString(LPCSTR, LPCSTR, LPCSTR, LPCSTR);
int w32__lclose(HFILE);
HFILE w32__lcreat(LPCSTR, int);
LONG w32__llseek(HFILE, LONG, int);
HFILE w32__lopen(LPCSTR, int);
UINT w32__lread(HFILE, void *, UINT);
UINT w32__lwrite(HFILE, const void *, UINT);
LPSTR w32_lstrcpy(LPSTR, LPCSTR);
int w32_lstrlen(LPCSTR);
/* the C library's rand as the game's (Microsoft's: 15 bits), on every platform */
#include <stdlib.h>
#define rand w32_rand
#define srand w32_srand
int w32_rand(void);
void w32_srand(unsigned);
BOOL w32_mciGetErrorString(DWORD, LPSTR, UINT);
DWORD w32_mciSendCommand(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR);
UINT w32_mmioClose(HMMIO, UINT);
HMMIO w32_mmioOpen(LPSTR, void *, DWORD);
LONG w32_mmioRead(HMMIO, HPSTR, LONG);
LONG w32_mmioSeek(HMMIO, LONG, int);
BOOL w32_sndPlaySound(LPCSTR, UINT);
DWORD w32_timeGetTime(void);
int w32_wsprintf(LPSTR, LPCSTR, ...);
HDC w32_CreateCompatibleDC(HDC);
BOOL w32_DeleteDC(HDC);
HBITMAP w32_CreateBitmap(int, int, UINT, UINT, const void *);
BOOL w32_BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
BOOL w32_StretchBlt(HDC, int, int, int, int, HDC, int, int, int, int, DWORD);
int w32_SetStretchBltMode(HDC, int);
int w32_SetDIBitsToDevice(HDC, int, int, DWORD, DWORD, int, int, UINT, UINT, const void *, const BITMAPINFO *, UINT);
LONG w32__hread(HFILE, void *, LONG);
LONG w32__hwrite(HFILE, const void *, LONG);
HRSRC w32_FindResource(HMODULE, LPCSTR, LPCSTR);
HGLOBAL w32_LoadResource(HMODULE, HRSRC);
void *w32_LockResource(HGLOBAL);
HANDLE w32_LocalAlloc(UINT, UINT);
HANDLE w32_LocalFree(HANDLE);
UINT w32_GetNearestPaletteIndex(HPALETTE, COLORREF);
HMODULE w32_GetModuleHandle(LPCSTR);
HWND w32_GetActiveWindow(void);
HPALETTE w32_CreateHalftonePalette(HDC);
BOOL w32_UnionRect(RECT *, const RECT *, const RECT *);
BOOL w32_IntersectRect(RECT *, const RECT *, const RECT *);
char *w32_itoa(int, char *, int);
BOOL w32_IsIconic(HWND);
BOOL w32_SetForegroundWindow(HWND);
BOOL w32_GetWindowPlacement(HWND, WINDOWPLACEMENT *);
BOOL w32_PeekMessage(MSG *, HWND, UINT, UINT, UINT);
BOOL w32_TranslateMessage(const MSG *);
LRESULT w32_DispatchMessage(const MSG *);
void w32_PostQuitMessage(int);
HWND w32_FindWindow(LPCSTR, LPCSTR);
UINT w32_RegisterWindowMessage(LPCSTR);
int w32_TranslateAccelerator(HWND, HACCEL, MSG *);
BOOL w32_IsDialogMessage(HWND, MSG *);
HACCEL w32_LoadAccelerators(HINSTANCE, LPCSTR);
int w32_lstrcmpi(LPCSTR, LPCSTR);
BOOL w32_SetMenu(HWND, HMENU);
BOOL w32_DrawMenuBar(HWND);
BOOL w32_DestroyMenu(HMENU);
HMENU w32_LoadMenu(HINSTANCE, LPCSTR);
BOOL w32_OffsetRect(RECT *, int, int);
BOOL w32_SetWindowPos(HWND, HWND, int, int, int, int, UINT);
LONG w32_GetWindowLong(HWND, int);
HWND w32_GetParent(HWND);
HWND w32_GetFocus(void);
BOOL w32_PostMessage(HWND, UINT, WPARAM, LPARAM);
HICON w32_LoadIcon(HINSTANCE, LPCSTR);
ATOM w32_RegisterClass(const WNDCLASS *);
LRESULT w32_DefWindowProc(HWND, UINT, WPARAM, LPARAM);
BOOL w32_ShowWindow(HWND, int);
BOOL w32_UpdateWindow(HWND);
BOOL w32_SetWindowText(HWND, LPCSTR);

/* --- controls, dialogs, menus (ui.c and the WindowsMAKER run-time) -------------------------- */
#define WM_MEASUREITEM 0x002C
#define CB_INSERTSTRING 0x014A
#define CB_SETITEMDATA 0x0151
#define CB_GETITEMDATA 0x0150
#define CBN_SELENDOK 9
#define CBN_SELENDCANCEL 10
#define WM_HSCROLL 0x0114
#define WM_VSCROLL 0x0115
#define ODT_LISTBOX 2
#define ODT_BUTTON 4
#define ODA_DRAWENTIRE 1
#define ODS_SELECTED 0x0001
#define ODS_FOCUS 0x0010
#define COLOR_WINDOW 5
#define COLOR_BTNFACE 15
#define LBN_SELCHANGE 1
#define LBN_DBLCLK 2
#define BM_GETCHECK 0x00F0
#define BM_SETCHECK 0x00F1
#define SB_HORZ 0
#define SB_VERT 1
#define SB_CTL 2
#define SB_LINELEFT 0
#define SB_LINERIGHT 1
#define SB_PAGELEFT 2
#define SB_PAGERIGHT 3
#define SB_THUMBPOSITION 4
#define SB_THUMBTRACK 5
#define SB_ENDSCROLL 8
#define MF_BYCOMMAND 0x0000
#define MF_UNCHECKED 0x0000
#define MF_GRAYED 0x0001
#define MF_DISABLED 0x0002
#define MB_YESNO 0x0004
#define MB_ICONQUESTION 0x0020
#define MB_ICONEXCLAMATION 0x0030
#define IDYES 6
#define IDNO 7
#define HELP_CONTEXT 0x0001
#define HELP_QUIT 0x0002
#define HELP_FINDER 0x000B
#define DT_TOP 0x0000
#define DT_LEFT 0x0000
#define DT_CENTER 0x0001
#define DT_RIGHT 0x0002
#define DT_VCENTER 0x0004
#define DT_WORDBREAK 0x0010
#define DT_SINGLELINE 0x0020
#define DT_NOPREFIX 0x0800
#define DT_CALCRECT 0x0400

#define CheckDlgButton w32_CheckDlgButton
#define CreateSolidBrush w32_CreateSolidBrush
#define DrawFocusRect w32_DrawFocusRect
#define GetKeyNameText w32_GetKeyNameText
#define GetMenuState w32_GetMenuState
#define GetScrollPos w32_GetScrollPos
#define GetSysColor w32_GetSysColor
#define GetTextExtentPoint w32_GetTextExtentPoint32
#define MapVirtualKey w32_MapVirtualKey
#define ScreenToClient w32_ScreenToClient
#define SendDlgItemMessage w32_SendDlgItemMessage
#define SetScrollPos w32_SetScrollPos
#define SetScrollRange w32_SetScrollRange
#define TextOut w32_TextOut

BOOL w32_CheckDlgButton(HWND, int, UINT);
HBRUSH w32_CreateSolidBrush(COLORREF);
BOOL w32_DrawFocusRect(HDC, const RECT *);
int w32_GetKeyNameText(LONG, LPSTR, int);
UINT w32_GetMenuState(HMENU, UINT, UINT);
int w32_GetScrollPos(HWND, int);
DWORD w32_GetSysColor(int);
UINT w32_MapVirtualKey(UINT, UINT);
BOOL w32_ScreenToClient(HWND, POINT *);
LRESULT w32_SendDlgItemMessage(HWND, int, UINT, WPARAM, LPARAM);
int w32_SetScrollPos(HWND, int, int, BOOL);
BOOL w32_SetScrollRange(HWND, int, int, int, BOOL);
BOOL w32_TextOut(HDC, int, int, LPCSTR, int);


/* --- for the WindowsMAKER run-time (wm_runtime.c) ------------------------------------------- */

#define DWL_MSGRESULT 0
#define GCL_HBRBACKGROUND (-10)
#define GCL_HCURSOR (-12)
#define GWL_EXSTYLE (-20)
#define GW_HWNDNEXT 2
#define GW_CHILD 5
#define MB_SYSTEMMODAL 0x1000
#define MM_TEXT 1
#define MSGF_DIALOGBOX 0
#define MSGF_MENU 2
#define ODA_SELECT 2
#define ODS_DISABLED 0x0004
#define PATCOPY 0x00F00021
#define PS_SOLID 0
#define RC_BITBLT 1
#define RT_DIALOG MAKEINTRESOURCE(5)
#define SB_LINEUP 0
#define SB_LINEDOWN 1
#define SB_PAGEUP 2
#define SB_PAGEDOWN 3
#define SB_TOP 6
#define SB_BOTTOM 7
#define SIZE_RESTORED 0
#define SIZE_MAXIMIZED 2
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define WM_ENTERIDLE 0x0121
#define WM_MDIDESTROY 0x0221
#define WM_MDIGETACTIVE 0x0229
#define IDC_WAIT MAKEINTRESOURCE(32514)

typedef struct {
    DWORD style;
    DWORD dwExtendedStyle;
    WORD cdit;
    short x, y, cx, cy;
} DLGTEMPLATE;
typedef const DLGTEMPLATE *LPCDLGTEMPLATE;


/* --- windows, dialogs and controls drawn by the port (w32_user.c, w32_dialog.c) ----------- */

#ifndef WS_GROUP
#define WS_GROUP 0x00020000
#endif
#ifndef WS_TABSTOP
#define WS_TABSTOP 0x00010000
#endif
#ifndef WS_DLGFRAME
#define WS_DLGFRAME 0x00400000
#endif
#ifndef WS_VSCROLL
#define WS_VSCROLL 0x00200000
#endif
#ifndef WS_HSCROLL
#define WS_HSCROLL 0x00100000
#endif
#ifndef WS_DISABLED
#define WS_DISABLED 0x08000000
#endif
#ifndef WS_EX_DLGMODALFRAME
#define WS_EX_DLGMODALFRAME 0x00000001
#endif
#ifndef WS_EX_CLIENTEDGE
#define WS_EX_CLIENTEDGE 0x00000200
#endif
#ifndef DS_ABSALIGN
#define DS_ABSALIGN 0x01
#endif
#ifndef DS_SETFONT
#define DS_SETFONT 0x40
#endif
#ifndef DS_MODALFRAME
#define DS_MODALFRAME 0x80
#endif
#ifndef DS_CENTER
#define DS_CENTER 0x0800
#endif
#ifndef GWL_ID
#define GWL_ID (-12)
#endif
#ifndef GWL_USERDATA
#define GWL_USERDATA (-21)
#endif
#ifndef GCL_STYLE
#define GCL_STYLE (-26)
#endif
#ifndef GW_OWNER
#define GW_OWNER 4
#endif
#ifndef HWND_TOP
#define HWND_TOP ((HWND)0)
#endif
#ifndef HWND_TOPMOST
#define HWND_TOPMOST ((HWND)(intptr_t)-1)
#endif
#ifndef SW_SHOWNA
#define SW_SHOWNA 8
#endif
#ifndef SW_SHOWNOACTIVATE
#define SW_SHOWNOACTIVATE 4
#endif
#ifndef SWP_HIDEWINDOW
#define SWP_HIDEWINDOW 0x0080
#endif
#ifndef WM_NULL
#define WM_NULL 0x0000
#endif
#ifndef WM_GETTEXTLENGTH
#define WM_GETTEXTLENGTH 0x000E
#endif
#ifndef WM_NEXTDLGCTL
#define WM_NEXTDLGCTL 0x0028
#endif
#ifndef WM_GETDLGCODE
#define WM_GETDLGCODE 0x0087
#endif
#ifndef WM_NCPAINT
#define WM_NCPAINT 0x0085
#endif
#ifndef WM_RBUTTONDBLCLK
#define WM_RBUTTONDBLCLK 0x0206
#endif
#ifndef WM_COMPAREITEM
#define WM_COMPAREITEM 0x0039
#endif
#ifndef WM_VKEYTOITEM
#define WM_VKEYTOITEM 0x002E
#endif
#ifndef WM_CHARTOITEM
#define WM_CHARTOITEM 0x002F
#endif
#ifndef WM_QUERYDRAGICON
#define WM_QUERYDRAGICON 0x0037
#endif
#ifndef MK_LBUTTON
#define MK_LBUTTON 0x0001
#endif
#ifndef MK_RBUTTON
#define MK_RBUTTON 0x0002
#endif
#ifndef DM_GETDEFID
#define DM_GETDEFID 0x0400
#endif
#ifndef DM_SETDEFID
#define DM_SETDEFID 0x0401
#endif
#ifndef DC_HASDEFID
#define DC_HASDEFID 0x534B
#endif
#ifndef DLGC_WANTARROWS
#define DLGC_WANTARROWS 0x0001
#endif
#ifndef DLGC_WANTTAB
#define DLGC_WANTTAB 0x0002
#endif
#ifndef DLGC_WANTALLKEYS
#define DLGC_WANTALLKEYS 0x0004
#endif
#ifndef DLGC_HASSETSEL
#define DLGC_HASSETSEL 0x0008
#endif
#ifndef DLGC_DEFPUSHBUTTON
#define DLGC_DEFPUSHBUTTON 0x0010
#endif
#ifndef DLGC_UNDEFPUSHBUTTON
#define DLGC_UNDEFPUSHBUTTON 0x0020
#endif
#ifndef DLGC_RADIOBUTTON
#define DLGC_RADIOBUTTON 0x0040
#endif
#ifndef DLGC_WANTCHARS
#define DLGC_WANTCHARS 0x0080
#endif
#ifndef DLGC_STATIC
#define DLGC_STATIC 0x0100
#endif
#ifndef DLGC_BUTTON
#define DLGC_BUTTON 0x2000
#endif
#ifndef BS_PUSHBUTTON
#define BS_PUSHBUTTON 0x0
#endif
#ifndef BS_DEFPUSHBUTTON
#define BS_DEFPUSHBUTTON 0x1
#endif
#ifndef BS_CHECKBOX
#define BS_CHECKBOX 0x2
#endif
#ifndef BS_AUTOCHECKBOX
#define BS_AUTOCHECKBOX 0x3
#endif
#ifndef BS_RADIOBUTTON
#define BS_RADIOBUTTON 0x4
#endif
#ifndef BS_3STATE
#define BS_3STATE 0x5
#endif
#ifndef BS_AUTO3STATE
#define BS_AUTO3STATE 0x6
#endif
#ifndef BS_GROUPBOX
#define BS_GROUPBOX 0x7
#endif
#ifndef BS_AUTORADIOBUTTON
#define BS_AUTORADIOBUTTON 0x9
#endif
#ifndef BS_OWNERDRAW
#define BS_OWNERDRAW 0xB
#endif
#ifndef BS_LEFTTEXT
#define BS_LEFTTEXT 0x20
#endif
#ifndef BST_UNCHECKED
#define BST_UNCHECKED 0
#endif
#ifndef BST_CHECKED
#define BST_CHECKED 1
#endif
#ifndef BST_PUSHED
#define BST_PUSHED 4
#endif
#ifndef BST_FOCUS
#define BST_FOCUS 8
#endif
#ifndef BM_GETSTATE
#define BM_GETSTATE 0x00F2
#endif
#ifndef BM_SETSTATE
#define BM_SETSTATE 0x00F3
#endif
#ifndef BM_SETSTYLE
#define BM_SETSTYLE 0x00F4
#endif
#ifndef BM_CLICK
#define BM_CLICK 0x00F5
#endif
#ifndef SS_LEFT
#define SS_LEFT 0x0
#endif
#ifndef SS_CENTER
#define SS_CENTER 0x1
#endif
#ifndef SS_RIGHT
#define SS_RIGHT 0x2
#endif
#ifndef SS_ICON
#define SS_ICON 0x3
#endif
#ifndef SS_BLACKRECT
#define SS_BLACKRECT 0x4
#endif
#ifndef SS_GRAYRECT
#define SS_GRAYRECT 0x5
#endif
#ifndef SS_WHITERECT
#define SS_WHITERECT 0x6
#endif
#ifndef SS_BLACKFRAME
#define SS_BLACKFRAME 0x7
#endif
#ifndef SS_GRAYFRAME
#define SS_GRAYFRAME 0x8
#endif
#ifndef SS_WHITEFRAME
#define SS_WHITEFRAME 0x9
#endif
#ifndef SS_SIMPLE
#define SS_SIMPLE 0xB
#endif
#ifndef SS_LEFTNOWORDWRAP
#define SS_LEFTNOWORDWRAP 0xC
#endif
#ifndef SS_NOPREFIX
#define SS_NOPREFIX 0x80
#endif
#ifndef LBS_NOTIFY
#define LBS_NOTIFY 0x0001
#endif
#ifndef LBS_SORT
#define LBS_SORT 0x0002
#endif
#ifndef LBS_OWNERDRAWFIXED
#define LBS_OWNERDRAWFIXED 0x0010
#endif
#ifndef LBS_OWNERDRAWVARIABLE
#define LBS_OWNERDRAWVARIABLE 0x0020
#endif
#ifndef LBS_HASSTRINGS
#define LBS_HASSTRINGS 0x0040
#endif
#ifndef LB_GETTEXTLEN
#define LB_GETTEXTLEN 0x018A
#endif
#ifndef LB_SELECTSTRING
#define LB_SELECTSTRING 0x018C
#endif
#ifndef LB_GETTOPINDEX
#define LB_GETTOPINDEX 0x018E
#endif
#ifndef LB_FINDSTRING
#define LB_FINDSTRING 0x018F
#endif
#ifndef LB_SETTOPINDEX
#define LB_SETTOPINDEX 0x0197
#endif
#ifndef LB_SETITEMHEIGHT
#define LB_SETITEMHEIGHT 0x01A0
#endif
#ifndef LB_GETITEMHEIGHT
#define LB_GETITEMHEIGHT 0x01A1
#endif
#ifndef LB_FINDSTRINGEXACT
#define LB_FINDSTRINGEXACT 0x01A2
#endif
#ifndef LB_ERR
#define LB_ERR (-1)
#endif
#ifndef LBN_SETFOCUS
#define LBN_SETFOCUS 4
#endif
#ifndef LBN_KILLFOCUS
#define LBN_KILLFOCUS 5
#endif
#ifndef CBS_SIMPLE
#define CBS_SIMPLE 0x0001
#endif
#ifndef CBS_DROPDOWN
#define CBS_DROPDOWN 0x0002
#endif
#ifndef CBS_DROPDOWNLIST
#define CBS_DROPDOWNLIST 0x0003
#endif
#ifndef CBS_SORT
#define CBS_SORT 0x0100
#endif
#ifndef CBS_HASSTRINGS
#define CBS_HASSTRINGS 0x0200
#endif
#ifndef CB_DELETESTRING
#define CB_DELETESTRING 0x0144
#endif
#ifndef CB_GETCOUNT
#define CB_GETCOUNT 0x0146
#endif
#ifndef CB_GETLBTEXTLEN
#define CB_GETLBTEXTLEN 0x0149
#endif
#ifndef CB_FINDSTRING
#define CB_FINDSTRING 0x014C
#endif
#ifndef CB_SELECTSTRING
#define CB_SELECTSTRING 0x014D
#endif
#ifndef CB_SHOWDROPDOWN
#define CB_SHOWDROPDOWN 0x014F
#endif
#ifndef CB_GETDROPPEDSTATE
#define CB_GETDROPPEDSTATE 0x0157
#endif
#ifndef CB_ERR
#define CB_ERR (-1)
#endif
#ifndef CBN_DROPDOWN
#define CBN_DROPDOWN 7
#endif
#ifndef CBN_CLOSEUP
#define CBN_CLOSEUP 8
#endif
#ifndef ES_LEFT
#define ES_LEFT 0x0000
#endif
#ifndef ES_MULTILINE
#define ES_MULTILINE 0x0004
#endif
#ifndef ES_AUTOHSCROLL
#define ES_AUTOHSCROLL 0x0080
#endif
#ifndef EM_GETSEL
#define EM_GETSEL 0x00B0
#endif
#ifndef EM_SETSEL
#define EM_SETSEL 0x00B1
#endif
#ifndef EN_CHANGE
#define EN_CHANGE 0x0300
#endif
#ifndef SBS_HORZ
#define SBS_HORZ 0
#endif
#ifndef SBS_VERT
#define SBS_VERT 1
#endif
#ifndef SBM_SETPOS
#define SBM_SETPOS 0x00E0
#endif
#ifndef SBM_GETPOS
#define SBM_GETPOS 0x00E1
#endif
#ifndef SBM_SETRANGE
#define SBM_SETRANGE 0x00E2
#endif
#ifndef SBM_GETRANGE
#define SBM_GETRANGE 0x00E3
#endif
#ifndef SBM_SETRANGEREDRAW
#define SBM_SETRANGEREDRAW 0x00E6
#endif
#ifndef SB_LEFT
#define SB_LEFT 6
#endif
#ifndef SB_RIGHT
#define SB_RIGHT 7
#endif
#ifndef SM_CXBORDER
#define SM_CXBORDER 5
#endif
#ifndef SM_CYBORDER
#define SM_CYBORDER 6
#endif
#ifndef SM_CYCAPTION
#define SM_CYCAPTION 4
#endif
#ifndef SM_CXVSCROLL
#define SM_CXVSCROLL 2
#endif
#ifndef SM_CYHSCROLL
#define SM_CYHSCROLL 3
#endif
#ifndef SM_CYMENU
#define SM_CYMENU 15
#endif
#ifndef SM_CXDLGFRAME
#define SM_CXDLGFRAME 7
#endif
#ifndef SM_CYDLGFRAME
#define SM_CYDLGFRAME 8
#endif
#ifndef IDABORT
#define IDABORT 3
#endif
#ifndef IDRETRY
#define IDRETRY 4
#endif
#ifndef IDIGNORE
#define IDIGNORE 5
#endif
#ifndef MB_RETRYCANCEL
#define MB_RETRYCANCEL 0x5
#endif
#ifndef MB_TYPEMASK
#define MB_TYPEMASK 0xF
#endif
#ifndef COLOR_BTNSHADOW
#define COLOR_BTNSHADOW 16
#endif
#ifndef COLOR_BTNTEXT
#define COLOR_BTNTEXT 18
#endif
#ifndef COLOR_HIGHLIGHT
#define COLOR_HIGHLIGHT 13
#endif
#ifndef COLOR_HIGHLIGHTTEXT
#define COLOR_HIGHLIGHTTEXT 14
#endif
#ifndef COLOR_WINDOWTEXT
#define COLOR_WINDOWTEXT 8
#endif
#ifndef COLOR_GRAYTEXT
#define COLOR_GRAYTEXT 17
#endif
#ifndef FW_NORMAL
#define FW_NORMAL 400
#endif
#ifndef FW_BOLD
#define FW_BOLD 700
#endif
#define AdjustWindowRectEx w32_AdjustWindowRectEx
BOOL w32_AdjustWindowRectEx(RECT *, DWORD, BOOL, DWORD);
#define CreateDialogIndirectParam w32_CreateDialogIndirectParam
HWND w32_CreateDialogIndirectParam(HINSTANCE, LPCDLGTEMPLATE, HWND, DLGPROC, LPARAM);
INT_PTR w32_DialogBoxIndirectParam(HINSTANCE, LPCDLGTEMPLATE, HWND, DLGPROC, LPARAM);
#define CreateDialogParam w32_CreateDialogParam
HWND w32_CreateDialogParam(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM);
#define CreateFont w32_CreateFont
HFONT w32_CreateFont(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR);
#define CreatePatternBrush w32_CreatePatternBrush
HBRUSH w32_CreatePatternBrush(HBITMAP);
#define CreatePen w32_CreatePen
HPEN w32_CreatePen(int, int, COLORREF);
#define DefDlgProc w32_DefDlgProc
LRESULT w32_DefDlgProc(HWND, UINT, WPARAM, LPARAM);
#define DefFrameProc w32_DefFrameProc
LRESULT w32_DefFrameProc(HWND, HWND, UINT, WPARAM, LPARAM);
#define DefMDIChildProc w32_DefMDIChildProc
LRESULT w32_DefMDIChildProc(HWND, UINT, WPARAM, LPARAM);
#define DrawIcon w32_DrawIcon
BOOL w32_DrawIcon(HDC, int, int, HICON);
#define EnableWindow w32_EnableWindow
BOOL w32_EnableWindow(HWND, BOOL);
#define BringWindowToTop w32_BringWindowToTop
BOOL w32_BringWindowToTop(HWND);
#define GetBrushOrgEx w32_GetBrushOrgEx
BOOL w32_GetBrushOrgEx(HDC, POINT *);
#define GetClassLong w32_GetClassLong
DWORD w32_GetClassLong(HWND, int);
#define GetClassName w32_GetClassName
int w32_GetClassName(HWND, LPSTR, int);
#define GetDialogBaseUnits w32_GetDialogBaseUnits
LONG w32_GetDialogBaseUnits(void);
#define GetDlgItemText w32_GetDlgItemText
UINT w32_GetDlgItemText(HWND, int, LPSTR, int);
#define GetDlgItemInt w32_GetDlgItemInt
UINT w32_GetDlgItemInt(HWND, int, BOOL *, BOOL);
#define GetNextDlgTabItem w32_GetNextDlgTabItem
HWND w32_GetNextDlgTabItem(HWND, HWND, BOOL);
#define GetProp w32_GetProp
HANDLE w32_GetProp(HWND, LPCSTR);
#define GetSystemMetrics w32_GetSystemMetrics
int w32_GetSystemMetrics(int);
#define GetWindow w32_GetWindow
HWND w32_GetWindow(HWND, UINT);
#define GetWindowDC w32_GetWindowDC
HDC w32_GetWindowDC(HWND);
#define GetWindowText w32_GetWindowText
int w32_GetWindowText(HWND, LPSTR, int);
#define GetWindowTextLength w32_GetWindowTextLength
int w32_GetWindowTextLength(HWND);
#define GetMessage w32_GetMessage
BOOL w32_GetMessage(MSG *, HWND, UINT, UINT);
#define IsDlgButtonChecked w32_IsDlgButtonChecked
UINT w32_IsDlgButtonChecked(HWND, int);
#define IsWindow w32_IsWindow
BOOL w32_IsWindow(HWND);
#define IsWindowEnabled w32_IsWindowEnabled
BOOL w32_IsWindowEnabled(HWND);
#define IsWindowVisible w32_IsWindowVisible
BOOL w32_IsWindowVisible(HWND);
#define LineTo w32_LineTo
BOOL w32_LineTo(HDC, int, int);
#define LoadBitmap w32_LoadBitmap
HBITMAP w32_LoadBitmap(HINSTANCE, LPCSTR);
#define MessageBeep w32_MessageBeep
BOOL w32_MessageBeep(UINT);
#define MoveToEx w32_MoveToEx
BOOL w32_MoveToEx(HDC, int, int, POINT *);
#define MulDiv w32_MulDiv
int w32_MulDiv(int, int, int);
#define PatBlt w32_PatBlt
BOOL w32_PatBlt(HDC, int, int, int, int, DWORD);
#define Rectangle w32_Rectangle
BOOL w32_Rectangle(HDC, int, int, int, int);
#define RemoveProp w32_RemoveProp
HANDLE w32_RemoveProp(HWND, LPCSTR);
#define ScrollWindow w32_ScrollWindow
BOOL w32_ScrollWindow(HWND, int, int, const RECT *, const RECT *);
#define SetBkColor w32_SetBkColor
COLORREF w32_SetBkColor(HDC, COLORREF);
#define SetBrushOrgEx w32_SetBrushOrgEx
BOOL w32_SetBrushOrgEx(HDC, int, int, POINT *);
#define SetCapture w32_SetCapture
HWND w32_SetCapture(HWND);
#define ReleaseCapture w32_ReleaseCapture
BOOL w32_ReleaseCapture(void);
#define GetCapture w32_GetCapture
HWND w32_GetCapture(void);
#define SetDlgItemText w32_SetDlgItemText
BOOL w32_SetDlgItemText(HWND, int, LPCSTR);
#define SetDlgItemInt w32_SetDlgItemInt
BOOL w32_SetDlgItemInt(HWND, int, UINT, BOOL);
#define SetMapMode w32_SetMapMode
int w32_SetMapMode(HDC, int);
#define SetPixel w32_SetPixel
COLORREF w32_SetPixel(HDC, int, int, COLORREF);
#define SetProp w32_SetProp
BOOL w32_SetProp(HWND, LPCSTR, HANDLE);
#define SetWindowLong w32_SetWindowLong
LONG w32_SetWindowLong(HWND, int, LONG);
#define SizeofResource w32_SizeofResource
DWORD w32_SizeofResource(HMODULE, HRSRC);
#define ValidateRect w32_ValidateRect
BOOL w32_ValidateRect(HWND, const RECT *);
#define WaitMessage w32_WaitMessage
BOOL w32_WaitMessage(void);
#define WinHelp w32_WinHelp
BOOL w32_WinHelp(HWND, LPCSTR, UINT, DWORD);
#define lstrcat w32_lstrcat
LPSTR w32_lstrcat(LPSTR, LPCSTR);
#define CheckRadioButton w32_CheckRadioButton
BOOL w32_CheckRadioButton(HWND, int, int, int);
#define FrameRect w32_FrameRect
BOOL w32_FrameRect(HDC, const RECT *, HBRUSH);
#define InvertRect w32_InvertRect
BOOL w32_InvertRect(HDC, const RECT *);

#ifdef __cplusplus
}
#endif

#endif
