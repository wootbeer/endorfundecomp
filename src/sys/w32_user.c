/* w32_user.c: windows, messages, input, menus for the port's Win32 layer.
 *
 * Windows are rectangles on the one screen; the main window's client area is the screen (the
 * port's SDL window). Messages go through one queue. SDL's events become the keyboard and mouse
 * messages of the window with the focus.
 */
#include <SDL.h>

#include "w32_internal.h"
#include "exe.h"

#define MAX_CLASSES 16
#define MAX_WINDOWS 64
#define QUEUE 256

HWND w32_main_window;
int w32_desktop_w = 800, w32_desktop_h = 600;

static WNDCLASS classes[MAX_CLASSES];
static int nclasses;
static HWND windows[MAX_WINDOWS];
static HWND focus;
static MSG queue[QUEUE];
static int qhead, qtail;
static int quit_posted, quit_code;
static HWND desktop;
static int mouse_x, mouse_y;
static int cursor_count;

static LRESULT listbox_proc(HWND, UINT, WPARAM, LPARAM);

/* --- window objects ------------------------------------------------------------------------ */

static int valid(HWND h)
{
    int i;

    if (!h)
        return 0;
    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] == h)
            return 1;
    return 0;
}

void w32_window_origin(HWND hwnd, int *x, int *y)
{
    *x = *y = 0;
    while (valid(hwnd) && hwnd != w32_main_window) {
        *x += hwnd->u.win.x;
        *y += hwnd->u.win.y;
        hwnd = hwnd->u.win.parent;
    }
}

static void send_size(HWND h)
{
    w32_SendMessage(h, WM_SIZE, 0, MAKELONG(h->u.win.w, h->u.win.h));
}

static void set_geometry(HWND h, int x, int y, int w, int ht)
{
    int resized = w != h->u.win.w || ht != h->u.win.h;

    h->u.win.x = x;
    h->u.win.y = y;
    h->u.win.w = w;
    h->u.win.h = ht;
    if (h == w32_main_window) {
        w32_screen_resize(w, ht);
        h->u.win.needs_paint = 1;
    }
    w32_SendMessage(h, WM_MOVE, 0, MAKELONG(x, y));
    if (resized)
        send_size(h);
}

HWND w32_GetDesktopWindow(void)
{
    if (!desktop) {
        desktop = w32_new(OBJ_WINDOW);
        strcpy(desktop->u.win.cls, "#desktop");
        desktop->u.win.w = w32_desktop_w;
        desktop->u.win.h = w32_desktop_h;
        desktop->u.win.visible = 1;
    }
    return desktop;
}

ATOM w32_RegisterClass(const WNDCLASS *wc)
{
    if (nclasses == MAX_CLASSES)
        return 0;
    classes[nclasses++] = *wc;
    return (ATOM)(0xC000 + nclasses);
}

HWND w32_CreateWindowEx(DWORD exstyle, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w,
                        int h, HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    HWND win;
    int i, slot = -1;

    (void)exstyle;
    (void)inst;
    (void)param;
    for (i = 0; i < MAX_WINDOWS; i++)
        if (!windows[i]) {
            slot = i;
            break;
        }
    if (slot < 0)
        return NULL;
    win = w32_new(OBJ_WINDOW);
    snprintf(win->u.win.cls, sizeof win->u.win.cls, "%s", cls);
    win->u.win.style = style;
    win->u.win.parent = parent;
    win->u.win.x = x;
    win->u.win.y = y;
    win->u.win.w = w;
    win->u.win.h = h;
    win->u.win.cursel = -1;
    if (style & WS_CHILD)
        win->u.win.id = (int)(uintptr_t)menu;
    else
        win->u.win.menu = menu;
    if (!strcasecmp(cls, "listbox") || !strcasecmp(cls, "combobox"))
        win->u.win.proc = listbox_proc;
    else {
        for (i = 0; i < nclasses; i++)
            if (!strcasecmp(classes[i].lpszClassName, cls)) {
                win->u.win.proc = classes[i].lpfnWndProc;
                if (!(style & WS_CHILD) && !menu && classes[i].lpszMenuName)
                    win->u.win.menu = w32_LoadMenu(inst, classes[i].lpszMenuName);
            }
        if (!win->u.win.proc)
            win->u.win.proc = w32_DefWindowProc;
    }
    windows[slot] = win;
    if (!(style & WS_CHILD) && !w32_main_window) {
        w32_main_window = win;
        focus = win;
        w32_screen_resize(w, h);
        if (title)
            w32_SetWindowText(win, title);
    }
    if (w32_SendMessage(win, WM_CREATE, 0, 0) == -1) {
        w32_DestroyWindow(win);
        return NULL;
    }
    if (style & WS_VISIBLE)
        win->u.win.visible = 1;
    return win;
}

