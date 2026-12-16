/* w32_user.c: windows, messages and input for the port's Win32 layer.
 *
 * The screen buffer (w32_gdi.c) is the main window, its menu bar included; the port shows it in
 * its SDL window. Other top-level windows (the pop-ups and dialogs) lie over it in z-order,
 * child windows over their parents. Which window shows at each pixel is kept in an owner map:
 * drawing through a window's DC only reaches its own pixels (and its children's, unless it has
 * WS_CLIPCHILDREN), and the mouse goes to the window under it. Messages go through one queue;
 * SDL's events become the keyboard messages of the window with the focus and the mouse messages
 * of the window under the pointer. Dialogs and their controls are in w32_dialog.c.
 */
#include <SDL.h>

#include "w32_internal.h"
#include "exe.h"

#define MAX_CLASSES 16
#define MAX_WINDOWS 128
#define QUEUE 512

HWND w32_main_window;
int w32_desktop_w = 800, w32_desktop_h = 600;

static WNDCLASS classes[MAX_CLASSES];
static int nclasses;
static HWND windows[MAX_WINDOWS];
static HWND top_order[MAX_WINDOWS];  /* the top-level windows, bottom first */
static int ntop;
static unsigned next_seq;
static HWND focus;
static MSG queue[QUEUE];
static int qhead, qtail;
static int quit_posted, quit_code;
static HWND desktop;
static int mouse_x, mouse_y;
static int relative_mouse;      /* see w32_ShowCursor */
static int steering;            /* the game hides the cursor: it steers with the mouse */
static int cursor_count;
static BYTE *owner;
static int owner_w, owner_h, owner_dirty = 1;
static HWND last_click_hwnd;
static Uint32 last_click_time;
static int last_click_x, last_click_y;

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

int w32_slot(HWND h)
{
    int i;

    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && windows[i] == h)
            return i + 1;
    return 0;
}

HWND w32_next_window(HWND after)
{
    int i = after ? w32_slot(after) : 0;

    for (; i < MAX_WINDOWS; i++)
        if (windows[i])
            return windows[i];
    return NULL;
}

static int is_child(HWND h) { return (h->u.win.style & WS_CHILD) != 0; }

int w32_is_descendant(HWND h, HWND of)
{
    while (valid(h) && is_child(h)) {
        h = h->u.win.parent;
        if (h == of)
            return 1;
    }
    return 0;
}

static HWND top_level(HWND h)
{
    while (valid(h) && is_child(h) && h->u.win.parent)
        h = h->u.win.parent;
    return h;
}

/* the frame and caption around the client area */
void w32_nc_insets(HWND h, RECT *in)
{
    DWORD s = h->u.win.style;
    int b = 0;

    memset(in, 0, sizeof *in);
    if (h == w32_main_window) {
        in->top = w32_menu_bar_height(h);
        return;
    }
    if (s & WS_CHILD) {
        if (s & WS_BORDER)
            b = 1;
        else if (h->u.win.exstyle & WS_EX_CLIENTEDGE)
            b = 2;
    } else if (s & WS_THICKFRAME)
        b = 4;
    else if ((s & WS_DLGFRAME) || (h->u.win.exstyle & WS_EX_DLGMODALFRAME))
        b = 3;
    else if (s & WS_BORDER)
        b = 1;
    in->left = in->top = in->right = in->bottom = b;
    if (!(s & WS_CHILD) && (s & WS_CAPTION) == WS_CAPTION)
        in->top += 18;
    in->top += w32_menu_bar_height(h);
}

void w32_window_rect_buffer(HWND h, RECT *r)
{
    int x = 0, y = 0;

    if (!valid(h)) {
        r->left = r->top = 0;
        r->right = w32_screen_w;
        r->bottom = w32_screen_h;
        return;
    }
    if (is_child(h) && valid(h->u.win.parent)) {
        RECT p;
        w32_client_rect_screen(h->u.win.parent, &p);
        x = p.left + h->u.win.x;
        y = p.top + h->u.win.y;
    } else if (h != w32_main_window && w32_main_window) {
        x = h->u.win.x - w32_main_window->u.win.x;
        y = h->u.win.y - w32_main_window->u.win.y;
    }
    r->left = x;
    r->top = y;
    r->right = x + h->u.win.w;
    r->bottom = y + h->u.win.h;
}

void w32_client_rect_screen(HWND h, RECT *r)
{
    RECT in;

    w32_window_rect_buffer(h, r);
    if (!valid(h))
        return;
    w32_nc_insets(h, &in);
    r->left += in.left;
    r->top += in.top;
    r->right -= in.right;
    r->bottom -= in.bottom;
    if (r->right < r->left)
        r->right = r->left;
    if (r->bottom < r->top)
        r->bottom = r->top;
}

void w32_window_origin(HWND hwnd, int *x, int *y)
{
    RECT r;

    w32_client_rect_screen(hwnd, &r);
    *x = r.left;
    *y = r.top;
}

static void layout_changed(void) { owner_dirty = 1; }

/* everything is drawn again when a window goes away or moves */
static void repaint_all(void)
{
    int i;

    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && windows[i]->u.win.visible) {
            windows[i]->u.win.needs_paint = 1;
            windows[i]->u.win.needs_erase = 1;
        }
    layout_changed();
}

static void children_need_paint(HWND h)
{
    int i;

    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && is_child(windows[i]) && windows[i]->u.win.parent == h &&
            windows[i]->u.win.visible) {
            windows[i]->u.win.needs_paint = 1;
            windows[i]->u.win.needs_erase = 1;
            children_need_paint(windows[i]);
        }
}

/* the children of h in z-order (bottom first) */
static int children_of(HWND h, HWND *out)
{
    int i, j, n = 0;

    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && is_child(windows[i]) && windows[i]->u.win.parent == h) {
            for (j = n; j > 0 && out[j - 1]->u.win.seq > windows[i]->u.win.seq; j--)
                out[j] = out[j - 1];
            out[j] = windows[i];
            n++;
        }
    return n;
}

