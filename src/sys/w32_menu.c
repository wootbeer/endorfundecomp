/* w32_menu.c: menus: the MENU resources of the player's ENDORF95.EXE, the menu bar the port
 * draws at the top of the window, and its drop-down menus, used with the mouse, the keyboard
 * (Alt or F10, the arrows, Enter, Escape, Alt and a letter) or a gamepad (which sends those
 * keys).
 */
#include <SDL.h>

#include "w32_internal.h"
#include "exe.h"

#ifdef __ANDROID__
/* finger-sized on a touch screen (the game's screen is scaled up to the phone's, see
 * port_main.c, so these are about 7 mm) */
#define BAR_H 30
#define ITEM_H 32
#define BAR_PAD 36
#else
#define BAR_H 20
#define ITEM_H 20
#define BAR_PAD 16
#endif
#define SEP_H 8
#define FACE RGB(192, 192, 192)
#define SHADOW RGB(128, 128, 128)
#define HILITE RGB(255, 255, 255)
#define DARK RGB(0, 0, 0)
#define SELECTED RGB(0, 0, 128)
#define MAX_DEPTH 4
#define ID_ABOUT_PORT 0x7F05     /* the port's own item, not a game command */

/* --- menus as data ------------------------------------------------------------------------- */

static HMENU new_menu(void) { return w32_new(OBJ_MENU); }

static void add_item(HMENU m, UINT flags, UINT id, const char *text, HMENU sub)
{
    MenuItem *it;

    m->u.menu.items =
        (MenuItem *)realloc(m->u.menu.items, (m->u.menu.n + 1) * sizeof(MenuItem));
    it = &m->u.menu.items[m->u.menu.n++];
    it->flags = flags;
    it->id = id;
    it->text = strdup(text ? text : "");
    it->sub = sub;
    if (!sub && !id && !*it->text)
        it->flags |= MF_SEPARATOR;
}

static const BYTE *read_text(const BYTE *p, char *out, int n)
{
    int i = 0;

    while (p[0] | p[1]) {
        unsigned c = p[0] | p[1] << 8;
        if (i < n - 1)
            out[i++] = c < 0x100 ? (char)c : '?';
        p += 2;
    }
    out[i] = 0;
    return p + 2;
}

static const BYTE *parse_items(HMENU m, const BYTE *p, const BYTE *end)
{
    while (p + 2 <= end) {
        UINT flags = p[0] | p[1] << 8, id = 0;
        char text[128];
        HMENU sub = NULL;

        p += 2;
        if (!(flags & MF_POPUP)) {
            id = p[0] | p[1] << 8;
            p += 2;
        }
        p = read_text(p, text, sizeof text);
        if (flags & MF_POPUP) {
            sub = new_menu();
            p = parse_items(sub, p, end);
        }
        add_item(m, (flags & ~(MF_END | MF_POPUP)) | (sub ? MF_POPUP : 0), id, text, sub);
        if (flags & MF_END)
            break;
    }
    return p;
}

HMENU w32_LoadMenu(HINSTANCE inst, LPCSTR name)
{
    uint32_t size;
    const BYTE *p = (const BYTE *)exe_resource(MAKEINTRESOURCE(4), name, &size);
    HMENU m;

    (void)inst;
    if (!p || size < 4)
        return NULL;
    m = new_menu();
    parse_items(m, p + 4 + (p[2] | p[3] << 8), p + size);
    /* the port's About box goes at the end of the Help menu */
    if (m->u.menu.n > 0) {
        MenuItem *help = &m->u.menu.items[m->u.menu.n - 1];
        if (help->sub && strstr(help->text, "Help")) {
            add_item(help->sub, 0, 0, "", NULL);
            add_item(help->sub, 0, ID_ABOUT_PORT, "About Endorfun &Port...", NULL);
        }
    }
    return m;
}