BOOL w32_DestroyWindow(HWND h)
{
    int i;

    if (!valid(h) || h->u.win.destroyed)
        return FALSE;
    h->u.win.destroyed = 1;
    w32_SendMessage(h, WM_DESTROY, 0, 0);
    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] == h)
            windows[i] = NULL;
    for (i = 0; i < h->u.win.nitems; i++)
        free(h->u.win.items[i].text);
    free(h->u.win.items);
    if (focus == h)
        focus = w32_main_window;
    if (h == w32_main_window)
        w32_main_window = NULL;
    free(h);
    return TRUE;
}

HWND w32_FindWindow(LPCSTR cls, LPCSTR title)
{
    int i;

    (void)title;
    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && cls && !strcasecmp(windows[i]->u.win.cls, cls))
            return windows[i];
    return NULL;
}

BOOL w32_ShowWindow(HWND h, int cmd)
{
    int was = h->u.win.visible;

    h->u.win.visible = cmd != SW_HIDE;
    if (cmd == SW_MAXIMIZE) {
        h->u.win.maximized = 1;
        set_geometry(h, 0, 0, w32_desktop_w, w32_desktop_h);
    }
    if (h == w32_main_window && !was) {
        w32_SendMessage(h, WM_ACTIVATEAPP, 1, 0);
        w32_SendMessage(h, WM_SETFOCUS, 0, 0);
    }
    h->u.win.needs_paint = 1;
    return was;
}

BOOL w32_MoveWindow(HWND h, int x, int y, int w, int ht, BOOL repaint)
{
    set_geometry(h, x, y, w, ht);
    if (repaint)
        h->u.win.needs_paint = 1;
    return TRUE;
}

BOOL w32_SetWindowPos(HWND h, HWND after, int x, int y, int w, int ht, UINT flags)
{
    (void)after;
    set_geometry(h, x, y, w, ht);
    if (flags & SWP_SHOWWINDOW)
        w32_ShowWindow(h, SW_SHOWNORMAL);
    return TRUE;
}

BOOL w32_GetClientRect(HWND h, RECT *r)
{
    if (!h)
        h = w32_GetDesktopWindow();
    r->left = r->top = 0;
    r->right = h->u.win.w;
    r->bottom = h->u.win.h;
    return TRUE;
}

BOOL w32_GetWindowRect(HWND h, RECT *r)
{
    int x = 0, y = 0;

    if (!h)
        h = w32_GetDesktopWindow();
    if (h != desktop) {
        w32_window_origin(h, &x, &y);
        if (w32_main_window) {
            x += w32_main_window->u.win.x;
            y += w32_main_window->u.win.y;
        }
    }
    r->left = x;
    r->top = y;
    r->right = x + h->u.win.w;
    r->bottom = y + h->u.win.h;
    return TRUE;
}

BOOL w32_ClientToScreen(HWND h, POINT *p)
{
    RECT r;

    w32_GetWindowRect(h, &r);
    p->x += r.left;
    p->y += r.top;
    return TRUE;
}

BOOL w32_GetWindowPlacement(HWND h, WINDOWPLACEMENT *wp)
{
    wp->flags = 0;
    wp->showCmd = h->u.win.maximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
    w32_GetWindowRect(h, &wp->rcNormalPosition);
    return TRUE;
}

LONG w32_GetWindowLong(HWND h, int what)
{
    if (what == GWL_STYLE)
        return (LONG)h->u.win.style;
    return 0;
}

HWND w32_GetParent(HWND h) { return valid(h) ? h->u.win.parent : NULL; }
HWND w32_GetFocus(void) { return focus; }
HWND w32_GetActiveWindow(void) { return w32_main_window; }
BOOL w32_IsIconic(HWND h) { (void)h; return FALSE; }
BOOL w32_SetForegroundWindow(HWND h) { (void)h; return TRUE; }

HWND w32_SetFocus(HWND h)
{
    HWND old = focus;
    focus = h;
    return old;
}

BOOL w32_SetWindowText(HWND h, LPCSTR text)
{
    extern void port_set_title(const char *);
    if (h == w32_main_window)
        port_set_title(text);
    return TRUE;
}