static void map_window(HWND h, const RECT *clip)
{
    RECT r, c;
    HWND kids[MAX_WINDOWS];
    int y, n, i;
    BYTE s;

    if (!h->u.win.visible || h->u.win.destroyed)
        return;
    w32_window_rect_buffer(h, &r);
    if (!w32_IntersectRect(&r, &r, clip))
        return;
    s = (BYTE)w32_slot(h);
    for (y = r.top; y < r.bottom; y++)
        memset(owner + (size_t)y * owner_w + r.left, s, (size_t)(r.right - r.left));
    w32_client_rect_screen(h, &c);
    if (!w32_IntersectRect(&c, &c, &r))
        return;
    n = children_of(h, kids);
    for (i = 0; i < n; i++)
        map_window(kids[i], &c);
}

const BYTE *w32_owner_map(void)
{
    RECT all;
    int i;

    if (owner_w != w32_screen_w || owner_h != w32_screen_h) {
        free(owner);
        owner_w = w32_screen_w;
        owner_h = w32_screen_h;
        owner = (BYTE *)calloc((size_t)owner_w * owner_h + 1, 1);
        owner_dirty = 1;
    }
    if (!owner_dirty)
        return owner;
    owner_dirty = 0;
    memset(owner, 0, (size_t)owner_w * owner_h);
    all.left = all.top = 0;
    all.right = owner_w;
    all.bottom = owner_h;
    for (i = 0; i < ntop; i++)
        map_window(top_order[i], &all);
    return owner;
}

static void allow_tree(HWND h, BYTE allowed[256])
{
    int i;

    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && is_child(windows[i]) && windows[i]->u.win.parent == h) {
            allowed[i + 1] = 1;
            allow_tree(windows[i], allowed);
        }
}

/* the owner-map values a DC may draw on */
void w32_dc_slots(HDC dc, BYTE allowed[256])
{
    HWND h = dc->u.dc.hwnd;
    int s;

    memset(allowed, 0, 256);
    if (!h) {
        memset(allowed, 1, 256);
        return;
    }
    s = w32_slot(h);
    if (!s)
        return;
    allowed[s] = 1;
    if (!(h->u.win.style & WS_CLIPCHILDREN))
        allow_tree(h, allowed);
}

static HWND window_at(int x, int y)
{
    const BYTE *m = w32_owner_map();
    int s;

    if (x < 0 || y < 0 || x >= owner_w || y >= owner_h)
        return NULL;
    s = m[(size_t)y * owner_w + x];
    return s ? windows[s - 1] : NULL;
}

static void send_size(HWND h)
{
    RECT r;

    w32_GetClientRect(h, &r);
    w32_SendMessage(h, WM_SIZE, h->u.win.maximized ? SIZE_MAXIMIZED : SIZE_RESTORED,
                    MAKELONG(r.right, r.bottom));
}