BOOL w32_DestroyMenu(HMENU m)
{
    int i;

    if (!m || m->type != OBJ_MENU)
        return FALSE;
    for (i = 0; i < m->u.menu.n; i++) {
        free(m->u.menu.items[i].text);
        if (m->u.menu.items[i].sub)
            w32_DestroyMenu(m->u.menu.items[i].sub);
    }
    free(m->u.menu.items);
    free(m);
    return TRUE;
}

static MenuItem *find_item(HMENU m, UINT id, UINT flags)
{
    int i;

    if (!m || m->type != OBJ_MENU)
        return NULL;
    if (flags & MF_BYPOSITION)
        return id < (UINT)m->u.menu.n ? &m->u.menu.items[id] : NULL;
    for (i = 0; i < m->u.menu.n; i++) {
        MenuItem *it = &m->u.menu.items[i];
        if (it->sub) {
            MenuItem *s = find_item(it->sub, id, flags);
            if (s)
                return s;
        } else if (it->id == id && !(it->flags & MF_SEPARATOR))
            return it;
    }
    return NULL;
}

DWORD w32_CheckMenuItem(HMENU m, UINT id, UINT flags)
{
    MenuItem *it = find_item(m, id, flags);
    DWORD old;

    if (!it)
        return (DWORD)-1;
    old = it->flags & MF_CHECKED;
    it->flags = (it->flags & ~MF_CHECKED) | (flags & MF_CHECKED);
    return old;
}

BOOL w32_EnableMenuItem(HMENU m, UINT id, UINT flags)
{
    MenuItem *it = find_item(m, id, flags);
    BOOL old;

    if (!it)
        return -1;
    old = (BOOL)(it->flags & (MF_GRAYED | MF_DISABLED));
    it->flags = (it->flags & ~(MF_GRAYED | MF_DISABLED)) | (flags & (MF_GRAYED | MF_DISABLED));
    return old;
}

UINT w32_GetMenuState(HMENU m, UINT id, UINT flags)
{
    MenuItem *it = find_item(m, id, flags);

    if (!it)
        return (UINT)-1;
    if (it->sub)
        return (it->flags & 0xff) | (UINT)it->sub->u.menu.n << 8;
    return it->flags;
}

/* --- drawing ------------------------------------------------------------------------------- */

static void fill(HDC dc, int l, int t, int r, int b, COLORREF c)
{
    RECT rc;

    rc.left = l;
    rc.top = t;
    rc.right = r;
    rc.bottom = b;
    w32_fill(dc, &rc, c);
}

/* the text before and after the tab (the accelerator) */
static void split(const char *text, char *label, int n, char *accel, int an)
{
    const char *tab = strchr(text, '\t');
    int k = tab ? (int)(tab - text) : (int)strlen(text);

    if (k > n - 1)
        k = n - 1;
    memcpy(label, text, (size_t)k);
    label[k] = 0;
    snprintf(accel, (size_t)an, "%s", tab ? tab + 1 : "");
}

static int label_width(HDC dc, const char *label)
{
    RECT r;

    r.left = r.top = 0;
    r.right = 1000;
    r.bottom = 0;
    w32_DrawText(dc, label, -1, &r, DT_CALCRECT | DT_SINGLELINE);
    return r.right;
}

int w32_menu_bar_height(HWND h)
{
    return h && h->u.win.menu && h->u.win.menu->type == OBJ_MENU && h->u.win.menu->u.menu.n &&
                   !(h->u.win.style & WS_CHILD)
               ? BAR_H
               : 0;
}

static struct {
    HWND owner;
    HMENU bar;
    int bar_sel;
    int depth;
    HMENU m[MAX_DEPTH];
    HWND w[MAX_DEPTH];
    int sel[MAX_DEPTH];
    int active, keyboard;
    UINT chosen;
    HWND old_focus;
} T;

int w32_menu_tracking(void) { return T.active; }

