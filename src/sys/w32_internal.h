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
    OBJ_CURSOR, OBJ_ICON, OBJ_FONT, OBJ_RSRC, OBJ_INSTANCE, OBJ_MMIO
};

typedef struct ListItem {
    char *text;
    LPARAM data;
} ListItem;

struct w32_object {
    int type;
    union {
        struct {
            char cls[32];
            WNDPROC proc;
            DWORD style;
            struct w32_object *parent;
            int x, y, w, h;          /* x, y: in the parent's client area (the screen's) */
            int visible, needs_paint, maximized, destroyed;
            HMENU menu;
            int id;
            ListItem *items;         /* list and combo boxes */
            int nitems, cursel;
        } win;
        struct {
            struct w32_object *hwnd; /* NULL: the screen */
            struct w32_object *palette;
            struct w32_object *bitmap; /* memory DCs */
            COLORREF text;
            int bkmode;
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
        } brush;
        struct {
            const void *data;
            DWORD size;
        } rsrc;
        struct {
            FILE *f;
        } mmio;
    } u;
};

HANDLE w32_new(int type);

/* the screen: 8-bit pixels and the hardware palette (w32_gdi.c) */
extern int w32_screen_w, w32_screen_h;
extern BYTE *w32_screen;
extern PALETTEENTRY w32_syspal[256];
extern int w32_screen_dirty;
void w32_screen_resize(int w, int h);
void w32_window_origin(HWND hwnd, int *x, int *y);
BYTE w32_nearest(COLORREF c);

/* the main window, the desktop (w32_user.c) */
extern HWND w32_main_window;
extern int w32_desktop_w, w32_desktop_h;
void w32_pump_events(void);

/* files (w32_kernel.c) */
const char *w32_path(const char *winpath, int for_write);
void w32_set_dirs(const char *game_dir, const char *user_dir);
int w32_list_dir(const char *winpattern, char ***names);

/* the port's frontend (port_main.c) */
void port_present(void);
void port_check_quit(void);

#endif