static void set_geometry(HWND h, int x, int y, int w, int ht)
{
    int resized = w != h->u.win.w || ht != h->u.win.h;
    int moved = x != h->u.win.x || y != h->u.win.y;

    if (w < 0)
        w = 0;
    if (ht < 0)
        ht = 0;
    h->u.win.x = x;
    h->u.win.y = y;
    h->u.win.w = w;
    h->u.win.h = ht;
    if (h == w32_main_window)
        w32_screen_resize(w, ht);
    if (moved || resized) {
        repaint_all();
        if (moved) {
            POINT p;
            p.x = p.y = 0;
            if (is_child(h)) {
                RECT in;
                w32_nc_insets(h, &in);
                p.x = x + in.left;
                p.y = y + in.top;
            } else
                w32_ClientToScreen(h, &p);
            w32_SendMessage(h, WM_MOVE, 0, MAKELONG(p.x, p.y));
        }
        if (resized)
            send_size(h);
    }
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

static void raise_top(HWND h)
{
    int i;

    if (is_child(h))
        return;
    for (i = 0; i < ntop; i++)
        if (top_order[i] == h) {
            memmove(top_order + i, top_order + i + 1, (ntop - i - 1) * sizeof(HWND));
            ntop--;
            break;
        }
    if (h == w32_main_window) { /* the main window stays at the bottom */
        memmove(top_order + 1, top_order, ntop * sizeof(HWND));
        top_order[0] = h;
    } else
        top_order[ntop] = h;
    ntop++;
    layout_changed();
}

HWND w32_CreateWindowEx(DWORD exstyle, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w,
                        int h, HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    HWND win;
    CREATESTRUCT cs;
    int i, slot = -1;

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
    win->u.win.exstyle = exstyle;
    win->u.win.parent = valid(parent) ? parent : NULL;
    if (x == CW_USEDEFAULT)
        x = 0, y = 0;
    if (w == CW_USEDEFAULT)
        w = w32_desktop_w, h = w32_desktop_h;
    win->u.win.x = x;
    win->u.win.y = y;
    win->u.win.w = w;
    win->u.win.h = h;
    win->u.win.cursel = -1;
    win->u.win.seq = next_seq++;
    win->u.win.text = strdup(title ? title : "");
    if (style & WS_CHILD)
        win->u.win.id = (int)(uintptr_t)menu;
    else
        win->u.win.menu = menu;
    if (w32_is_control_class(cls))
        win->u.win.proc = w32_control_proc;
    else if (!strcmp(cls, "#32770"))
        win->u.win.proc = w32_dialog_wndproc;
    else {
        for (i = 0; i < nclasses; i++)
            if (!strcasecmp(classes[i].lpszClassName, cls)) {
                win->u.win.proc = classes[i].lpfnWndProc;
                win->u.win.cls_style = classes[i].style;
                win->u.win.background = classes[i].hbrBackground;
                if (!(style & WS_CHILD) && !menu && classes[i].lpszMenuName)
                    win->u.win.menu = w32_LoadMenu(inst, classes[i].lpszMenuName);
            }
        if (!win->u.win.proc)
            win->u.win.proc = w32_DefWindowProc;
    }
    windows[slot] = win;
    if (!(style & WS_CHILD)) {
        if (!w32_main_window) {
            w32_main_window = win;
            focus = win;
            w32_screen_resize(w, h);
        }
        raise_top(win);
    }
    memset(&cs, 0, sizeof cs);
    cs.lpCreateParams = param;
    cs.hInstance = inst;
    cs.hwndParent = parent;
    cs.cx = w;
    cs.cy = h;
    cs.x = x;
    cs.y = y;
    cs.style = (LONG)style;
    cs.lpszName = title;
    cs.lpszClass = cls;
    if (w32_SendMessage(win, WM_CREATE, 0, (LPARAM)&cs) == -1) {
        w32_DestroyWindow(win);
        return NULL;
    }
    if (!valid(win))
        return NULL;
    send_size(win);
    if (style & WS_VISIBLE) {
        win->u.win.visible = 1;
        win->u.win.needs_paint = 1;
        win->u.win.needs_erase = 1;
        layout_changed();
    }
    if (win == w32_main_window && title)
        w32_SetWindowText(win, title);
    return win;
}

BOOL w32_IsWindow(HWND h) { return valid(h) && !h->u.win.destroyed; }

BOOL w32_DestroyWindow(HWND h)
{
    int i;

    if (!valid(h) || h->u.win.destroyed)
        return FALSE;
    h->u.win.destroyed = 1;
    if (h->u.win.visible)
        repaint_all();
    /* the children first, and the pop-ups it owns */
    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] && windows[i]->u.win.parent == h)
            w32_DestroyWindow(windows[i]);
    w32_SendMessage(h, WM_DESTROY, 0, 0);
    if (h->u.win.list)
        w32_DestroyWindow(h->u.win.list);
    for (i = 0; i < MAX_WINDOWS; i++)
        if (windows[i] == h)
            windows[i] = NULL;
    for (i = 0; i < ntop; i++)
        if (top_order[i] == h) {
            memmove(top_order + i, top_order + i + 1, (ntop - i - 1) * sizeof(HWND));
            ntop--;
            break;
        }
    for (i = qhead; i != qtail; i = (i + 1) % QUEUE)
        if (queue[i].hwnd == h)
            queue[i].message = WM_NULL;
    for (i = 0; i < h->u.win.nitems; i++)
        free(h->u.win.items[i].text);
    free(h->u.win.items);
    free(h->u.win.text);
    if (focus == h || !valid(focus))
        focus = valid(h->u.win.parent) ? top_level(h->u.win.parent) : w32_main_window;
    if (h == w32_main_window)
        w32_main_window = NULL;
    if (last_click_hwnd == h)
        last_click_hwnd = NULL;
    free(h);
    layout_changed();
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
    int was;

    if (!valid(h))
        return FALSE;
    was = h->u.win.visible;
    h->u.win.visible = cmd != SW_HIDE;
    if (cmd == SW_MAXIMIZE || cmd == SW_SHOWMAXIMIZED) {
        h->u.win.maximized = 1;
        if (!is_child(h))
            set_geometry(h, 0, 0, w32_desktop_w, w32_desktop_h);
    }
    if (h->u.win.visible != was) {
        repaint_all();
        if (h->u.win.visible && cmd != SW_SHOWNA && cmd != SW_SHOWNOACTIVATE)
            raise_top(h);
    }
    if (h == w32_main_window && !was && h->u.win.visible) {
        w32_SendMessage(h, WM_ACTIVATEAPP, 1, 0);
        w32_SendMessage(h, WM_SETFOCUS, 0, 0);
    }
    if (h->u.win.visible) {
        h->u.win.needs_paint = 1;
        h->u.win.needs_erase = 1;
        children_need_paint(h);
    }
    return was;
}

BOOL w32_IsWindowVisible(HWND h)
{
    while (valid(h)) {
        if (!h->u.win.visible)
            return FALSE;
        if (!is_child(h))
            return TRUE;
        h = h->u.win.parent;
    }
    return FALSE;
}

BOOL w32_EnableWindow(HWND h, BOOL enable)
{
    int was;

    if (!valid(h))
        return FALSE;
    was = h->u.win.disabled;
    h->u.win.disabled = !enable;
    if (was != h->u.win.disabled) {
        w32_SendMessage(h, WM_ENABLE, enable, 0);
        h->u.win.needs_paint = 1;
        h->u.win.needs_erase = 1;
    }
    return was;
}

BOOL w32_IsWindowEnabled(HWND h) { return valid(h) && !h->u.win.disabled; }

BOOL w32_MoveWindow(HWND h, int x, int y, int w, int ht, BOOL repaint)
{
    if (!valid(h))
        return FALSE;
    set_geometry(h, x, y, w, ht);
    if (repaint) {
        h->u.win.needs_paint = 1;
        h->u.win.needs_erase = 1;
        children_need_paint(h);
    }
    return TRUE;
}

BOOL w32_SetWindowPos(HWND h, HWND after, int x, int y, int w, int ht, UINT flags)
{
    if (!valid(h))
        return FALSE;
    if (flags & SWP_NOMOVE)
        x = h->u.win.x, y = h->u.win.y;
    if (flags & SWP_NOSIZE)
        w = h->u.win.w, ht = h->u.win.h;
    set_geometry(h, x, y, w, ht);
    if (!(flags & SWP_NOZORDER) && (after == HWND_TOP || after == HWND_TOPMOST))
        raise_top(h);
    if (flags & SWP_SHOWWINDOW)
        w32_ShowWindow(h, SW_SHOWNORMAL);
    if (flags & SWP_HIDEWINDOW)
        w32_ShowWindow(h, SW_HIDE);
    return TRUE;
}

BOOL w32_BringWindowToTop(HWND h)
{
    if (valid(h)) {
        raise_top(top_level(h));
        h->u.win.needs_paint = 1;
    }
    return TRUE;
}

BOOL w32_GetClientRect(HWND h, RECT *r)
{
    RECT in;

    if (!h)
        h = w32_GetDesktopWindow();
    r->left = r->top = 0;
    r->right = h->u.win.w;
    r->bottom = h->u.win.h;
    if (valid(h)) {
        w32_nc_insets(h, &in);
        r->right -= in.left + in.right;
        r->bottom -= in.top + in.bottom;
        if (r->right < 0)
            r->right = 0;
        if (r->bottom < 0)
            r->bottom = 0;
    }
    return TRUE;
}