BOOL w32_InvalidateRect(HWND h, const RECT *r, BOOL erase)
{
    (void)r;
    (void)erase;
    if (!h)
        h = w32_main_window;
    if (valid(h))
        h->u.win.needs_paint = 1;
    return TRUE;
}

BOOL w32_UpdateWindow(HWND h)
{
    if (valid(h) && h->u.win.needs_paint) {
        h->u.win.needs_paint = 0;
        w32_SendMessage(h, WM_PAINT, 0, 0);
    }
    return TRUE;
}

HDC w32_BeginPaint(HWND h, PAINTSTRUCT *ps)
{
    memset(ps, 0, sizeof *ps);
    ps->hdc = w32_GetDC(h);
    w32_GetClientRect(h, &ps->rcPaint);
    h->u.win.needs_paint = 0;
    return ps->hdc;
}

BOOL w32_EndPaint(HWND h, const PAINTSTRUCT *ps)
{
    w32_ReleaseDC(h, ps->hdc);
    return TRUE;
}

/* --- messages ------------------------------------------------------------------------------ */

LRESULT w32_SendMessage(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (!valid(h) || !h->u.win.proc)
        return 0;
    return h->u.win.proc(h, msg, wp, lp);
}

BOOL w32_PostMessage(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int next = (qtail + 1) % QUEUE;

    if (next == qhead)
        return FALSE;
    queue[qtail].hwnd = h;
    queue[qtail].message = msg;
    queue[qtail].wParam = wp;
    queue[qtail].lParam = lp;
    queue[qtail].time = w32_timeGetTime();
    qtail = next;
    return TRUE;
}

void w32_PostQuitMessage(int code)
{
    quit_posted = 1;
    quit_code = code;
}

UINT w32_RegisterWindowMessage(LPCSTR name)
{
    static char names[32][64];
    static int n;
    int i;

    for (i = 0; i < n; i++)
        if (!strcmp(names[i], name))
            return 0xC100 + i;
    if (n == 32)
        return 0;
    snprintf(names[n], 64, "%s", name);
    return 0xC100 + n++;
}

static WPARAM vk_of(SDL_Keycode k)
{
    if (k >= 'a' && k <= 'z')
        return k - 32;
    if (k >= '0' && k <= '9')
        return k;
    switch (k) {
    case SDLK_LEFT: return VK_LEFT;
    case SDLK_RIGHT: return VK_RIGHT;
    case SDLK_UP: return VK_UP;
    case SDLK_DOWN: return VK_DOWN;
    case SDLK_RETURN: case SDLK_KP_ENTER: return VK_RETURN;
    case SDLK_ESCAPE: return VK_ESCAPE;
    case SDLK_SPACE: return VK_SPACE;
    case SDLK_BACKSPACE: return VK_BACK;
    case SDLK_TAB: return VK_TAB;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return VK_SHIFT;
    case SDLK_LCTRL: case SDLK_RCTRL: return VK_CONTROL;
    case SDLK_LALT: case SDLK_RALT: return VK_MENU;
    case SDLK_PAUSE: return VK_PAUSE;
    case SDLK_HOME: return VK_HOME;
    case SDLK_END: return VK_END;
    case SDLK_PAGEUP: return VK_PRIOR;
    case SDLK_PAGEDOWN: return VK_NEXT;
    case SDLK_INSERT: return VK_INSERT;
    case SDLK_DELETE: return VK_DELETE;
    case SDLK_KP_4: return VK_NUMPAD4;
    case SDLK_KP_6: return VK_NUMPAD6;
    case SDLK_KP_8: return VK_NUMPAD8;
    case SDLK_KP_2: return VK_NUMPAD2;
    }
    if (k >= SDLK_F1 && k <= SDLK_F12)
        return VK_F1 + (k - SDLK_F1);
    return 0;
}

static BYTE key_down[256];

short w32_GetKeyState(int vk)
{
    return (short)(vk >= 0 && vk < 256 && key_down[vk] ? 0x8000 : 0);
}

