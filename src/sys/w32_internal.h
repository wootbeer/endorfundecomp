/* w32_internal.h: what the port's Win32 files share */
#ifndef W32_INTERNAL_H
#define W32_INTERNAL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "win32.h"

#ifdef _MSC_VER
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define strdup _strdup
#else
#include <strings.h>
#endif

enum {
    OBJ_WINDOW = 1, OBJ_DC, OBJ_PALETTE, OBJ_BITMAP, OBJ_BRUSH, OBJ_MENU, OBJ_ACCEL,
    OBJ_CURSOR, OBJ_ICON, OBJ_FONT, OBJ_RSRC, OBJ_INSTANCE, OBJ_MMIO, OBJ_PEN
};

typedef struct ListItem {
    char *text;
    LPARAM data;
} ListItem;

typedef struct MenuItem {
    UINT flags;              /* MF_POPUP, MF_CHECKED, MF_GRAYED, MF_SEPARATOR... */
    UINT id;
    char *text;
    struct w32_object *sub;  /* MF_POPUP */
} MenuItem;

typedef struct Prop {
    char name[24];
    HANDLE value;
} Prop;

#define MAX_PROPS 8

struct w32_object {
    int type;
    union {
        struct {
            char cls[32];
            WNDPROC proc;
            DLGPROC dlgproc;         /* dialogs: the program's dialog procedure */
            DWORD style, exstyle;
            UINT cls_style;
            HBRUSH background;       /* the class's */
            struct w32_object *parent; /* child windows: the parent; pop-ups: the owner */
            int x, y, w, h;          /* the window rectangle: in the parent's client area
                                      * (children) or on the screen (the others) */
            int visible, needs_paint, needs_erase, maximized, destroyed, disabled;
            unsigned seq;            /* creation order: siblings' z-order */
            HMENU menu;
            int id;
            char *text;
            HFONT font;
            Prop props[MAX_PROPS];
            LRESULT msgresult;       /* DWL_MSGRESULT */
            LONG user;               /* GWL_USERDATA */
            int ended;               /* dialogs: EndDialog was called */
            INT_PTR result;
            /* controls */
            ListItem *items;         /* list and combo boxes */
            int nitems, cursel, top, item_h;
            int check, pushed, dropped;
            int smin, smax, spos;    /* scroll bars */
            struct w32_object *list; /* combo boxes: the dropped list */
        } win;
        struct {
            struct w32_object *hwnd; /* NULL: the screen */
            struct w32_object *palette;
            struct w32_object *bitmap; /* memory DCs */
            struct w32_object *brush, *pen, *font;
            COLORREF text, bk;
            int bkmode;
            int x, y;                /* MoveToEx */
            int whole;               /* GetWindowDC: the non-client area too */
        } dc;
        struct {
            int count;
            PALETTEENTRY entry[256];
        } pal;
        struct {
            int width, height, bpp;
            BYTE *bits;
        } bmp;
        struct {
            COLORREF colour;
            int null;
            struct w32_object *pattern;
        } brush;
        struct {
            COLORREF colour;
            int style, width;
        } pen;
        struct {
            int height, weight;
        } font;
        struct {
            const void *data;
            DWORD size;
        } rsrc;
        struct {
            FILE *f;
        } mmio;
        struct {
            struct MenuItem *items;
            int n;
        } menu;
    } u;
};

HANDLE w32_new(int type);

/* the Windows 95 colours of dialogs and menus */
#define FACE RGB(192, 192, 192)
#define SHADOW RGB(128, 128, 128)
#define HILITE RGB(255, 255, 255)
#define DARK RGB(0, 0, 0)
#define SELECTED RGB(0, 0, 128)

/* the screen: 8-bit pixels and the hardware palette (w32_gdi.c) */
extern int w32_screen_w, w32_screen_h;
extern BYTE *w32_screen;
extern PALETTEENTRY w32_syspal[256];
extern int w32_screen_dirty;
void w32_screen_resize(int w, int h);
BYTE w32_nearest(COLORREF c);
/* text in the port's font (w32_gdi.c) */
int w32_text_width(HDC dc, const char *text, int n);
int w32_line_height(HDC dc);
void w32_fill(HDC dc, const RECT *r, COLORREF c);
void w32_frame3d(HDC dc, const RECT *r, int sunken);
int w32_is_stock(HGDIOBJ o);
HDC w32_new_dc(HWND hwnd);
extern const unsigned char w32_font8x8[95][8]; /* font8x8.c */

/* the main window, the desktop (w32_user.c) */
extern HWND w32_main_window;
extern int w32_desktop_w, w32_desktop_h;
void w32_pump_events(void);
void w32_post_key(WPARAM vk, int down);  /* a key, as from the keyboard (--press, gamepads) */
void w32_post_click(int x, int y, int right); /* a click (--click) */
void port_resize(int w, int h);           /* the main window's new size (port_main.c) */
void port_toggle_fullscreen(void);    /* F11, Alt+Enter (port_main.c) */
void port_window_resized(int w, int h);  /* the SDL window was resized to w x h pixels */
void w32_post_move(int x, int y);         /* the pointer moved (--move) */
void w32_post_char(int c);               /* a typed character (--type) */
/* which window each screen pixel shows (slot + 1; 0: none), for clipping DCs */
const BYTE *w32_owner_map(void);
int w32_slot(HWND hwnd);
void w32_dc_slots(HDC dc, BYTE allowed[256]);
void w32_client_rect_screen(HWND h, RECT *r);  /* the client area in screen-buffer pixels */
void w32_window_rect_buffer(HWND h, RECT *r);  /* the window in screen-buffer pixels */
void w32_nc_insets(HWND h, RECT *in);
void w32_about_port(HWND owner);   /* Help > About Endorfun Port... */
void w32_close_droplists(HWND clicked);
HWND w32_create_control(HWND dlg, const char *cls, const char *text, DWORD style, int x, int y,
                        int w, int h, int id);
LRESULT w32_control_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
int w32_is_control_class(const char *cls);
LRESULT w32_dialog_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
HWND w32_next_window(HWND after);  /* every window, in creation order */
void w32_paint_nc(HWND h);
int w32_is_descendant(HWND h, HWND of);

/* menus (w32_menu.c) */
int w32_menu_bar_height(HWND h);
void w32_menu_paint_bar(HWND h, HDC dc, int x, int y, int w);
LRESULT w32_menu_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
int w32_menu_bar_hit(HWND h, int sx, int sy);  /* screen coordinates: the bar item, or -1 */
void w32_menu_track(HWND owner, int item, int keyboard, int ch);
int w32_menu_tracking(void);
/* a dialog, message box or menu is open: the mouse is given back while it is */
void w32_modal_enter(void);
void w32_modal_leave(void);

/* files (w32_kernel.c) */
const char *w32_path(const char *winpath, int for_write);
void w32_set_dirs(const char *game_dir, const char *user_dir);
int w32_list_dir(const char *winpattern, char ***names);

/* the port's frontend (port_main.c) */
void port_present(void);
void port_check_quit(void);
void port_set_title(const char *t);
void port_warp_mouse(int x, int y);

#endif