static void buffer_to_screen(LONG *x, LONG *y)
{
    if (w32_main_window) {
        *x += w32_main_window->u.win.x;
        *y += w32_main_window->u.win.y;
    }
}

BOOL w32_GetWindowRect(HWND h, RECT *r)
{
    if (!h || h == desktop) {
        w32_GetDesktopWindow();
        r->left = r->top = 0;
        r->right = w32_desktop_w;
        r->bottom = w32_desktop_h;
        return TRUE;
    }
    w32_window_rect_buffer(h, r);
    buffer_to_screen(&r->left, &r->top);
    buffer_to_screen(&r->right, &r->bottom);
    return TRUE;
}

BOOL w32_ClientToScreen(HWND h, POINT *p)
{
    RECT r;

    if (!valid(h))
        return TRUE;
    w32_client_rect_screen(h, &r);
    buffer_to_screen(&r.left, &r.top);
    p->x += r.left;
    p->y += r.top;
    return TRUE;
}

BOOL w32_ScreenToClient(HWND h, POINT *p)
{
    RECT r;

    if (!valid(h))
        return TRUE;
    w32_client_rect_screen(h, &r);
    buffer_to_screen(&r.left, &r.top);
    p->x -= r.left;
    p->y -= r.top;
    return TRUE;
}

BOOL w32_AdjustWindowRectEx(RECT *r, DWORD style, BOOL menu, DWORD exstyle)
{
    struct w32_object tmp;
    RECT in;

    memset(&tmp, 0, sizeof tmp);
    tmp.type = OBJ_WINDOW;
    tmp.u.win.style = style;
    tmp.u.win.exstyle = exstyle;
    w32_nc_insets(&tmp, &in);
    (void)menu;
    r->left -= in.left;
    r->top -= in.top;
    r->right += in.right;
    r->bottom += in.bottom;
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
    if (!valid(h))
        return 0;
    switch (what) {
    case GWL_STYLE:
        return (LONG)h->u.win.style;
    case GWL_EXSTYLE:
        return (LONG)h->u.win.exstyle;
    case GWL_ID:
        return h->u.win.id;
    case GWL_USERDATA:
        return h->u.win.user;
    case DWL_MSGRESULT:
        return (LONG)h->u.win.msgresult;
    }
    return 0;
}

LONG w32_SetWindowLong(HWND h, int what, LONG v)
{
    LONG old = w32_GetWindowLong(h, what);

    if (!valid(h))
        return 0;
    switch (what) {
    case GWL_STYLE:
        h->u.win.style = (DWORD)v;
        layout_changed();
        break;
    case GWL_EXSTYLE:
        h->u.win.exstyle = (DWORD)v;
        break;
    case GWL_ID:
        h->u.win.id = v;
        break;
    case GWL_USERDATA:
        h->u.win.user = v;
        break;
    case DWL_MSGRESULT:
        h->u.win.msgresult = v;
        break;
    }
    return old;
}

DWORD w32_GetClassLong(HWND h, int what)
{
    if (!valid(h))
        return 0;
    switch (what) {
    case GCL_HBRBACKGROUND:
        return h->u.win.background ? 1 : 0; /* only tested for 0 */
    case GCL_STYLE:
        return h->u.win.cls_style;
    }
    return 0;
}

int w32_GetClassName(HWND h, LPSTR buf, int n)
{
    if (!valid(h) || n <= 0)
        return 0;
    snprintf(buf, (size_t)n, "%s", h->u.win.cls);
    return (int)strlen(buf);
}

HWND w32_GetParent(HWND h) { return valid(h) ? h->u.win.parent : NULL; }
HWND w32_GetFocus(void) { return valid(focus) ? focus : NULL; }
BOOL w32_IsIconic(HWND h) { (void)h; return FALSE; }
BOOL w32_SetForegroundWindow(HWND h) { (void)h; return TRUE; }

HWND w32_GetActiveWindow(void)
{
    HWND f = valid(focus) ? top_level(focus) : NULL;
    return f ? f : w32_main_window;
}

HWND w32_GetWindow(HWND h, UINT what)
{
    HWND kids[MAX_WINDOWS];
    int n, i;

    if (!valid(h))
        return NULL;
    switch (what) {
    case GW_CHILD:
        n = children_of(h, kids);
        return n ? kids[n - 1] : NULL; /* the top of the z-order */
    case GW_HWNDNEXT:
        if (!is_child(h))
            return NULL;
        n = children_of(h->u.win.parent, kids);
        for (i = n - 1; i > 0; i--)
            if (kids[i] == h)
                return kids[i - 1];
        return NULL;
    case GW_OWNER:
        return is_child(h) ? NULL : h->u.win.parent;
    }
    return NULL;
}

HWND w32_SetFocus(HWND h)
{
    HWND old = valid(focus) ? focus : NULL;

    if (h && !valid(h))
        return old;
    if (h == old)
        return old;
    focus = h;
    if (old)
        w32_SendMessage(old, WM_KILLFOCUS, (WPARAM)h, 0);
    if (h && focus == h)
        w32_SendMessage(h, WM_SETFOCUS, (WPARAM)old, 0);
    return old;
}

BOOL w32_SetWindowText(HWND h, LPCSTR text)
{
    extern void port_set_title(const char *);
    char *copy;

    if (!valid(h))
        return FALSE;
    copy = strdup(text ? text : "");
    free(h->u.win.text);
    h->u.win.text = copy;
    if (h == w32_main_window)
        port_set_title(h->u.win.text);
    w32_SendMessage(h, WM_SETTEXT, 0, (LPARAM)h->u.win.text);
    h->u.win.needs_paint = 1;
    h->u.win.needs_erase = 1;
    return TRUE;
}

int w32_GetWindowText(HWND h, LPSTR buf, int n)
{
    if (n <= 0)
        return 0;
    buf[0] = 0;
    if (!valid(h) || !h->u.win.text)
        return 0;
    snprintf(buf, (size_t)n, "%s", h->u.win.text);
    return (int)strlen(buf);
}