void w32_pump_events(void)
{
    SDL_Event e;
    HWND target = focus ? focus : w32_main_window;

    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            w32_PostMessage(w32_main_window, WM_CLOSE, 0, 0);
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            WPARAM vk = vk_of(e.key.keysym.sym);
            if (!vk)
                break;
            key_down[vk] = e.type == SDL_KEYDOWN;
            w32_PostMessage(target, e.type == SDL_KEYDOWN ? WM_KEYDOWN : WM_KEYUP, vk,
                            e.key.repeat ? 0x40000001 : 1);
            break;
        }
        case SDL_MOUSEMOTION:
            mouse_x = e.motion.x;
            mouse_y = e.motion.y;
            w32_PostMessage(w32_main_window, WM_MOUSEMOVE, 0, MAKELONG(mouse_x, mouse_y));
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            if (e.button.button == SDL_BUTTON_LEFT)
                w32_PostMessage(w32_main_window,
                                e.type == SDL_MOUSEBUTTONDOWN ? WM_LBUTTONDOWN : WM_LBUTTONUP, 0,
                                MAKELONG(e.button.x, e.button.y));
            break;
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                w32_SendMessage(w32_main_window, WM_KILLFOCUS, 0, 0);
            } else if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                w32_SendMessage(w32_main_window, WM_SETFOCUS, 0, 0);
            } else if (e.window.event == SDL_WINDOWEVENT_EXPOSED && w32_main_window)
                w32_main_window->u.win.needs_paint = 1;
            break;
        }
    }
}

BOOL w32_PeekMessage(MSG *m, HWND h, UINT lo, UINT hi, UINT flags)
{
    int i;

    (void)h, (void)lo, (void)hi;
    port_present();
    port_check_quit();
    w32_pump_events();
    if (qhead != qtail) {
        *m = queue[qhead];
        if (flags & PM_REMOVE)
            qhead = (qhead + 1) % QUEUE;
        return TRUE;
    }
    if (quit_posted) {
        memset(m, 0, sizeof *m);
        m->message = WM_QUIT;
        m->wParam = (WPARAM)quit_code;
        return TRUE;
    }
    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && windows[i]->u.win.needs_paint) {
            memset(m, 0, sizeof *m);
            m->hwnd = windows[i];
            m->message = WM_PAINT;
            windows[i]->u.win.needs_paint = 0;
            return TRUE;
        }
    return FALSE;
}

BOOL w32_TranslateMessage(const MSG *m) { (void)m; return FALSE; }

LRESULT w32_DispatchMessage(const MSG *m)
{
    return w32_SendMessage(m->hwnd, m->message, m->wParam, m->lParam);
}

int w32_TranslateAccelerator(HWND h, HACCEL a, MSG *m)
{
    const BYTE *e;
    int i, mods;

    if (!a || !a->u.rsrc.data || m->message != WM_KEYDOWN)
        return 0;
    mods = (key_down[VK_SHIFT] ? 0x04 : 0) | (key_down[VK_CONTROL] ? 0x08 : 0) |
           (key_down[VK_MENU] ? 0x10 : 0);
    /* ACCELTABLEENTRY: flags (FVIRTKEY 1, FSHIFT 4, FCONTROL 8, FALT 0x10, last 0x80), key, id */
    for (i = 0; (DWORD)(i + 1) * 8 <= a->u.rsrc.size; i++) {
        e = (const BYTE *)a->u.rsrc.data + i * 8;
        if ((e[0] & 1) && (e[2] | e[3] << 8) == m->wParam && (e[0] & 0x1c) == mods) {
            w32_SendMessage(h, WM_COMMAND, (WPARAM)(e[4] | e[5] << 8) | 0x10000, 0);
            return 1;
        }
        if (e[0] & 0x80)
            break;
    }
    return 0;
}

BOOL w32_IsDialogMessage(HWND h, MSG *m) { (void)h; (void)m; return FALSE; }

LRESULT w32_DefWindowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)wp;
    (void)lp;
    switch (msg) {
    case WM_CLOSE:
        w32_DestroyWindow(h);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    }
    return 0;
}