/* the bar items' extents, in the bar */
static int bar_item_x(HDC dc, HMENU m, int i, int *w)
{
    int x = 0, k;

    for (k = 0; k <= i && k < m->u.menu.n; k++) {
        char label[128], accel[64];
        int iw;
        split(m->u.menu.items[k].text, label, sizeof label, accel, sizeof accel);
        iw = label_width(dc, label) + BAR_PAD;
        if (k == i) {
            *w = iw;
            return x;
        }
        x += iw;
    }
    *w = 0;
    return x;
}

void w32_menu_paint_bar(HWND h, HDC dc, int x, int y, int w)
{
    HMENU m = h->u.win.menu;
    int i;

    fill(dc, x, y, x + w, y + BAR_H, FACE);
    fill(dc, x, y + BAR_H - 1, x + w, y + BAR_H, SHADOW);
    w32_SetBkMode(dc, TRANSPARENT);
    for (i = 0; i < m->u.menu.n; i++) {
        MenuItem *it = &m->u.menu.items[i];
        char label[128], accel[64];
        RECT r;
        int iw, ix = bar_item_x(dc, m, i, &iw);
        int sel = T.active && T.owner == h && T.bar_sel == i;
        split(it->text, label, sizeof label, accel, sizeof accel);
        r.left = x + ix;
        r.top = y + 1;
        r.right = r.left + iw;
        r.bottom = y + BAR_H - 1;
        if (sel)
            w32_fill(dc, &r, SELECTED);
        w32_SetTextColor(dc, sel ? HILITE : (it->flags & MF_GRAYED) ? SHADOW : DARK);
        w32_DrawText(dc, label, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

int w32_menu_bar_hit(HWND h, int sx, int sy)
{
    RECT wr, in;
    HDC dc;
    int i, bx, by, hit = -1;

    if (!w32_menu_bar_height(h))
        return -1;
    w32_GetWindowRect(h, &wr);
    w32_nc_insets(h, &in);
    bx = sx - (wr.left + in.left);
    by = sy - (wr.top + in.top - BAR_H);
    if (by < 0 || by >= BAR_H)
        return -1;
    dc = w32_GetDC(h);
    for (i = 0; i < h->u.win.menu->u.menu.n; i++) {
        int w, x = bar_item_x(dc, h->u.win.menu, i, &w);
        if (bx >= x && bx < x + w)
            hit = i;
    }
    w32_ReleaseDC(h, dc);
    return hit;
}

static int item_h(const MenuItem *it) { return (it->flags & MF_SEPARATOR) ? SEP_H : ITEM_H; }

static void popup_size(HMENU m, int *w, int *h)
{
    HDC dc = w32_GetDC(NULL);
    int i, lw = 0, aw = 0;

    *h = 6;
    for (i = 0; i < m->u.menu.n; i++) {
        char label[128], accel[64];
        int a, b;
        split(m->u.menu.items[i].text, label, sizeof label, accel, sizeof accel);
        a = label_width(dc, label);
        b = *accel ? label_width(dc, accel) : 0;
        if (a > lw)
            lw = a;
        if (b > aw)
            aw = b;
        *h += item_h(&m->u.menu.items[i]);
    }
    w32_ReleaseDC(NULL, dc);
    *w = 6 + 20 + lw + (aw ? 24 + aw : 0) + 20;
}

static void paint_popup(HWND h, HDC dc)
{
    HMENU m = NULL;
    RECT r;
    int i, y = 3, level = -1, k;

    for (k = 0; k < T.depth; k++)
        if (T.w[k] == h)
            level = k;
    if (level < 0)
        return;
    m = T.m[level];
    w32_GetClientRect(h, &r);
    w32_fill(dc, &r, FACE);
    w32_frame3d(dc, &r, 0);
    w32_SetBkMode(dc, TRANSPARENT);
    for (i = 0; i < m->u.menu.n; i++) {
        MenuItem *it = &m->u.menu.items[i];
        int ih = item_h(it), sel = T.sel[level] == i;
        RECT ir;
        char label[128], accel[64];
        COLORREF fg;

        ir.left = 3;
        ir.right = r.right - 3;
        ir.top = y;
        ir.bottom = y + ih;
        y += ih;
        if (it->flags & MF_SEPARATOR) {
            fill(dc, ir.left + 1, ir.top + 3, ir.right - 1, ir.top + 4, SHADOW);
            fill(dc, ir.left + 1, ir.top + 4, ir.right - 1, ir.top + 5, HILITE);
            continue;
        }
        if (sel)
            w32_fill(dc, &ir, SELECTED);
        fg = (it->flags & MF_GRAYED) ? SHADOW : sel ? HILITE : DARK;
        w32_SetTextColor(dc, fg);
        split(it->text, label, sizeof label, accel, sizeof accel);
        if (it->flags & MF_CHECKED) {
            int cx = ir.left + 6, cy = (ir.top + ir.bottom) / 2 - 4, j;
            for (j = 0; j < 7; j++) {
                int yy = j < 3 ? cy + 3 + j : cy + 5 - (j - 3) + 0;
                fill(dc, cx + j, yy, cx + j + 1, yy + 3, fg);
            }
        }
        {
            RECT tr = ir;
            tr.left += 20;
            tr.right -= 20;
            w32_DrawText(dc, label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (*accel)
                w32_DrawText(dc, accel, -1, &tr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        if (it->sub) {
            int ax = ir.right - 10, ay = (ir.top + ir.bottom) / 2, j;
            for (j = 0; j < 4; j++)
                fill(dc, ax + j, ay - 3 + j, ax + j + 1, ay + 4 - j, fg);
        }
    }
}

/* --- tracking ------------------------------------------------------------------------------ */

static void close_from(int level)
{
    while (T.depth > level) {
        T.depth--;
        if (w32_IsWindow(T.w[T.depth]))
            w32_DestroyWindow(T.w[T.depth]);
        T.w[T.depth] = NULL;
    }
}

static void focus_deepest(void)
{
    if (T.depth > 0) {
        w32_SetFocus(T.w[T.depth - 1]);
        w32_SetCapture(T.w[0]);
    }
}

static void open_popup(HMENU m, int x, int y)
{
    int w, h;
    HWND p;

    if (T.depth >= MAX_DEPTH || !m)
        return;
    popup_size(m, &w, &h);
    if (x + w > w32_desktop_w)
        x = w32_desktop_w - w;
    if (y + h > w32_desktop_h)
        y = w32_desktop_h - h;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    T.m[T.depth] = m;
    T.sel[T.depth] = -1;
    p = w32_CreateWindowEx(0, "#menu", "", WS_POPUP, x, y, w, h, T.owner, NULL, NULL, NULL);
    T.w[T.depth++] = p;
    w32_SendMessage(T.owner, WM_INITMENUPOPUP, (WPARAM)m, 0);
    w32_ShowWindow(p, SW_SHOW);
    focus_deepest();
}

static void select_bar(int i)
{
    RECT wr, in;
    HDC dc;
    int w, x;

    if (!T.bar || i < 0 || i >= T.bar->u.menu.n)
        return;
    close_from(0);
    T.bar_sel = i;
    T.owner->u.win.needs_paint = 1;
    w32_InvalidateRect(T.owner, NULL, FALSE);
    dc = w32_GetDC(T.owner);
    x = bar_item_x(dc, T.bar, i, &w);
    w32_ReleaseDC(T.owner, dc);
    w32_GetWindowRect(T.owner, &wr);
    w32_nc_insets(T.owner, &in);
    if (T.bar->u.menu.items[i].sub) {
        open_popup(T.bar->u.menu.items[i].sub, wr.left + in.left + x, wr.top + in.top);
        if (T.keyboard)
            T.sel[0] = -1;
    }
    if (!T.depth) {
        /* a command on the bar itself: nothing to drop */
        w32_SetCapture(NULL);
    }
}

static int next_item(HMENU m, int from, int dir)
{
    int i, k = from;

    for (i = 0; i < m->u.menu.n; i++) {
        k = (k + dir + m->u.menu.n) % m->u.menu.n;
        if (!(m->u.menu.items[k].flags & MF_SEPARATOR))
            return k;
    }
    return from;
}

static void item_rect(int level, int i, RECT *r)
{
    HMENU m = T.m[level];
    int k, y = 3;
    RECT wr;

    w32_GetWindowRect(T.w[level], &wr);
    for (k = 0; k < i; k++)
        y += item_h(&m->u.menu.items[k]);
    r->left = wr.left + 3;
    r->right = wr.right - 3;
    r->top = wr.top + y;
    r->bottom = r->top + item_h(&m->u.menu.items[i]);
}

static void open_sub(int level)
{
    RECT r;
    MenuItem *it;

    if (T.sel[level] < 0)
        return;
    it = &T.m[level]->u.menu.items[T.sel[level]];
    if (!it->sub || (it->flags & MF_GRAYED))
        return;
    close_from(level + 1);
    item_rect(level, T.sel[level], &r);
    open_popup(it->sub, r.right, r.top - 3);
}

static void set_sel(int level, int i)
{
    if (T.sel[level] == i)
        return;
    T.sel[level] = i;
    close_from(level + 1);
    w32_InvalidateRect(T.w[level], NULL, FALSE);
    focus_deepest();
}

static void choose(int level)
{
    MenuItem *it;

    if (T.sel[level] < 0)
        return;
    it = &T.m[level]->u.menu.items[T.sel[level]];
    if (it->flags & (MF_GRAYED | MF_DISABLED | MF_SEPARATOR))
        return;
    if (it->sub) {
        open_sub(level);
        if (T.depth > level + 1)
            set_sel(level + 1, next_item(T.m[level + 1], -1, 1));
        return;
    }
    T.chosen = it->id;
    T.active = 0;
}

/* the item under a screen point: its level and index (-1 none); -2 the bar */
static int hit(int sx, int sy, int *index)
{
    int level, i;

    for (level = T.depth - 1; level >= 0; level--) {
        RECT wr;
        w32_GetWindowRect(T.w[level], &wr);
        if (sx >= wr.left && sx < wr.right && sy >= wr.top && sy < wr.bottom) {
            *index = -1;
            for (i = 0; i < T.m[level]->u.menu.n; i++) {
                RECT r;
                item_rect(level, i, &r);
                if (sy >= r.top && sy < r.bottom && !(T.m[level]->u.menu.items[i].flags & MF_SEPARATOR))
                    *index = i;
            }
            return level;
        }
    }
    *index = w32_menu_bar_hit(T.owner, sx, sy);
    return *index >= 0 ? -2 : -1;
}

static void track_mouse(UINT msg, int sx, int sy)
{
    int index, level = hit(sx, sy, &index);

    if (level == -2) {
        if (msg == WM_LBUTTONDOWN && index == T.bar_sel && T.depth) {
            T.active = 0; /* a second click on the open menu's title closes it */
            return;
        }
        if (index != T.bar_sel || (msg == WM_LBUTTONDOWN && !T.depth)) {
            T.keyboard = 0;
            select_bar(index);
        }
        return;
    }
    if (level < 0) {
        if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN)
            T.active = 0;
        return;
    }
    if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN) {
        set_sel(level, index);
        if (index >= 0 && T.m[level]->u.menu.items[index].sub)
            open_sub(level);
    } else if (msg == WM_LBUTTONUP && index >= 0 && !T.m[level]->u.menu.items[index].sub)
        choose(level);
}

static int mnemonic(HMENU m, int ch)
{
    int i;

    for (i = 0; i < m->u.menu.n; i++) {
        const char *a = strchr(m->u.menu.items[i].text, '&');
        if (a && a[1] && (a[1] | 0x20) == (ch | 0x20))
            return i;
    }
    return -1;
}

static void track_key(WPARAM vk)
{
    int level = T.depth - 1;

    switch (vk) {
    case VK_ESCAPE:
        if (level > 0)
            close_from(level), focus_deepest();
        else
            T.active = 0;
        break;
    case VK_MENU:
    case VK_F10:
        T.active = 0;
        break;
    case VK_UP:
    case VK_DOWN:
        if (level >= 0)
            set_sel(level, next_item(T.m[level], T.sel[level] < 0 && vk == VK_UP ? 0 : T.sel[level],
                                     vk == VK_UP ? -1 : 1));
        break;
    case VK_RIGHT:
        if (level >= 0 && T.sel[level] >= 0 && T.m[level]->u.menu.items[T.sel[level]].sub &&
            !(T.m[level]->u.menu.items[T.sel[level]].flags & MF_GRAYED))
            choose(level);
        else {
            T.keyboard = 1;
            select_bar((T.bar_sel + 1) % T.bar->u.menu.n);
            if (T.depth)
                set_sel(0, next_item(T.m[0], -1, 1));
        }
        break;
    case VK_LEFT:
        if (level > 0)
            close_from(level), focus_deepest();
        else {
            T.keyboard = 1;
            select_bar((T.bar_sel + T.bar->u.menu.n - 1) % T.bar->u.menu.n);
            if (T.depth)
                set_sel(0, next_item(T.m[0], -1, 1));
        }
        break;
    case VK_RETURN:
    case VK_SPACE:
        if (level >= 0)
            choose(level);
        break;
    default:
        if (vk >= 'A' && vk <= 'Z' && level >= 0) {
            int i = mnemonic(T.m[level], (int)vk);
            if (i >= 0) {
                set_sel(level, i);
                choose(level);
            }
        }
        break;
    }
}

LRESULT w32_menu_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        w32_BeginPaint(h, &ps);
        dc = w32_GetDC(h);
        paint_popup(h, dc);
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN: {
        POINT p;
        p.x = (short)LOWORD(lp);
        p.y = (short)HIWORD(lp);
        w32_ClientToScreen(h, &p);
        track_mouse(msg == WM_LBUTTONDBLCLK ? WM_LBUTTONDOWN : msg, p.x, p.y);
        return 0;
    }
    case WM_KEYDOWN:
        track_key(wp);
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

void w32_menu_track(HWND owner, int item, int keyboard, int ch)
{
    MSG m;
    UINT chosen;

    if (T.active || !owner || !owner->u.win.menu)
        return;
    memset(&T, 0, sizeof T);
    T.owner = owner;
    T.bar = owner->u.win.menu;
    T.active = 1;
    T.keyboard = keyboard;
    T.bar_sel = -1;
    T.old_focus = w32_GetFocus();
    w32_SendMessage(owner, WM_INITMENU, (WPARAM)T.bar, 0);
    if (ch) {
        item = mnemonic(T.bar, ch);
        if (item < 0) {
            T.active = 0;
            return;
        }
    }
    select_bar(item < 0 ? 0 : item);
    if (keyboard && T.depth)
        set_sel(0, next_item(T.m[0], -1, 1));
    w32_modal_enter();
    while (T.active) {
        if (!w32_PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            SDL_Delay(5);
            continue;
        }
        if (m.message == WM_QUIT) {
            w32_PostQuitMessage((int)m.wParam);
            break;
        }
        /* keys go to the menu while it is open */
        if ((m.message == WM_KEYDOWN || m.message == WM_CHAR || m.message == WM_KEYUP) &&
            T.depth == 0) {
            if (m.message == WM_KEYDOWN)
                track_key(m.wParam);
            continue;
        }
        w32_DispatchMessage(&m);
    }
    w32_modal_leave();
    T.active = 0;
    close_from(0);
    w32_ReleaseCapture();
    chosen = T.chosen;
    owner->u.win.needs_paint = 1;
    w32_InvalidateRect(owner, NULL, FALSE);
    if (T.old_focus && w32_IsWindow(T.old_focus))
        w32_SetFocus(T.old_focus);
    if (chosen == ID_ABOUT_PORT)
        w32_about_port(owner);
    else if (chosen)
        w32_PostMessage(owner, WM_COMMAND, chosen, 0);
}