int w32_GetWindowTextLength(HWND h)
{
    return valid(h) && h->u.win.text ? (int)strlen(h->u.win.text) : 0;
}

BOOL w32_InvalidateRect(HWND h, const RECT *r, BOOL erase)
{
    (void)r;
    if (!h)
        h = w32_main_window;
    if (valid(h)) {
        h->u.win.needs_paint = 1;
        if (erase)
            h->u.win.needs_erase = 1;
    }
    return TRUE;
}

BOOL w32_ValidateRect(HWND h, const RECT *r)
{
    (void)r;
    if (valid(h))
        h->u.win.needs_paint = 0;
    return TRUE;
}

BOOL w32_ScrollWindow(HWND h, int dx, int dy, const RECT *r, const RECT *clip)
{
    (void)dx, (void)dy, (void)r, (void)clip;
    return w32_InvalidateRect(h, NULL, TRUE);
}

static void paint_window(HWND h)
{
    h->u.win.needs_paint = 0;
    w32_paint_nc(h);
    w32_SendMessage(h, WM_PAINT, 0, 0);
    if (valid(h) && !(h->u.win.style & WS_CLIPCHILDREN))
        children_need_paint(h);
}

BOOL w32_UpdateWindow(HWND h)
{
    if (valid(h) && h->u.win.needs_paint && w32_IsWindowVisible(h))
        paint_window(h);
    return TRUE;
}

HDC w32_BeginPaint(HWND h, PAINTSTRUCT *ps)
{
    memset(ps, 0, sizeof *ps);
    ps->hdc = w32_GetDC(h);
    w32_GetClientRect(h, &ps->rcPaint);
    h->u.win.needs_paint = 0;
    if (h->u.win.needs_erase) {
        h->u.win.needs_erase = 0;
        ps->fErase = !w32_SendMessage(h, WM_ERASEBKGND, (WPARAM)ps->hdc, 0);
    }
    return ps->hdc;
}

BOOL w32_EndPaint(HWND h, const PAINTSTRUCT *ps)
{
    w32_ReleaseDC(h, ps->hdc);
    return TRUE;
}

/* --- properties ---------------------------------------------------------------------------- */

BOOL w32_SetProp(HWND h, LPCSTR name, HANDLE v)
{
    int i, free_slot = -1;

    if (!valid(h))
        return FALSE;
    for (i = 0; i < MAX_PROPS; i++) {
        if (h->u.win.props[i].name[0] && !strcasecmp(h->u.win.props[i].name, name)) {
            h->u.win.props[i].value = v;
            return TRUE;
        }
        if (!h->u.win.props[i].name[0] && free_slot < 0)
            free_slot = i;
    }
    if (free_slot < 0)
        return FALSE;
    snprintf(h->u.win.props[free_slot].name, sizeof h->u.win.props[0].name, "%s", name);
    h->u.win.props[free_slot].value = v;
    return TRUE;
}

HANDLE w32_GetProp(HWND h, LPCSTR name)
{
    int i;

    if (!valid(h))
        return NULL;
    for (i = 0; i < MAX_PROPS; i++)
        if (h->u.win.props[i].name[0] && !strcasecmp(h->u.win.props[i].name, name))
            return h->u.win.props[i].value;
    return NULL;
}

HANDLE w32_RemoveProp(HWND h, LPCSTR name)
{
    int i;

    if (!valid(h))
        return NULL;
    for (i = 0; i < MAX_PROPS; i++)
        if (h->u.win.props[i].name[0] && !strcasecmp(h->u.win.props[i].name, name)) {
            HANDLE v = h->u.win.props[i].value;
            h->u.win.props[i].name[0] = 0;
            return v;
        }
    return NULL;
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
    queue[qtail].pt.x = mouse_x;
    queue[qtail].pt.y = mouse_y;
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
    case SDLK_ESCAPE: case SDLK_AC_BACK: return VK_ESCAPE;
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

static HWND key_target(void)
{
    return valid(focus) ? focus : w32_main_window;
}

/* a key from the port (a gamepad, --press): as if typed */
/* Alt and F10 open the menu bar, Alt and a letter one of its menus */
static int alt_alone;
/* the window has the focus: Alt+Tab to another program must not open the menu bar (SDL
 * sends Alt's release after the focus has gone, which looked like Alt pressed alone) */
static int have_focus = 1;

static int menu_key(WPARAM vk, int down)
{
    HWND t = top_level(key_target());

    if (!have_focus) {
        alt_alone = 0;
        return vk == VK_MENU;
    }
    if (!valid(t) || !t->u.win.menu || t->u.win.disabled || w32_menu_tracking())
        return 0;
    if (vk == VK_MENU) {
        if (down)
            alt_alone = 1;
        else if (alt_alone) {
            alt_alone = 0;
            w32_PostMessage(t, WM_SYSCOMMAND, SC_KEYMENU, 0);
        }
        return 1;
    }
    if (vk == VK_F10) {
        if (down)
            w32_PostMessage(t, WM_SYSCOMMAND, SC_KEYMENU, 0);
        return 1;
    }
    if (down && key_down[VK_MENU]) {
        alt_alone = 0;
        if (vk >= 'A' && vk <= 'Z') {
            w32_PostMessage(t, WM_SYSCOMMAND, SC_KEYMENU, (LPARAM)(vk - 'A' + 'a'));
            return 1;
        }
    }
    return 0;
}

static void key_event(WPARAM vk, int down, int repeat)
{
    if (vk < 256)
        key_down[vk] = (BYTE)down;
    if (menu_key(vk, down))
        return;
    w32_PostMessage(key_target(), down ? WM_KEYDOWN : WM_KEYUP, vk,
                    down ? (repeat ? 0x40000001 : 1) : 0xc0000001);
}

void w32_post_key(WPARAM vk, int down)
{
    key_event(vk, down, 0);
}

/* the window under the pointer that takes the mouse: not a disabled one; static controls and
 * group boxes let it through to their parents */
static HWND mouse_target(int x, int y)
{
    HWND h = window_at(x, y);
    HWND t;

    while (h && is_child(h) && (!strcasecmp(h->u.win.cls, "static") ||
                                (!strcasecmp(h->u.win.cls, "button") &&
                                 (h->u.win.style & 0xf) == BS_GROUPBOX)))
        h = h->u.win.parent;
    for (t = h; t; t = is_child(t) ? t->u.win.parent : NULL)
        if (t->u.win.disabled)
            return NULL;
    return h;
}

static HWND capture;

HWND w32_SetCapture(HWND h)
{
    HWND old = capture;
    capture = h;
    return old;
}

BOOL w32_ReleaseCapture(void)
{
    capture = NULL;
    return TRUE;
}

HWND w32_GetCapture(void) { return valid(capture) && !capture->u.win.destroyed ? capture : NULL; }

void w32_close_droplists(HWND clicked);

static void post_mouse(UINT msg, int x, int y, WPARAM keys)
{
    HWND h = w32_GetCapture() ? capture : mouse_target(x, y);
    POINT p;

    if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN)
        w32_close_droplists(h);
    if (!h)
        return;
    p.x = x;
    p.y = y;
    buffer_to_screen(&p.x, &p.y);
    if (!w32_GetCapture() && !is_child(h) && h->u.win.menu) {
        RECT c;
        w32_client_rect_screen(h, &c);
        if (y < c.top) {
            if (msg == WM_LBUTTONDOWN)
                w32_PostMessage(h, WM_NCLBUTTONDOWN, HTMENU, MAKELONG(p.x, p.y));
            return;
        }
    }
    w32_ScreenToClient(h, &p);
    if (msg == WM_LBUTTONDOWN) {
        Uint32 now = SDL_GetTicks();
        if (h == last_click_hwnd && now - last_click_time < 500 && abs(x - last_click_x) < 4 &&
            abs(y - last_click_y) < 4 &&
            ((h->u.win.cls_style & CS_DBLCLKS) || w32_is_control_class(h->u.win.cls))) {
            msg = WM_LBUTTONDBLCLK;
            last_click_hwnd = NULL;
        } else {
            last_click_hwnd = h;
            last_click_time = now;
            last_click_x = x;
            last_click_y = y;
        }
    }
    w32_PostMessage(h, msg, keys, MAKELONG(p.x, p.y));
}