/* list boxes and combo boxes: what the game uses of them */
static LRESULT listbox_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int i;

    switch (msg) {
    case LB_ADDSTRING:
    case CB_ADDSTRING:
    case LB_INSERTSTRING:
        h->u.win.items = (ListItem *)realloc(h->u.win.items, (h->u.win.nitems + 1) * sizeof(ListItem));
        i = msg == LB_INSERTSTRING && (int)wp >= 0 && (int)wp < h->u.win.nitems ? (int)wp
                                                                              : h->u.win.nitems;
        memmove(&h->u.win.items[i + 1], &h->u.win.items[i],
                (h->u.win.nitems - i) * sizeof(ListItem));
        h->u.win.items[i].text = strdup((const char *)lp);
        h->u.win.items[i].data = 0;
        h->u.win.nitems++;
        return i;
    case LB_DIR: {
        char **names;
        int n = w32_list_dir((const char *)lp, &names);
        for (i = 0; i < n; i++) {
            listbox_proc(h, LB_ADDSTRING, 0, (LPARAM)names[i]);
            free(names[i]);
        }
        free(names);
        return h->u.win.nitems ? h->u.win.nitems - 1 : -1;
    }
    case LB_GETCOUNT:
        return h->u.win.nitems;
    case LB_GETTEXT:
    case CB_GETLBTEXT:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return -1;
        strcpy((char *)lp, h->u.win.items[wp].text);
        return (LRESULT)strlen((char *)lp);
    case LB_RESETCONTENT:
    case CB_RESETCONTENT:
        for (i = 0; i < h->u.win.nitems; i++)
            free(h->u.win.items[i].text);
        h->u.win.nitems = 0;
        h->u.win.cursel = -1;
        return 0;
    case LB_SETCURSEL:
    case CB_SETCURSEL:
        h->u.win.cursel = (int)wp < h->u.win.nitems ? (int)wp : -1;
        return h->u.win.cursel;
    case LB_GETCURSEL:
    case CB_GETCURSEL:
        return h->u.win.cursel;
    case LB_GETITEMDATA:
        return (int)wp >= 0 && (int)wp < h->u.win.nitems ? h->u.win.items[wp].data : -1;
    case LB_SETITEMDATA:
        if ((int)wp >= 0 && (int)wp < h->u.win.nitems)
            h->u.win.items[wp].data = lp;
        return 0;
    case CB_FINDSTRINGEXACT:
        for (i = 0; i < h->u.win.nitems; i++)
            if (!strcasecmp(h->u.win.items[i].text, (const char *)lp))
                return i;
        return -1;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- menus, cursors, icons, boxes ---------------------------------------------------------- */

HMENU w32_LoadMenu(HINSTANCE inst, LPCSTR name) { (void)inst; (void)name; return w32_new(OBJ_MENU); }
HMENU w32_GetMenu(HWND h) { return valid(h) ? h->u.win.menu : NULL; }
BOOL w32_DestroyMenu(HMENU m) { free(m); return TRUE; }
BOOL w32_DrawMenuBar(HWND h) { (void)h; return TRUE; }
DWORD w32_CheckMenuItem(HMENU m, UINT id, UINT flags) { (void)m, (void)id, (void)flags; return 0; }
BOOL w32_EnableMenuItem(HMENU m, UINT id, UINT flags) { (void)m, (void)id, (void)flags; return 0; }

BOOL w32_SetMenu(HWND h, HMENU m)
{
    h->u.win.menu = m;
    return TRUE;
}

HACCEL w32_LoadAccelerators(HINSTANCE inst, LPCSTR name)
{
    HACCEL a = w32_new(OBJ_ACCEL);
    uint32_t size = 0;

    (void)inst;
    a->u.rsrc.data = exe_resource(MAKEINTRESOURCE(9), name, &size);
    a->u.rsrc.size = size;
    return a;
}

HICON w32_LoadIcon(HINSTANCE inst, LPCSTR name) { (void)inst; (void)name; return w32_new(OBJ_ICON); }

HCURSOR w32_LoadCursor(HINSTANCE inst, LPCSTR name)
{
    (void)inst;
    (void)name;
    return w32_new(OBJ_CURSOR);
}

HCURSOR w32_SetCursor(HCURSOR c) { (void)c; return NULL; }

int w32_ShowCursor(BOOL show)
{
    cursor_count += show ? 1 : -1;
    SDL_ShowCursor(cursor_count >= 0 ? SDL_ENABLE : SDL_DISABLE);
    return cursor_count;
}

BOOL w32_GetCursorPos(POINT *p)
{
    RECT r;

    w32_GetWindowRect(w32_main_window, &r);
    p->x = r.left + mouse_x;
    p->y = r.top + mouse_y;
    return TRUE;
}

BOOL w32_SetCursorPos(int x, int y)
{
    extern void port_warp_mouse(int, int);
    RECT r;

    w32_GetWindowRect(w32_main_window, &r);
    mouse_x = x - r.left;
    mouse_y = y - r.top;
    port_warp_mouse(mouse_x, mouse_y);
    return TRUE;
}

int w32_MessageBox(HWND h, LPCSTR text, LPCSTR caption, UINT type)
{
    (void)h;
    (void)type;
    fprintf(stderr, "message: %s: %s\n", caption ? caption : "", text ? text : "");
    return IDOK;
}

/* The file dialogs: not yet (cancelled) */
BOOL w32_GetOpenFileName(OPENFILENAME *o) { (void)o; return FALSE; }
BOOL w32_GetSaveFileName(OPENFILENAME *o) { (void)o; return FALSE; }

/* --- dialogs: not drawn by the port yet ---------------------------------------------------- */

HWND w32_GetDlgItem(HWND dlg, int id)
{
    int i;

    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && windows[i]->u.win.parent == dlg && windows[i]->u.win.id == id)
            return windows[i];
    return NULL;
}