/* the port's scripted input (--click, --type): a click at (x, y) in screen-buffer pixels, and
 * typed characters */
void w32_post_click(int x, int y, int right)
{
    mouse_x = x;
    mouse_y = y;
    post_mouse(WM_MOUSEMOVE, x, y, 0);
    post_mouse(right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, x, y, right ? MK_RBUTTON : MK_LBUTTON);
    post_mouse(right ? WM_RBUTTONUP : WM_LBUTTONUP, x, y, 0);
}

void w32_post_move(int x, int y)
{
    mouse_x = x;
    mouse_y = y;
    post_mouse(WM_MOUSEMOVE, x, y, 0);
}

void w32_post_char(int c)
{
    w32_PostMessage(key_target(), WM_CHAR, (WPARAM)c, 1);
}

/* --- gamepads: keys ------------------------------------------------------------------------
 * The d-pad and the left stick are the arrows (the cube, menus, dialogs); A is Enter (play,
 * OK), B Escape (pause, Cancel), Start Enter, Back the menu bar (F10), X Select New Game (F2),
 * Y Resume Game (F3), the shoulder buttons Shift+Tab and Tab (the dialogs' fields). */
static WPARAM pad_key(int button)
{
    switch (button) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return VK_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return VK_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return VK_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return VK_RIGHT;
    case SDL_CONTROLLER_BUTTON_A: return VK_RETURN;
    case SDL_CONTROLLER_BUTTON_B: return VK_ESCAPE;
    case SDL_CONTROLLER_BUTTON_START: return VK_RETURN;
    case SDL_CONTROLLER_BUTTON_BACK: return VK_F10;
    case SDL_CONTROLLER_BUTTON_X: return VK_F1 + 1;
    case SDL_CONTROLLER_BUTTON_Y: return VK_F1 + 2;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return VK_TAB;
    }
    return 0;
}

static void pad_button(int button, int down)
{
    WPARAM vk = pad_key(button);

    if (!vk)
        return;
    if (button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER && down)
        key_event(VK_SHIFT, 1, 0);
    key_event(vk, down, 0);
    if (button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER && !down)
        key_event(VK_SHIFT, 0, 0);
}

/* the left stick as the arrows, with some hysteresis */
static void pad_axis(int axis, int value)
{
    static int held[2]; /* -1, 0, 1 per axis */
    int a = axis == SDL_CONTROLLER_AXIS_LEFTX ? 0 : axis == SDL_CONTROLLER_AXIS_LEFTY ? 1 : -1;
    int now;

    if (a < 0)
        return;
    now = held[a];
    if (value > 16000)
        now = 1;
    else if (value < -16000)
        now = -1;
    else if (value > -8000 && value < 8000)
        now = 0;
    if (now == held[a])
        return;
    if (held[a])
        key_event(a ? (held[a] > 0 ? VK_DOWN : VK_UP) : (held[a] > 0 ? VK_RIGHT : VK_LEFT), 0, 0);
    held[a] = now;
    if (now)
        key_event(a ? (now > 0 ? VK_DOWN : VK_UP) : (now > 0 ? VK_RIGHT : VK_LEFT), 1, 0);
}

/* --- touch --------------------------------------------------------------------------------
 * Touches are the mouse (SDL makes mouse events of them) for the menus, dialogs and buttons.
 * While the game steers with the mouse (the cursor hidden), a finger drags the cube instead:
 * moving it past a threshold holds the arrow key of its direction until it lifts or turns, and
 * a tap is Enter (start or stop playing). */
static SDL_FingerID touch_finger = -1;
static float touch_x, touch_y;
static WPARAM touch_key;
static int touch_moved;

static void touch_hold(WPARAM vk)
{
    if (touch_key == vk)
        return;
    if (touch_key)
        key_event(touch_key, 0, 0);
    touch_key = vk;
    if (vk)
        key_event(vk, 1, 0);
}

static void touch_event(const SDL_TouchFingerEvent *f, Uint32 type)
{
    float dx, dy;

    if (type == SDL_FINGERDOWN) {
        if (touch_finger != -1)
            return;
        touch_finger = f->fingerId;
        touch_x = f->x;
        touch_y = f->y;
        touch_moved = 0;
        return;
    }
    if (f->fingerId != touch_finger)
        return;
    dx = f->x - touch_x;
    dy = (f->y - touch_y) * 0.75f; /* the screen is wider than high */
    if (type == SDL_FINGERMOTION && steering && dx * dx + dy * dy > 0.06f * 0.06f) {
        touch_moved = 1;
        if (dx * dx > dy * dy)
            touch_hold(dx > 0 ? VK_RIGHT : VK_LEFT);
        else
            touch_hold(dy > 0 ? VK_DOWN : VK_UP);
        /* the direction is measured from here on, so the finger can turn */
        touch_x = f->x;
        touch_y = f->y;
    } else if (type == SDL_FINGERUP) {
        touch_hold(0);
        if (steering && !touch_moved) {
            key_event(VK_RETURN, 1, 0);
            key_event(VK_RETURN, 0, 0);
        }
        touch_finger = -1;
    }
}

void w32_pump_events(void)
{
    SDL_Event e;
    static int pads_on;

    if (!pads_on) {
        pads_on = 1;
        SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
    }
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:
            if (SDL_IsGameController(e.cdevice.which))
                SDL_GameControllerOpen(e.cdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
            pad_button(e.cbutton.button, e.type == SDL_CONTROLLERBUTTONDOWN);
            break;
        case SDL_CONTROLLERAXISMOTION:
            pad_axis(e.caxis.axis, e.caxis.value);
            break;
        case SDL_FINGERDOWN:
        case SDL_FINGERMOTION:
        case SDL_FINGERUP:
            touch_event(&e.tfinger, e.type);
            break;
        case SDL_QUIT:
            w32_PostMessage(w32_main_window, WM_CLOSE, 0, 0);
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            WPARAM vk = vk_of(e.key.keysym.sym);
            if (!vk)
                break;
            key_event(vk, e.type == SDL_KEYDOWN, e.key.repeat);
            break;
        }
        case SDL_TEXTINPUT: {
            const unsigned char *c;
            for (c = (const unsigned char *)e.text.text; *c; c++)
                if (*c >= 0x20 && *c < 0x7f)
                    w32_PostMessage(key_target(), WM_CHAR, *c, 1);
            break;
        }
        case SDL_MOUSEMOTION:
            if (e.motion.which == SDL_TOUCH_MOUSEID && steering)
                break;
            if (relative_mouse) {
                mouse_x += e.motion.xrel;
                mouse_y += e.motion.yrel;
            } else {
                mouse_x = e.motion.x;
                mouse_y = e.motion.y;
            }
            post_mouse(WM_MOUSEMOVE, mouse_x, mouse_y,
                       (e.motion.state & SDL_BUTTON_LMASK ? MK_LBUTTON : 0) |
                           (e.motion.state & SDL_BUTTON_RMASK ? MK_RBUTTON : 0));
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            if (e.button.which == SDL_TOUCH_MOUSEID && steering)
                break;
            if (!relative_mouse) {
                mouse_x = e.button.x;
                mouse_y = e.button.y;
            }
            if (e.button.button == SDL_BUTTON_LEFT)
                post_mouse(e.type == SDL_MOUSEBUTTONDOWN ? WM_LBUTTONDOWN : WM_LBUTTONUP,
                           mouse_x, mouse_y, e.type == SDL_MOUSEBUTTONDOWN ? MK_LBUTTON : 0);
            else if (e.button.button == SDL_BUTTON_RIGHT)
                post_mouse(e.type == SDL_MOUSEBUTTONDOWN ? WM_RBUTTONDOWN : WM_RBUTTONUP,
                           mouse_x, mouse_y, e.type == SDL_MOUSEBUTTONDOWN ? MK_RBUTTON : 0);
            break;
        case SDL_WINDOWEVENT:
            /* as Windows does when another program is switched to and back: the
             * application is told first, then the window with the focus */
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                have_focus = 0;
                alt_alone = 0;
                w32_SendMessage(w32_main_window, WM_ACTIVATEAPP, 0, 0);
                w32_SendMessage(w32_main_window, WM_KILLFOCUS, 0, 0);
            } else if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                have_focus = 1;
                alt_alone = 0;
                w32_SendMessage(w32_main_window, WM_ACTIVATEAPP, 1, 0);
                w32_SendMessage(w32_main_window, WM_SETFOCUS, 0, 0);
            } else if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                port_window_resized(e.window.data1, e.window.data2);
            } else if (e.window.event == SDL_WINDOWEVENT_EXPOSED && w32_main_window)
                w32_main_window->u.win.needs_paint = 1;
            break;
        }
    }
}

/* the first window that needs painting, lowest in the z-order first */
static HWND find_paint(HWND h)
{
    HWND kids[MAX_WINDOWS], r;
    int n, i;

    if (!h->u.win.visible || h->u.win.destroyed)
        return NULL;
    if (h->u.win.needs_paint)
        return h;
    n = children_of(h, kids);
    for (i = 0; i < n; i++)
        if ((r = find_paint(kids[i])) != NULL)
            return r;
    return NULL;
}