int w32_GetDlgCtrlID(HWND h) { return valid(h) ? h->u.win.id : 0; }

/* The port has no dialogs yet: they are logged and cancelled */
INT_PTR w32_DialogBoxParam(HINSTANCE inst, LPCSTR name, HWND parent, DLGPROC proc, LPARAM lp)
{
    (void)inst, (void)parent, (void)proc, (void)lp;
    if ((uintptr_t)name < 0x10000)
        fprintf(stderr, "dialog #%u: not in the port yet, cancelled\n", (unsigned)(uintptr_t)name);
    else
        fprintf(stderr, "dialog %s: not in the port yet, cancelled\n", name);
    return IDCANCEL;
}

BOOL w32_EndDialog(HWND h, INT_PTR r) { (void)h, (void)r; return TRUE; }

/* --- the rest of what ui.c uses ----------------------------------------------------------- */

BOOL w32_CheckDlgButton(HWND dlg, int id, UINT check)
{
    w32_SendMessage(w32_GetDlgItem(dlg, id), BM_SETCHECK, check, 0);
    return TRUE;
}

UINT w32_GetMenuState(HMENU m, UINT id, UINT flags)
{
    (void)m, (void)id, (void)flags;
    return 0;
}

int w32_GetScrollPos(HWND h, int bar) { (void)bar; return valid(h) ? h->u.win.cursel : 0; }

int w32_SetScrollPos(HWND h, int bar, int pos, BOOL redraw)
{
    int old = w32_GetScrollPos(h, bar);
    (void)redraw;
    if (valid(h))
        h->u.win.cursel = pos;
    return old;
}

BOOL w32_SetScrollRange(HWND h, int bar, int lo, int hi, BOOL redraw)
{
    (void)h, (void)bar, (void)lo, (void)hi, (void)redraw;
    return TRUE;
}

UINT w32_MapVirtualKey(UINT code, UINT type) { (void)type; return code; }

int w32_GetKeyNameText(LONG code, LPSTR buf, int n)
{
    static const struct { int vk; const char *name; } names[] = {
        {VK_LEFT, "Left"}, {VK_RIGHT, "Right"}, {VK_UP, "Up"}, {VK_DOWN, "Down"},
        {VK_NUMPAD2, "Num 2"}, {VK_NUMPAD4, "Num 4"}, {VK_NUMPAD6, "Num 6"},
        {VK_NUMPAD8, "Num 8"}, {VK_SPACE, "Space"}, {VK_RETURN, "Enter"},
        {VK_HOME, "Home"}, {VK_END, "End"}, {VK_PRIOR, "Page Up"}, {VK_NEXT, "Page Down"},
        {VK_INSERT, "Insert"}, {VK_DELETE, "Delete"}, {VK_TAB, "Tab"}};
    int vk = (int)((code >> 16) & 0xff);
    size_t i;

    if (n <= 0)
        return 0;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (names[i].vk == vk) {
            snprintf(buf, (size_t)n, "%s", names[i].name);
            return (int)strlen(buf);
        }
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) {
        snprintf(buf, (size_t)n, "%c", vk);
        return 1;
    }
    if (vk >= VK_F1 && vk < VK_F1 + 12) {
        snprintf(buf, (size_t)n, "F%d", vk - VK_F1 + 1);
        return (int)strlen(buf);
    }
    buf[0] = 0;
    return 0;
}

BOOL w32_ScreenToClient(HWND h, POINT *p)
{
    RECT r;

    w32_GetWindowRect(h, &r);
    p->x -= r.left;
    p->y -= r.top;
    return TRUE;
}

LRESULT w32_SendDlgItemMessage(HWND dlg, int id, UINT msg, WPARAM wp, LPARAM lp)
{
    return w32_SendMessage(w32_GetDlgItem(dlg, id), msg, wp, lp);
}