BOOL w32_PeekMessage(MSG *m, HWND h, UINT lo, UINT hi, UINT flags)
{
    int i;

    (void)h, (void)lo, (void)hi;
    port_present();
    port_check_quit();
    w32_pump_events();
    while (qhead != qtail) {
        *m = queue[qhead];
        if (m->message == WM_NULL) { /* for a window that has gone */
            qhead = (qhead + 1) % QUEUE;
            continue;
        }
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
    for (i = 0; i < ntop; i++) {
        HWND p = find_paint(top_order[i]);
        if (p) {
            memset(m, 0, sizeof *m);
            m->hwnd = p;
            m->message = WM_PAINT;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL w32_GetMessage(MSG *m, HWND h, UINT lo, UINT hi)
{
    while (!w32_PeekMessage(m, h, lo, hi, PM_REMOVE))
        SDL_Delay(5);
    return m->message != WM_QUIT;
}

BOOL w32_WaitMessage(void)
{
    SDL_Delay(5);
    return TRUE;
}

BOOL w32_TranslateMessage(const MSG *m) { (void)m; return FALSE; }

LRESULT w32_DispatchMessage(const MSG *m)
{
    if (m->message == WM_PAINT) {
        if (valid(m->hwnd) && m->hwnd->u.win.needs_paint)
            paint_window(m->hwnd);
        return 0;
    }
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

LRESULT w32_DefWindowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
        w32_DestroyWindow(h);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        w32_BeginPaint(h, &ps);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        if (valid(h) && h->u.win.background) {
            RECT r;
            w32_GetClientRect(h, &r);
            w32_FillRect((HDC)wp, &r, h->u.win.background);
        }
        return 1;
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLOREDIT:
        w32_SetBkColor((HDC)wp, RGB(255, 255, 255));
        return (LRESULT)w32_GetStockObject(WHITE_BRUSH);
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        w32_SetBkColor((HDC)wp, RGB(192, 192, 192));
        return (LRESULT)w32_GetStockObject(LTGRAY_BRUSH);
    case WM_SETTEXT:
        return 1;
    case WM_GETTEXT:
        return w32_GetWindowText(h, (LPSTR)lp, (int)wp);
    case WM_GETTEXTLENGTH:
        return w32_GetWindowTextLength(h);
    case WM_SETFONT:
        if (valid(h))
            h->u.win.font = (HFONT)wp;
        if (lp)
            w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_GETFONT:
        return valid(h) ? (LRESULT)h->u.win.font : 0;
    case WM_SYSCOMMAND:
        if ((wp & 0xfff0) == SC_KEYMENU && valid(h) && h->u.win.menu && !w32_menu_tracking())
            w32_menu_track(h, -1, 1, (int)lp);
        return 0;
    case WM_NCLBUTTONDOWN:
        if (wp == HTMENU && valid(h) && !w32_menu_tracking()) {
            int item = w32_menu_bar_hit(h, (short)LOWORD(lp), (short)HIWORD(lp));
            if (item >= 0)
                w32_menu_track(h, item, 0, 0);
        }
        return 0;
    }
    return 0;
}

LRESULT w32_DefFrameProc(HWND h, HWND client, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)client;
    return w32_DefWindowProc(h, msg, wp, lp);
}

LRESULT w32_DefMDIChildProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- menus, cursors, boxes ----------------------------------------------------------------- */

HMENU w32_GetMenu(HWND h) { return valid(h) ? h->u.win.menu : NULL; }

BOOL w32_SetMenu(HWND h, HMENU m)
{
    if (!valid(h) || is_child(h))
        return FALSE;
    h->u.win.menu = m;
    repaint_all();
    send_size(h);
    return TRUE;
}

BOOL w32_DrawMenuBar(HWND h)
{
    if (valid(h))
        h->u.win.needs_paint = 1;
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

HCURSOR w32_LoadCursor(HINSTANCE inst, LPCSTR name)
{
    (void)inst;
    (void)name;
    return w32_new(OBJ_CURSOR);
}

HCURSOR w32_SetCursor(HCURSOR c) { (void)c; return NULL; }

/* While the game hides the cursor it steers with the mouse, re-centring it after each move:
 * the port then takes the mouse's relative motion (no warping, which some systems refuse) */

static int modal_depth;

/* The cursor shows, and the mouse is free, while the game shows it or a dialog, message
 * box or menu is open: one opened while the game steers (asking to save on Alt+F4, say)
 * would otherwise leave the mouse locked and the pointer hidden. */
static void apply_cursor(void)
{
    int hide = cursor_count < 0 && modal_depth == 0;

    SDL_ShowCursor(hide ? SDL_DISABLE : SDL_ENABLE);
    steering = hide;
    relative_mouse = steering && SDL_SetRelativeMouseMode(SDL_TRUE) == 0;
    if (!relative_mouse)
        SDL_SetRelativeMouseMode(SDL_FALSE);
}

void w32_modal_enter(void)
{
    modal_depth++;
    apply_cursor();
}

void w32_modal_leave(void)
{
    if (modal_depth > 0)
        modal_depth--;
    apply_cursor();
}

int w32_ShowCursor(BOOL show)
{
    cursor_count += show ? 1 : -1;
    apply_cursor();
    return cursor_count;
}

BOOL w32_GetCursorPos(POINT *p)
{
    p->x = mouse_x;
    p->y = mouse_y;
    buffer_to_screen(&p->x, &p->y);
    return TRUE;
}

BOOL w32_SetCursorPos(int x, int y)
{
    extern void port_warp_mouse(int, int);

    if (w32_main_window) {
        x -= w32_main_window->u.win.x;
        y -= w32_main_window->u.win.y;
    }
    mouse_x = x;
    mouse_y = y;
    if (!relative_mouse)
        port_warp_mouse(mouse_x, mouse_y);
    return TRUE;
}

int w32_GetSystemMetrics(int what)
{
    switch (what) {
    case SM_CXSCREEN:
        return w32_desktop_w;
    case SM_CYSCREEN:
        return w32_desktop_h;
    case SM_CXBORDER:
    case SM_CYBORDER:
        return 1;
    case SM_CXDLGFRAME:
    case SM_CYDLGFRAME:
        return 3;
    case SM_CYCAPTION:
    case SM_CYMENU:
#ifdef __ANDROID__
        return 28;  /* w32_menu.c's BAR_H, less its line */
#else
        return 18;
#endif
    case SM_CXVSCROLL:
    case SM_CYHSCROLL:
        return 16;
    }
    return 0;
}

BOOL w32_MessageBeep(UINT type) { (void)type; return TRUE; }

/* The file dialogs: not yet (cancelled) */

BOOL w32_WinHelp(HWND h, LPCSTR file, UINT cmd, DWORD data)
{
    (void)h, (void)data;
    if (cmd != HELP_QUIT)
        fprintf(stderr, "help: %s (the port does not show Windows help files)\n", file);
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
