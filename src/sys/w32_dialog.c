/* w32_dialog.c: dialogs and the standard controls, drawn by the port.
 *
 * Dialogs are made from the DIALOG templates in the player's ENDORF95.EXE, as Windows makes
 * them: dialog units are the System font's (8 x 16 pixels for 4 x 8 units), each item becomes
 * a child window of its class, the dialog procedure gets WM_INITDIALOG, and DialogBoxParam
 * runs a modal loop until EndDialog. IsDialogMessage gives the keyboard interface (Tab, the
 * arrows within a group, Enter for the default button, Escape for Cancel), which is also how a
 * gamepad drives them. The controls (buttons, check boxes, radio buttons, group boxes, static
 * text, list boxes with owner drawing, drop-down combo boxes, edit fields, scroll bars) are
 * drawn in the Windows 95 style with the port's font, in the colours the dialog procedure
 * gives through WM_CTLCOLOR*.
 */
#include <SDL.h>

#include "w32_internal.h"
#include "exe.h"

#define FACE RGB(192, 192, 192)
#define SHADOW RGB(128, 128, 128)
#define HILITE RGB(255, 255, 255)
#define DARK RGB(0, 0, 0)
#define SELECTED RGB(0, 0, 128)
#define SCROLL_W 16

static HWND modal_stack[8];
static int nmodal;

/* --- helpers ------------------------------------------------------------------------------- */

int w32_is_control_class(const char *cls)
{
    return !strcasecmp(cls, "button") || !strcasecmp(cls, "static") ||
           !strcasecmp(cls, "listbox") || !strcasecmp(cls, "combobox") ||
           !strcasecmp(cls, "edit") || !strcasecmp(cls, "scrollbar") ||
           !strcasecmp(cls, "#droplist") || !strcasecmp(cls, "#menu");
}

static int cls_is(HWND h, const char *c) { return !strcasecmp(h->u.win.cls, c); }
static int btype(HWND h) { return (int)(h->u.win.style & 0xf); }

static void notify(HWND h, int code)
{
    HWND p = h->u.win.parent;

    if (p)
        w32_SendMessage(p, WM_COMMAND, MAKELONG(h->u.win.id, code), (LPARAM)h);
}

/* the brush the parent gives for a control, the DC set up by it */
static HBRUSH ctl_brush(HWND h, HDC dc, UINT msg)
{
    HWND p = h->u.win.parent;
    HBRUSH b = NULL;

    w32_SetBkColor(dc, msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLOREDIT ? HILITE : FACE);
    w32_SetTextColor(dc, DARK);
    if (p)
        b = (HBRUSH)w32_SendMessage(p, msg, (WPARAM)dc, (LPARAM)h);
    if (!b)
        b = (HBRUSH)w32_DefWindowProc(p, msg, (WPARAM)dc, (LPARAM)h);
    return b;
}

static void fill(HDC dc, int l, int t, int r, int b, COLORREF c)
{
    RECT rc;

    rc.left = l;
    rc.top = t;
    rc.right = r;
    rc.bottom = b;
    w32_fill(dc, &rc, c);
}

static void hline(HDC dc, int x0, int x1, int y, COLORREF c) { fill(dc, x0, y, x1, y + 1, c); }
static void vline(HDC dc, int x, int y0, int y1, COLORREF c) { fill(dc, x, y0, x + 1, y1, c); }

/* the Windows 95 edges: raised (a button) or sunken (a field) */
void w32_frame3d(HDC dc, const RECT *r, int sunken)
{
    int l = r->left, t = r->top, rr = r->right - 1, b = r->bottom - 1;

    if (rr <= l || b <= t)
        return;
    if (!sunken) {
        hline(dc, l, rr, t, HILITE);
        vline(dc, l, t, b, HILITE);
        hline(dc, l, rr + 1, b, DARK);
        vline(dc, rr, t, b + 1, DARK);
        hline(dc, l + 1, rr, b - 1, SHADOW);
        vline(dc, rr - 1, t + 1, b, SHADOW);
    } else {
        hline(dc, l, rr, t, SHADOW);
        vline(dc, l, t, b, SHADOW);
        hline(dc, l + 1, rr - 1, t + 1, DARK);
        vline(dc, l + 1, t + 1, b - 1, DARK);
        hline(dc, l, rr + 1, b, HILITE);
        vline(dc, rr, t, b + 1, HILITE);
        hline(dc, l + 1, rr, b - 1, FACE);
        vline(dc, rr - 1, t + 1, b, FACE);
    }
}

static void focus_rect(HDC dc, int l, int t, int r, int b)
{
    int x, y;

    for (x = l; x < r; x += 2) {
        fill(dc, x, t, x + 1, t + 1, DARK);
        fill(dc, x, b - 1, x + 1, b, DARK);
    }
    for (y = t; y < b; y += 2) {
        fill(dc, l, y, l + 1, y + 1, DARK);
        fill(dc, r - 1, y, r, y + 1, DARK);
    }
}

static void arrow(HDC dc, int cx, int cy, int dir, COLORREF c)
{
    int i;

    for (i = 0; i < 4; i++)
        switch (dir) {
        case 0: hline(dc, cx - 3 + i, cx + 4 - i, cy - 2 + i, c); break;  /* down */
        case 1: hline(dc, cx - 3 + i, cx + 4 - i, cy + 1 - i, c); break;  /* up */
        case 2: vline(dc, cx + 1 - i, cy - 3 + i, cy + 4 - i, c); break;  /* left */
        case 3: vline(dc, cx - 2 + i, cy - 3 + i, cy + 4 - i, c); break;  /* right */
        }
}

static HDC control_dc(HWND h)
{
    HDC dc = w32_GetDC(h);

    if (h->u.win.font)
        w32_SelectObject(dc, h->u.win.font);
    return dc;
}

static void text_in(HDC dc, const char *text, RECT *r, UINT fmt)
{
    w32_DrawText(dc, text, -1, r, fmt);
}

/* --- buttons ------------------------------------------------------------------------------- */

static int is_focus(HWND h) { return w32_GetFocus() == h; }

static void paint_button(HWND h, HDC dc)
{
    RECT r, t;
    int type = btype(h);
    const char *text = h->u.win.text ? h->u.win.text : "";

    w32_GetClientRect(h, &r);
    if (type == BS_OWNERDRAW) {
        DRAWITEMSTRUCT dis;
        memset(&dis, 0, sizeof dis);
        dis.CtlType = ODT_BUTTON;
        dis.CtlID = (UINT)h->u.win.id;
        dis.itemAction = ODA_DRAWENTIRE;
        dis.itemState = (h->u.win.pushed ? ODS_SELECTED : 0) | (is_focus(h) ? ODS_FOCUS : 0) |
                        (h->u.win.disabled ? ODS_DISABLED : 0);
        dis.hwndItem = h;
        dis.hDC = dc;
        dis.rcItem = r;
        w32_SendMessage(h->u.win.parent, WM_DRAWITEM, (WPARAM)h->u.win.id, (LPARAM)&dis);
        return;
    }
    if (type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON) {
        int def = type == BS_DEFPUSHBUTTON || is_focus(h);
        ctl_brush(h, dc, WM_CTLCOLORBTN);
        fill(dc, r.left, r.top, r.right, r.bottom, FACE);
        if (def) {
            RECT b = r;
            hline(dc, r.left, r.right, r.top, DARK);
            hline(dc, r.left, r.right, r.bottom - 1, DARK);
            vline(dc, r.left, r.top, r.bottom, DARK);
            vline(dc, r.right - 1, r.top, r.bottom, DARK);
            b.left++, b.top++, b.right--, b.bottom--;
            if (h->u.win.pushed) {
                hline(dc, b.left, b.right, b.top, SHADOW);
                hline(dc, b.left, b.right, b.bottom - 1, SHADOW);
                vline(dc, b.left, b.top, b.bottom, SHADOW);
                vline(dc, b.right - 1, b.top, b.bottom, SHADOW);
            } else
                w32_frame3d(dc, &b, 0);
        } else
            w32_frame3d(dc, &r, h->u.win.pushed);
        t = r;
        if (h->u.win.pushed)
            w32_OffsetRect(&t, 1, 1);
        w32_SetBkMode(dc, TRANSPARENT);
        w32_SetTextColor(dc, h->u.win.disabled ? SHADOW : DARK);
        text_in(dc, text, &t, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (is_focus(h))
            focus_rect(dc, r.left + 4, r.top + 4, r.right - 4, r.bottom - 4);
        return;
    }
    if (type == BS_GROUPBOX) {
        HBRUSH b = ctl_brush(h, dc, WM_CTLCOLORSTATIC);
        int lh = w32_line_height(dc), tw = w32_text_width(dc, text, -1), y = r.top + lh / 2;
        RECT f;
        f.left = r.left;
        f.top = y;
        f.right = r.right;
        f.bottom = r.bottom;
        /* the etched frame */
        hline(dc, f.left, f.right - 1, f.top, SHADOW);
        vline(dc, f.left, f.top, f.bottom - 1, SHADOW);
        hline(dc, f.left, f.right - 1, f.bottom - 2, SHADOW);
        vline(dc, f.right - 2, f.top, f.bottom - 1, SHADOW);
        hline(dc, f.left + 1, f.right - 2, f.top + 1, HILITE);
        vline(dc, f.left + 1, f.top + 1, f.bottom - 2, HILITE);
        hline(dc, f.left, f.right, f.bottom - 1, HILITE);
        vline(dc, f.right - 1, f.top, f.bottom, HILITE);
        if (*text) {
            t.left = r.left + 8;
            t.top = r.top;
            t.right = t.left + tw + 4;
            t.bottom = r.top + lh;
            if (b)
                w32_FillRect(dc, &t, b);
            t.left += 2;
            w32_SetBkMode(dc, TRANSPARENT);
            w32_SetTextColor(dc, h->u.win.disabled ? SHADOW : DARK);
            text_in(dc, text, &t, DT_LEFT | DT_TOP | DT_SINGLELINE);
        }
        return;
    }
    /* check boxes and radio buttons */
    {
        HBRUSH b = ctl_brush(h, dc, WM_CTLCOLORSTATIC);
        int radio = type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON;
        int left = (h->u.win.style & BS_LEFTTEXT) != 0;
        int bx = left ? r.right - 13 : r.left, by = (r.top + r.bottom - 13) / 2;
        RECT box;
        COLORREF fg = h->u.win.disabled ? SHADOW : DARK;

        if (b)
            w32_FillRect(dc, &r, b);
        box.left = bx;
        box.top = by;
        box.right = bx + 13;
        box.bottom = by + 13;
        if (radio) {
            static const char *shape[12] = {
                "    ssss    ", "  ss    hh  ", " s ddddddh  ", " sd      dh ",
                "sd        dh", "sd        dh", "sd        dh", "sd        dh",
                " sd      dh ", " sddddddddh ", "  hhhhhhhh  ", "            "};
            int x, y;
            for (y = 0; y < 12; y++)
                for (x = 0; x < 12; x++) {
                    char c = shape[y][x];
                    int inside = y >= 2 && y <= 9 && x >= 2 && x <= 9 &&
                                 !((y == 2 || y == 9) && (x == 2 || x == 9));
                    if (c == 's')
                        fill(dc, bx + x, by + y, bx + x + 1, by + y + 1, SHADOW);
                    else if (c == 'h')
                        fill(dc, bx + x, by + y, bx + x + 1, by + y + 1, HILITE);
                    else if (c == 'd')
                        fill(dc, bx + x, by + y, bx + x + 1, by + y + 1, DARK);
                    else if (inside)
                        fill(dc, bx + x, by + y, bx + x + 1, by + y + 1,
                             h->u.win.pushed ? FACE : HILITE);
                }
            if (h->u.win.check)
                fill(dc, bx + 4, by + 4, bx + 8, by + 8, fg);
        } else {
            fill(dc, box.left, box.top, box.right, box.bottom, h->u.win.pushed ? FACE : HILITE);
            w32_frame3d(dc, &box, 1);
            if (h->u.win.check) {
                int i;
                for (i = 0; i < 7; i++) {
                    int x = bx + 3 + i, y = i < 2 ? by + 7 + i : by + 9 - (i - 2);
                    vline(dc, x, y - 2, y + 1, fg);
                }
            }
        }
        t = r;
        if (left)
            t.right = bx - 3;
        else
            t.left = bx + 17;
        w32_SetBkMode(dc, TRANSPARENT);
        w32_SetTextColor(dc, fg);
        text_in(dc, text, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (is_focus(h)) {
            int tw = w32_text_width(dc, text, -1), lh = w32_line_height(dc);
            int ty = (t.top + t.bottom - lh) / 2;
            focus_rect(dc, t.left - 1, ty, t.left + tw + 1, ty + lh);
        }
    }
}

/* the radio buttons of the group the button is in */
static void group_of(HWND h, HWND *out, int *n)
{
    HWND p = h->u.win.parent, c, all[128];
    int na = 0, i, start = 0, me = -1;

    *n = 0;
    for (c = w32_next_window(NULL); c; c = w32_next_window(c))
        if ((c->u.win.style & WS_CHILD) && c->u.win.parent == p && na < 128)
            all[na++] = c;
    /* creation order */
    for (i = 1; i < na; i++) {
        HWND t = all[i];
        int j = i;
        while (j > 0 && all[j - 1]->u.win.seq > t->u.win.seq) {
            all[j] = all[j - 1];
            j--;
        }
        all[j] = t;
    }
    for (i = 0; i < na; i++) {
        if (all[i]->u.win.style & WS_GROUP)
            start = i;
        if (all[i] == h) {
            me = i;
            break;
        }
    }
    if (me < 0)
        return;
    for (i = start; i < na; i++) {
        if (i > start && (all[i]->u.win.style & WS_GROUP))
            break;
        out[(*n)++] = all[i];
    }
}

static void click(HWND h)
{
    int type = btype(h);

    if (type == BS_AUTOCHECKBOX)
        h->u.win.check = !h->u.win.check;
    else if (type == BS_AUTO3STATE)
        h->u.win.check = (h->u.win.check + 1) % 3;
    else if (type == BS_AUTORADIOBUTTON) {
        HWND g[128];
        int n, i;
        group_of(h, g, &n);
        for (i = 0; i < n; i++)
            if (g[i] != h && cls_is(g[i], "button") && btype(g[i]) == BS_AUTORADIOBUTTON &&
                g[i]->u.win.check) {
                g[i]->u.win.check = 0;
                w32_InvalidateRect(g[i], NULL, TRUE);
            }
        h->u.win.check = 1;
    }
    w32_InvalidateRect(h, NULL, TRUE);
    notify(h, BN_CLICKED);
}

static LRESULT button_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int type = btype(h);

    switch (msg) {
    case WM_GETDLGCODE:
        if (type == BS_PUSHBUTTON)
            return DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON;
        if (type == BS_DEFPUSHBUTTON)
            return DLGC_BUTTON | DLGC_DEFPUSHBUTTON;
        if (type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON)
            return DLGC_BUTTON | DLGC_RADIOBUTTON;
        if (type == BS_GROUPBOX)
            return DLGC_STATIC;
        return DLGC_BUTTON;
    case BM_GETCHECK:
        return h->u.win.check;
    case BM_SETCHECK:
        if (h->u.win.check != (int)wp) {
            h->u.win.check = (int)wp;
            w32_InvalidateRect(h, NULL, TRUE);
        }
        return 0;
    case BM_GETSTATE:
        return h->u.win.check | (h->u.win.pushed ? BST_PUSHED : 0) | (is_focus(h) ? BST_FOCUS : 0);
    case BM_SETSTATE:
        h->u.win.pushed = wp != 0;
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case BM_SETSTYLE:
        h->u.win.style = (h->u.win.style & ~0xffffu) | (DWORD)(wp & 0xffff);
        if (lp)
            w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case BM_CLICK:
        click(h);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        if (type == BS_GROUPBOX)
            return 0;
        h->u.win.pushed = 1;
        w32_SetCapture(h);
        if (type != BS_OWNERDRAW)
            w32_SetFocus(h);
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_LBUTTONUP:
        if (h->u.win.pushed) {
            RECT r;
            POINT p;
            w32_ReleaseCapture();
            h->u.win.pushed = 0;
            w32_InvalidateRect(h, NULL, TRUE);
            w32_GetClientRect(h, &r);
            p.x = (short)LOWORD(lp);
            p.y = (short)HIWORD(lp);
            if (p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom)
                click(h);
        }
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_SPACE && type != BS_GROUPBOX) {
            h->u.win.pushed = 1;
            w32_InvalidateRect(h, NULL, TRUE);
        }
        return 0;
    case WM_KEYUP:
        if (wp == VK_SPACE && h->u.win.pushed) {
            h->u.win.pushed = 0;
            click(h);
        }
        return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        if (msg == WM_KILLFOCUS && h->u.win.pushed) {
            h->u.win.pushed = 0;
        }
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        w32_BeginPaint(h, &ps);
        dc = control_dc(h);
        paint_button(h, dc);
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- static controls ----------------------------------------------------------------------- */

static LRESULT static_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_GETDLGCODE:
        return DLGC_STATIC;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        RECT r;
        int type = (int)(h->u.win.style & 0x1f);
        HBRUSH b;
        UINT fmt = DT_WORDBREAK;

        w32_BeginPaint(h, &ps);
        dc = control_dc(h);
        w32_GetClientRect(h, &r);
        switch (type) {
        case SS_BLACKRECT:
        case SS_GRAYRECT:
        case SS_WHITERECT:
            w32_fill(dc, &r, type == SS_BLACKRECT ? DARK : type == SS_GRAYRECT ? SHADOW : HILITE);
            break;
        case SS_BLACKFRAME:
        case SS_GRAYFRAME:
        case SS_WHITEFRAME: {
            COLORREF c = type == SS_BLACKFRAME ? DARK : type == SS_GRAYFRAME ? SHADOW : HILITE;
            hline(dc, r.left, r.right, r.top, c);
            hline(dc, r.left, r.right, r.bottom - 1, c);
            vline(dc, r.left, r.top, r.bottom, c);
            vline(dc, r.right - 1, r.top, r.bottom, c);
            break;
        }
        case SS_ICON:
            b = ctl_brush(h, dc, WM_CTLCOLORSTATIC);
            if (b)
                w32_FillRect(dc, &r, b);
            w32_DrawIcon(dc, 0, 0, w32_LoadIcon(NULL, h->u.win.text));
            break;
        default:
            b = ctl_brush(h, dc, WM_CTLCOLORSTATIC);
            if (b)
                w32_FillRect(dc, &r, b);
            if (type == SS_CENTER)
                fmt |= DT_CENTER;
            else if (type == SS_RIGHT)
                fmt |= DT_RIGHT;
            else if (type == SS_SIMPLE || type == SS_LEFTNOWORDWRAP)
                fmt = DT_SINGLELINE;
            if (h->u.win.style & SS_NOPREFIX)
                fmt |= DT_NOPREFIX;
            if (h->u.win.disabled)
                w32_SetTextColor(dc, SHADOW);
            {
                /* the port's font is wider than Windows' dialog fonts: text that would not fit
                 * the control is drawn in the small font instead of being cut off */
                static HFONT small;
                RECT need = r;
                HFONT old = NULL;
                w32_DrawText(dc, h->u.win.text ? h->u.win.text : "", -1, &need,
                             fmt | DT_CALCRECT);
                if (need.bottom > r.bottom && !(fmt & DT_SINGLELINE)) {
                    if (!small)
                        small = w32_CreateFont(-10, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0,
                                               "");
                    old = (HFONT)w32_SelectObject(dc, small);
                }
                text_in(dc, h->u.win.text ? h->u.win.text : "", &r, fmt);
                if (old)
                    w32_SelectObject(dc, old);
            }
            break;
        }
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- list boxes ---------------------------------------------------------------------------- */

static int owner_drawn(HWND h)
{
    return (h->u.win.style & (LBS_OWNERDRAWFIXED | LBS_OWNERDRAWVARIABLE)) != 0;
}

static int has_strings(HWND h)
{
    return !owner_drawn(h) || (h->u.win.style & LBS_HASSTRINGS);
}

static int item_height(HWND h)
{
    if (h->u.win.item_h <= 0) {
        HDC dc = control_dc(h);
        h->u.win.item_h = w32_line_height(dc);
        w32_ReleaseDC(h, dc);
    }
    return h->u.win.item_h;
}

static int visible_items(HWND h)
{
    RECT r;
    int n;

    w32_GetClientRect(h, &r);
    n = (r.bottom - r.top) / item_height(h);
    return n < 1 ? 1 : n;
}

static int has_scroll(HWND h)
{
    return (h->u.win.style & WS_VSCROLL) && h->u.win.nitems > visible_items(h);
}

static void list_free(HWND h)
{
    int i;

    for (i = 0; i < h->u.win.nitems; i++)
        free(h->u.win.items[i].text);
    h->u.win.nitems = 0;
    h->u.win.cursel = -1;
    h->u.win.top = 0;
}

static int list_insert(HWND h, int at, LPARAM lp, int sorted)
{
    const char *s = has_strings(h) ? (const char *)lp : "";
    int i;

    if (sorted && has_strings(h)) {
        for (at = 0; at < h->u.win.nitems; at++)
            if (strcasecmp(h->u.win.items[at].text, s) > 0)
                break;
    } else if (at < 0 || at > h->u.win.nitems)
        at = h->u.win.nitems;
    h->u.win.items =
        (ListItem *)realloc(h->u.win.items, (h->u.win.nitems + 1) * sizeof(ListItem));
    memmove(&h->u.win.items[at + 1], &h->u.win.items[at],
            (h->u.win.nitems - at) * sizeof(ListItem));
    h->u.win.items[at].text = strdup(s ? s : "");
    h->u.win.items[at].data = has_strings(h) ? 0 : lp;
    h->u.win.nitems++;
    if (h->u.win.cursel >= at)
        h->u.win.cursel++;
    for (i = 0; i < 0; i++)
        ;
    w32_InvalidateRect(h, NULL, TRUE);
    return at;
}

static int list_find(HWND h, int start, const char *s, int exact)
{
    int i, n = h->u.win.nitems;

    for (i = 0; i < n; i++) {
        int k = (start + 1 + i) % n;
        const char *t = h->u.win.items[k].text;
        if (exact ? !strcasecmp(t, s) : !strncasecmp(t, s, strlen(s)))
            return k;
    }
    return -1;
}

static void list_show(HWND h, int i)
{
    int vis = visible_items(h);

    if (i < 0)
        return;
    if (i < h->u.win.top)
        h->u.win.top = i;
    else if (i >= h->u.win.top + vis)
        h->u.win.top = i - vis + 1;
    if (h->u.win.top > h->u.win.nitems - vis)
        h->u.win.top = h->u.win.nitems - vis;
    if (h->u.win.top < 0)
        h->u.win.top = 0;
}

static void combo_pick(HWND combo, int i, int ok);

static void list_select(HWND h, int i, int notify_it)
{
    if (i >= h->u.win.nitems)
        i = h->u.win.nitems - 1;
    if (i < 0 && h->u.win.nitems)
        i = 0;
    if (i == h->u.win.cursel)
        return;
    h->u.win.cursel = i;
    list_show(h, i);
    w32_InvalidateRect(h, NULL, TRUE);
    if (notify_it && (h->u.win.style & LBS_NOTIFY) && !cls_is(h, "#droplist"))
        notify(h, LBN_SELCHANGE);
}

static void paint_scrollbar_v(HDC dc, int x, int t, int b, int pos, int range, int page)
{
    RECT r;
    int len = b - t - 2 * SCROLL_W, th, ty;

    fill(dc, x, t, x + SCROLL_W, b, RGB(224, 224, 224));
    r.left = x;
    r.right = x + SCROLL_W;
    r.top = t;
    r.bottom = t + SCROLL_W;
    fill(dc, r.left, r.top, r.right, r.bottom, FACE);
    w32_frame3d(dc, &r, 0);
    arrow(dc, x + 7, t + 8, 1, DARK);
    r.top = b - SCROLL_W;
    r.bottom = b;
    fill(dc, r.left, r.top, r.right, r.bottom, FACE);
    w32_frame3d(dc, &r, 0);
    arrow(dc, x + 7, b - 8, 0, DARK);
    if (range <= 0 || len <= 8)
        return;
    th = page > 0 ? len * page / (range + page) : 8;
    if (th < 8)
        th = 8;
    ty = t + SCROLL_W + (len - th) * pos / range;
    r.top = ty;
    r.bottom = ty + th;
    fill(dc, r.left, r.top, r.right, r.bottom, FACE);
    w32_frame3d(dc, &r, 0);
}

static void paint_list(HWND h, HDC dc)
{
    RECT r, ir;
    HBRUSH b = ctl_brush(h, dc, WM_CTLCOLORLISTBOX);
    COLORREF bk = HILITE;
    int i, ih = item_height(h), w, y;
    int scroll = has_scroll(h);

    w32_GetClientRect(h, &r);
    w = r.right - (scroll ? SCROLL_W : 0);
    ir = r;
    ir.right = w;
    if (b)
        w32_FillRect(dc, &ir, b);
    if (b && !b->u.brush.null)
        bk = b->u.brush.colour;
    for (i = h->u.win.top, y = 0; i < h->u.win.nitems && y < r.bottom; i++, y += ih) {
        int sel = i == h->u.win.cursel;
        ir.left = 0;
        ir.top = y;
        ir.right = w;
        ir.bottom = y + ih;
        if (owner_drawn(h)) {
            DRAWITEMSTRUCT dis;
            memset(&dis, 0, sizeof dis);
            dis.CtlType = ODT_LISTBOX;
            dis.CtlID = (UINT)h->u.win.id;
            dis.itemID = (UINT)i;
            dis.itemAction = ODA_DRAWENTIRE;
            dis.itemState = (sel ? ODS_SELECTED : 0) | (sel && is_focus(h) ? ODS_FOCUS : 0);
            dis.hwndItem = h;
            dis.hDC = dc;
            dis.rcItem = ir;
            dis.itemData = (DWORD_PTR)h->u.win.items[i].data;
            w32_SendMessage(h->u.win.parent, WM_DRAWITEM, (WPARAM)h->u.win.id, (LPARAM)&dis);
        } else {
            RECT tr = ir;
            w32_fill(dc, &ir, sel ? SELECTED : bk);
            w32_SetBkMode(dc, TRANSPARENT);
            w32_SetTextColor(dc, sel ? HILITE : DARK);
            tr.left += 2;
            text_in(dc, h->u.win.items[i].text, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (sel && is_focus(h))
                focus_rect(dc, ir.left, ir.top, ir.right, ir.bottom);
        }
    }
    if (scroll)
        paint_scrollbar_v(dc, w, 0, r.bottom, h->u.win.top,
                          h->u.win.nitems - visible_items(h), visible_items(h));
}

static LRESULT list_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int i;
    int sorted = (h->u.win.style & LBS_SORT) != 0;

    switch (msg) {
    case WM_CREATE:
        if (owner_drawn(h)) {
            MEASUREITEMSTRUCT mis;
            HDC dc = control_dc(h);
            memset(&mis, 0, sizeof mis);
            mis.CtlType = ODT_LISTBOX;
            mis.CtlID = (UINT)h->u.win.id;
            mis.itemHeight = (UINT)w32_line_height(dc);
            mis.itemWidth = (UINT)h->u.win.w;
            w32_ReleaseDC(h, dc);
            w32_SendMessage(h->u.win.parent, WM_MEASUREITEM, (WPARAM)h->u.win.id, (LPARAM)&mis);
            h->u.win.item_h = (int)mis.itemHeight;
        }
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case LB_ADDSTRING:
        return list_insert(h, -1, lp, sorted);
    case LB_INSERTSTRING:
        return list_insert(h, (int)wp, lp, 0);
    case LB_DELETESTRING:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return LB_ERR;
        free(h->u.win.items[wp].text);
        memmove(&h->u.win.items[wp], &h->u.win.items[wp + 1],
                (h->u.win.nitems - (int)wp - 1) * sizeof(ListItem));
        h->u.win.nitems--;
        if (h->u.win.cursel == (int)wp)
            h->u.win.cursel = -1;
        else if (h->u.win.cursel > (int)wp)
            h->u.win.cursel--;
        list_show(h, h->u.win.top);
        w32_InvalidateRect(h, NULL, TRUE);
        return h->u.win.nitems;
    case LB_RESETCONTENT:
        list_free(h);
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case LB_DIR: {
        char **names;
        int n = w32_list_dir((const char *)lp, &names);
        for (i = 0; i < n; i++) {
            list_insert(h, -1, (LPARAM)names[i], 1);
            free(names[i]);
        }
        free(names);
        return h->u.win.nitems ? h->u.win.nitems - 1 : LB_ERR;
    }
    case LB_GETCOUNT:
        return h->u.win.nitems;
    case LB_GETTEXT:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return LB_ERR;
        if (!has_strings(h)) {
            *(LPARAM *)lp = h->u.win.items[wp].data;
            return sizeof(LPARAM);
        }
        strcpy((char *)lp, h->u.win.items[wp].text);
        return (LRESULT)strlen((char *)lp);
    case LB_GETTEXTLEN:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return LB_ERR;
        return (LRESULT)strlen(h->u.win.items[wp].text);
    case LB_SETCURSEL:
        list_select(h, (int)wp < h->u.win.nitems ? (int)wp : -1, 0);
        if ((int)wp < 0)
            h->u.win.cursel = -1;
        return h->u.win.cursel;
    case LB_GETCURSEL:
        return h->u.win.cursel;
    case LB_GETITEMDATA:
        return (int)wp >= 0 && (int)wp < h->u.win.nitems ? h->u.win.items[wp].data : LB_ERR;
    case LB_SETITEMDATA:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return LB_ERR;
        h->u.win.items[wp].data = lp;
        return 0;
    case LB_FINDSTRING:
    case LB_FINDSTRINGEXACT:
        return list_find(h, (int)wp, (const char *)lp, msg == LB_FINDSTRINGEXACT);
    case LB_SELECTSTRING:
        i = list_find(h, (int)wp, (const char *)lp, 0);
        if (i >= 0)
            list_select(h, i, 0);
        return i;
    case LB_GETTOPINDEX:
        return h->u.win.top;
    case LB_SETTOPINDEX:
        h->u.win.top = (int)wp;
        list_show(h, h->u.win.top);
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case LB_GETITEMHEIGHT:
        return item_height(h);
    case LB_SETITEMHEIGHT:
        h->u.win.item_h = (int)LOWORD(lp);
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_KEYDOWN: {
        int vis = visible_items(h), sel = h->u.win.cursel;
        switch (wp) {
        case VK_UP: case VK_LEFT: sel = sel < 0 ? 0 : sel - 1; break;
        case VK_DOWN: case VK_RIGHT: sel = sel + 1; break;
        case VK_PRIOR: sel -= vis - 1; break;
        case VK_NEXT: sel = (sel < 0 ? 0 : sel) + vis - 1; break;
        case VK_HOME: sel = 0; break;
        case VK_END: sel = h->u.win.nitems - 1; break;
        case VK_RETURN:
            if (h->u.win.list)
                combo_pick(h->u.win.list, h->u.win.cursel, 1);
            return 0;
        case VK_ESCAPE:
            if (h->u.win.list)
                combo_pick(h->u.win.list, -1, 0);
            return 0;
        default:
            return 0;
        }
        if (sel < 0)
            sel = 0;
        list_select(h, sel, 1);
        return 0;
    }
    case WM_CHAR:
        if (has_strings(h) && wp > ' ') {
            char s[2];
            s[0] = (char)wp;
            s[1] = 0;
            i = list_find(h, h->u.win.cursel, s, 0);
            if (i >= 0)
                list_select(h, i, 1);
        }
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        RECT r;
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        w32_GetClientRect(h, &r);
        if (!h->u.win.list)
            w32_SetFocus(h);
        if (has_scroll(h) && x >= r.right - SCROLL_W) {
            int vis = visible_items(h);
            if (y < SCROLL_W)
                h->u.win.top--;
            else if (y >= r.bottom - SCROLL_W)
                h->u.win.top++;
            else if (y < r.bottom / 2)
                h->u.win.top -= vis;
            else
                h->u.win.top += vis;
            list_show(h, h->u.win.top);
            w32_InvalidateRect(h, NULL, TRUE);
            return 0;
        }
        i = h->u.win.top + y / item_height(h);
        if (i >= 0 && i < h->u.win.nitems) {
            list_select(h, i, 1);
            if (h->u.win.list)
                combo_pick(h->u.win.list, i, 1);
            else if (msg == WM_LBUTTONDBLCLK && (h->u.win.style & LBS_NOTIFY))
                notify(h, LBN_DBLCLK);
        }
        return 0;
    }
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        w32_InvalidateRect(h, NULL, TRUE);
        if (h->u.win.style & LBS_NOTIFY)
            notify(h, msg == WM_SETFOCUS ? LBN_SETFOCUS : LBN_KILLFOCUS);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        w32_BeginPaint(h, &ps);
        dc = control_dc(h);
        paint_list(h, dc);
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        list_free(h);
        return 0;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- combo boxes: a field and a list that drops down --------------------------------------- */

static int field_height(HWND h)
{
    HDC dc = control_dc(h);
    int lh = w32_line_height(dc);

    w32_ReleaseDC(h, dc);
    return lh + 6;
}

static void combo_close(HWND combo)
{
    if (combo->u.win.list) {
        HWND l = combo->u.win.list;
        combo->u.win.list = NULL;
        combo->u.win.dropped = 0;
        w32_DestroyWindow(l);
        notify(combo, CBN_CLOSEUP);
        w32_InvalidateRect(combo, NULL, TRUE);
    }
}

static void combo_pick(HWND combo, int i, int ok)
{
    int changed = ok && i >= 0 && i != combo->u.win.cursel;

    if (ok && i >= 0)
        combo->u.win.cursel = i;
    combo_close(combo);
    w32_SetFocus(combo);
    if (changed)
        notify(combo, CBN_SELCHANGE);
    notify(combo, ok ? CBN_SELENDOK : CBN_SELENDCANCEL);
}

static void combo_drop(HWND combo)
{
    RECT r;
    HWND l;
    int i, ih, n, height;

    if (combo->u.win.list || !combo->u.win.nitems)
        return;
    notify(combo, CBN_DROPDOWN);
    w32_GetWindowRect(combo, &r);
    n = combo->u.win.nitems;
    ih = field_height(combo) - 6;
    height = combo->u.win.smax > ih ? combo->u.win.smax : ih * (n < 8 ? n : 8);
    if (height > ih * n + 2)
        height = ih * n + 2;
    l = w32_CreateWindowEx(0, "#droplist", "", WS_POPUP | WS_BORDER | WS_VSCROLL, r.left,
                           r.bottom, r.right - r.left, height, combo, NULL, NULL, NULL);
    if (!l)
        return;
    l->u.win.font = combo->u.win.font;
    l->u.win.item_h = ih;
    for (i = 0; i < n; i++)
        list_insert(l, -1, (LPARAM)combo->u.win.items[i].text, 0);
    l->u.win.cursel = combo->u.win.cursel;
    list_show(l, l->u.win.cursel);
    l->u.win.list = combo;
    combo->u.win.list = l;
    combo->u.win.dropped = 1;
    w32_ShowWindow(l, SW_SHOW);
    w32_SetFocus(l);
}

/* a click anywhere but on the dropped list closes it */
void w32_close_droplists(HWND clicked)
{
    HWND h;

    for (h = w32_next_window(NULL); h; h = w32_next_window(h))
        if (cls_is(h, "combobox") && h->u.win.list && clicked != h->u.win.list &&
            clicked != h) {
            combo_pick(h, -1, 0);
            return;
        }
}

static void paint_combo(HWND h, HDC dc)
{
    RECT r, f;
    HBRUSH b = ctl_brush(h, dc, WM_CTLCOLOREDIT);
    int focus = is_focus(h);

    w32_GetClientRect(h, &r);
    f = r;
    w32_fill(dc, &f, HILITE);
    if (b && !b->u.brush.null)
        w32_FillRect(dc, &f, b);
    w32_frame3d(dc, &f, 1);
    f.left += 2;
    f.top += 2;
    f.right -= 2;
    f.bottom -= 2;
    {
        RECT btn = f, t = f;
        btn.left = f.right - SCROLL_W;
        fill(dc, btn.left, btn.top, btn.right, btn.bottom, FACE);
        w32_frame3d(dc, &btn, h->u.win.dropped);
        arrow(dc, (btn.left + btn.right) / 2 - 1, (btn.top + btn.bottom) / 2, 0, DARK);
        t.right = btn.left - 1;
        if (h->u.win.cursel >= 0 && h->u.win.cursel < h->u.win.nitems) {
            RECT tt = t;
            if (focus) {
                w32_fill(dc, &t, SELECTED);
                w32_SetTextColor(dc, HILITE);
            } else
                w32_SetTextColor(dc, h->u.win.disabled ? SHADOW : DARK);
            w32_SetBkMode(dc, TRANSPARENT);
            tt.left += 2;
            text_in(dc, h->u.win.items[h->u.win.cursel].text, &tt,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
        if (focus)
            focus_rect(dc, t.left, t.top, t.right, t.bottom);
    }
}

static LRESULT combo_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int i;

    switch (msg) {
    case WM_CREATE: {
        int fh = field_height(h);
        h->u.win.smax = h->u.win.h - fh; /* the list's height */
        h->u.win.h = fh;
        return 0;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case CB_ADDSTRING:
        return list_insert(h, -1, lp, (h->u.win.style & CBS_SORT) != 0);
    case CB_INSERTSTRING:
        return list_insert(h, (int)wp, lp, 0);
    case CB_DELETESTRING:
        return list_proc(h, LB_DELETESTRING, wp, lp);
    case CB_RESETCONTENT:
        list_free(h);
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case CB_GETCOUNT:
        return h->u.win.nitems;
    case CB_GETCURSEL:
        return h->u.win.cursel;
    case CB_SETCURSEL:
        h->u.win.cursel = (int)wp >= 0 && (int)wp < h->u.win.nitems ? (int)wp : -1;
        w32_InvalidateRect(h, NULL, TRUE);
        return h->u.win.cursel;
    case CB_GETLBTEXT:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return CB_ERR;
        strcpy((char *)lp, h->u.win.items[wp].text);
        return (LRESULT)strlen((char *)lp);
    case CB_GETLBTEXTLEN:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return CB_ERR;
        return (LRESULT)strlen(h->u.win.items[wp].text);
    case CB_GETITEMDATA:
        return (int)wp >= 0 && (int)wp < h->u.win.nitems ? h->u.win.items[wp].data : CB_ERR;
    case CB_SETITEMDATA:
        if ((int)wp < 0 || (int)wp >= h->u.win.nitems)
            return CB_ERR;
        h->u.win.items[wp].data = lp;
        return 0;
    case CB_FINDSTRING:
    case CB_FINDSTRINGEXACT:
        return list_find(h, (int)wp, (const char *)lp, msg == CB_FINDSTRINGEXACT);
    case CB_SELECTSTRING:
        i = list_find(h, (int)wp, (const char *)lp, 0);
        if (i >= 0) {
            h->u.win.cursel = i;
            w32_InvalidateRect(h, NULL, TRUE);
        }
        return i;
    case CB_SHOWDROPDOWN:
        if (wp)
            combo_drop(h);
        else
            combo_close(h);
        return 1;
    case CB_GETDROPPEDSTATE:
        return h->u.win.dropped;
    case WM_KEYDOWN:
        i = h->u.win.cursel;
        switch (wp) {
        case VK_UP: case VK_LEFT: i = i <= 0 ? 0 : i - 1; break;
        case VK_DOWN: case VK_RIGHT: i = i + 1 < h->u.win.nitems ? i + 1 : i; break;
        case VK_HOME: i = 0; break;
        case VK_END: i = h->u.win.nitems - 1; break;
        case VK_F4: combo_drop(h); return 0;
        default: return 0;
        }
        if (i != h->u.win.cursel && i >= 0) {
            h->u.win.cursel = i;
            w32_InvalidateRect(h, NULL, TRUE);
            notify(h, CBN_SELCHANGE);
            notify(h, CBN_SELENDOK);
        }
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        w32_SetFocus(h);
        if (h->u.win.dropped)
            combo_pick(h, -1, 0);
        else
            combo_drop(h);
        return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        w32_BeginPaint(h, &ps);
        dc = control_dc(h);
        paint_combo(h, dc);
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        list_free(h);
        return 0;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- edit fields --------------------------------------------------------------------------- */

static LRESULT edit_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    size_t n;

    switch (msg) {
    case WM_GETDLGCODE:
        return DLGC_WANTCHARS | DLGC_HASSETSEL | DLGC_WANTARROWS;
    case EM_LIMITTEXT:
        h->u.win.smax = (int)wp;
        return 0;
    case EM_SETSEL:
        h->u.win.check = (int)wp == 0 && ((int)lp == -1 || (int)lp >= (int)strlen(h->u.win.text));
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case EM_GETSEL:
        n = strlen(h->u.win.text);
        return h->u.win.check ? MAKELONG(0, n) : MAKELONG(n, n);
    case WM_SETTEXT:
        h->u.win.check = 0;
        return 1;
    case WM_CHAR:
        n = strlen(h->u.win.text);
        if (h->u.win.check) {
            h->u.win.text[0] = 0;
            n = 0;
            h->u.win.check = 0;
        }
        if (wp == 8) {
            if (n)
                h->u.win.text[n - 1] = 0;
        } else if (wp >= ' ' && wp < 0x7f && (!h->u.win.smax || (int)n < h->u.win.smax)) {
            char *t = (char *)realloc(h->u.win.text, n + 2);
            if (!t)
                return 0;
            t[n] = (char)wp;
            t[n + 1] = 0;
            h->u.win.text = t;
        } else
            return 0;
        w32_InvalidateRect(h, NULL, TRUE);
        notify(h, EN_CHANGE);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_BACK)
            edit_proc(h, WM_CHAR, 8, 0);
        else if (wp == VK_DELETE && h->u.win.check)
            edit_proc(h, WM_CHAR, 8, 0);
        else if (wp == VK_LEFT || wp == VK_RIGHT || wp == VK_HOME || wp == VK_END) {
            h->u.win.check = 0;
            w32_InvalidateRect(h, NULL, TRUE);
        }
        return 0;
    case WM_LBUTTONDOWN:
        w32_SetFocus(h);
        return 0;
    case WM_SETFOCUS:
        h->u.win.check = 1;
        SDL_StartTextInput();
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_KILLFOCUS:
        h->u.win.check = 0;
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        RECT r, t;
        HBRUSH b;
        w32_BeginPaint(h, &ps);
        dc = control_dc(h);
        b = ctl_brush(h, dc, WM_CTLCOLOREDIT);
        w32_GetClientRect(h, &r);
        if (b)
            w32_FillRect(dc, &r, b);
        t = r;
        t.left += 2;
        if (h->u.win.check && is_focus(h) && *h->u.win.text) {
            RECT s = t;
            s.right = s.left + w32_text_width(dc, h->u.win.text, -1);
            w32_fill(dc, &s, SELECTED);
            w32_SetTextColor(dc, HILITE);
        }
        w32_SetBkMode(dc, TRANSPARENT);
        text_in(dc, h->u.win.text, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (is_focus(h)) {
            int x = t.left + w32_text_width(dc, h->u.win.text, -1), lh = w32_line_height(dc);
            int y = (r.top + r.bottom - lh) / 2;
            vline(dc, x, y + 1, y + lh - 1, DARK);
        }
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- scroll bars --------------------------------------------------------------------------- */

static int sb_vert(HWND h) { return (h->u.win.style & SBS_VERT) != 0; }

static void sb_geometry(HWND h, int *len, int *thumb, int *pos)
{
    RECT r;
    int range = h->u.win.smax - h->u.win.smin;

    w32_GetClientRect(h, &r);
    *len = (sb_vert(h) ? r.bottom : r.right) - 2 * SCROLL_W;
    *thumb = SCROLL_W;
    if (*len < *thumb)
        *thumb = *len > 0 ? *len : 0;
    *pos = range > 0 ? (*len - *thumb) * (h->u.win.spos - h->u.win.smin) / range : 0;
}

static void sb_send(HWND h, int code, int pos)
{
    w32_SendMessage(h->u.win.parent, sb_vert(h) ? WM_VSCROLL : WM_HSCROLL, MAKELONG(code, pos),
                    (LPARAM)h);
}

static void paint_sb(HWND h, HDC dc)
{
    RECT r, b;
    int len, thumb, pos, v = sb_vert(h);

    w32_GetClientRect(h, &r);
    sb_geometry(h, &len, &thumb, &pos);
    w32_fill(dc, &r, RGB(224, 224, 224));
    b = r;
    if (v)
        b.bottom = b.top + SCROLL_W;
    else
        b.right = b.left + SCROLL_W;
    w32_fill(dc, &b, FACE);
    w32_frame3d(dc, &b, 0);
    arrow(dc, (b.left + b.right) / 2 - (v ? 1 : 0), (b.top + b.bottom) / 2, v ? 1 : 2,
          h->u.win.disabled ? SHADOW : DARK);
    b = r;
    if (v)
        b.top = b.bottom - SCROLL_W;
    else
        b.left = b.right - SCROLL_W;
    w32_fill(dc, &b, FACE);
    w32_frame3d(dc, &b, 0);
    arrow(dc, (b.left + b.right) / 2 - (v ? 1 : 0), (b.top + b.bottom) / 2, v ? 0 : 3,
          h->u.win.disabled ? SHADOW : DARK);
    if (len > 0 && h->u.win.smax > h->u.win.smin) {
        b = r;
        if (v) {
            b.top = SCROLL_W + pos;
            b.bottom = b.top + thumb;
        } else {
            b.left = SCROLL_W + pos;
            b.right = b.left + thumb;
        }
        w32_fill(dc, &b, FACE);
        w32_frame3d(dc, &b, 0);
    }
    if (is_focus(h))
        focus_rect(dc, r.left + 2, r.top + 2, r.right - 2, r.bottom - 2);
}

static LRESULT scrollbar_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    int len, thumb, pos, at;

    switch (msg) {
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case SBM_SETPOS:
        return w32_SetScrollPos(h, SB_CTL, (int)wp, (BOOL)lp);
    case SBM_GETPOS:
        return h->u.win.spos;
    case SBM_SETRANGE:
    case SBM_SETRANGEREDRAW:
        return w32_SetScrollRange(h, SB_CTL, (int)wp, (int)lp, msg == SBM_SETRANGEREDRAW);
    case SBM_GETRANGE:
        if (wp)
            *(int *)wp = h->u.win.smin;
        if (lp)
            *(int *)lp = h->u.win.smax;
        return 0;
    case WM_KEYDOWN:
        switch (wp) {
        case VK_LEFT: case VK_UP: sb_send(h, SB_LINEUP, 0); break;
        case VK_RIGHT: case VK_DOWN: sb_send(h, SB_LINEDOWN, 0); break;
        case VK_PRIOR: sb_send(h, SB_PAGEUP, 0); break;
        case VK_NEXT: sb_send(h, SB_PAGEDOWN, 0); break;
        case VK_HOME: sb_send(h, SB_TOP, 0); break;
        case VK_END: sb_send(h, SB_BOTTOM, 0); break;
        default: return 0;
        }
        sb_send(h, SB_ENDSCROLL, 0);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        if (h->u.win.style & WS_TABSTOP)
            w32_SetFocus(h);
        sb_geometry(h, &len, &thumb, &pos);
        at = sb_vert(h) ? (short)HIWORD(lp) : (short)LOWORD(lp);
        if (at < SCROLL_W)
            sb_send(h, SB_LINEUP, 0);
        else if (at >= SCROLL_W + len)
            sb_send(h, SB_LINEDOWN, 0);
        else if (at < SCROLL_W + pos)
            sb_send(h, SB_PAGEUP, 0);
        else if (at >= SCROLL_W + pos + thumb)
            sb_send(h, SB_PAGEDOWN, 0);
        else {
            h->u.win.pushed = 1; /* dragging the thumb */
            w32_SetCapture(h);
            return 0;
        }
        sb_send(h, SB_ENDSCROLL, 0);
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        if (h->u.win.pushed) {
            int range = h->u.win.smax - h->u.win.smin, v;
            sb_geometry(h, &len, &thumb, &pos);
            at = (sb_vert(h) ? (short)HIWORD(lp) : (short)LOWORD(lp)) - SCROLL_W - thumb / 2;
            v = len > thumb ? h->u.win.smin + at * range / (len - thumb) : h->u.win.smin;
            if (v < h->u.win.smin)
                v = h->u.win.smin;
            if (v > h->u.win.smax)
                v = h->u.win.smax;
            if (msg == WM_LBUTTONUP) {
                h->u.win.pushed = 0;
                w32_ReleaseCapture();
                sb_send(h, SB_THUMBPOSITION, v);
                sb_send(h, SB_ENDSCROLL, 0);
            } else
                sb_send(h, SB_THUMBTRACK, v);
        }
        return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        w32_InvalidateRect(h, NULL, TRUE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc;
        w32_BeginPaint(h, &ps);
        dc = control_dc(h);
        ctl_brush(h, dc, WM_CTLCOLORSCROLLBAR);
        paint_sb(h, dc);
        w32_ReleaseDC(h, dc);
        w32_EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

int w32_GetScrollPos(HWND h, int bar)
{
    (void)bar;
    return h ? h->u.win.spos : 0;
}

int w32_SetScrollPos(HWND h, int bar, int pos, BOOL redraw)
{
    int old;

    (void)bar;
    if (!h)
        return 0;
    old = h->u.win.spos;
    if (pos < h->u.win.smin)
        pos = h->u.win.smin;
    if (pos > h->u.win.smax)
        pos = h->u.win.smax;
    h->u.win.spos = pos;
    if (redraw)
        w32_InvalidateRect(h, NULL, TRUE);
    return old;
}

BOOL w32_SetScrollRange(HWND h, int bar, int lo, int hi, BOOL redraw)
{
    (void)bar;
    if (!h)
        return FALSE;
    h->u.win.smin = lo;
    h->u.win.smax = hi;
    if (redraw)
        w32_InvalidateRect(h, NULL, TRUE);
    return TRUE;
}

LRESULT w32_control_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (cls_is(h, "button"))
        return button_proc(h, msg, wp, lp);
    if (cls_is(h, "static"))
        return static_proc(h, msg, wp, lp);
    if (cls_is(h, "listbox") || cls_is(h, "#droplist"))
        return list_proc(h, msg, wp, lp);
    if (cls_is(h, "combobox"))
        return combo_proc(h, msg, wp, lp);
    if (cls_is(h, "edit"))
        return edit_proc(h, msg, wp, lp);
    if (cls_is(h, "scrollbar"))
        return scrollbar_proc(h, msg, wp, lp);
    if (cls_is(h, "#menu"))
        return w32_menu_proc(h, msg, wp, lp);
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* --- the non-client area: frames and captions ---------------------------------------------- */

void w32_paint_nc(HWND h)
{
    RECT in, r;
    HDC dc;
    DWORD s = h->u.win.style;

    w32_nc_insets(h, &in);
    if (!in.left && !in.top && !in.right && !in.bottom)
        return;
    dc = w32_GetWindowDC(h);
    r.left = r.top = 0;
    r.right = h->u.win.w;
    r.bottom = h->u.win.h;
    if (in.left == 1) {
        hline(dc, 0, r.right, 0, DARK);
        hline(dc, 0, r.right, r.bottom - 1, DARK);
        vline(dc, 0, 0, r.bottom, DARK);
        vline(dc, r.right - 1, 0, r.bottom, DARK);
    } else if (in.left == 2) {
        w32_frame3d(dc, &r, 1);
    } else if (in.left >= 3) {
        RECT f = r;
        w32_fill(dc, &f, FACE);
        hline(dc, 0, r.right - 1, 0, FACE);
        vline(dc, 0, 0, r.bottom - 1, FACE);
        hline(dc, 1, r.right - 2, 1, HILITE);
        vline(dc, 1, 1, r.bottom - 2, HILITE);
        hline(dc, 0, r.right, r.bottom - 1, DARK);
        vline(dc, r.right - 1, 0, r.bottom, DARK);
        hline(dc, 1, r.right - 1, r.bottom - 2, SHADOW);
        vline(dc, r.right - 2, 1, r.bottom - 1, SHADOW);
    }
    if (h != w32_main_window && !(s & WS_CHILD) && (s & WS_CAPTION) == WS_CAPTION) {
        RECT c;
        int b = in.left;
        c.left = b;
        c.top = b;
        c.right = r.right - b;
        c.bottom = b + 18 - 1;
        w32_fill(dc, &c, SELECTED);
        c.left += 4;
        w32_SetBkMode(dc, TRANSPARENT);
        w32_SetTextColor(dc, HILITE);
        dc->u.dc.font = NULL;
        {
            static struct w32_object bold;
            bold.type = OBJ_FONT;
            bold.u.font.weight = FW_BOLD;
            bold.u.font.height = -13;
            dc->u.dc.font = &bold;
        }
        w32_DrawText(dc, h->u.win.text ? h->u.win.text : "", -1, &c,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        dc->u.dc.font = NULL;
    }
    if (w32_menu_bar_height(h)) {
        int bar = w32_menu_bar_height(h);
        w32_menu_paint_bar(h, dc, in.left, in.top - bar, r.right - in.left - in.right);
    }
    w32_ReleaseDC(h, dc);
}

/* --- dialogs ------------------------------------------------------------------------------- */

LONG w32_GetDialogBaseUnits(void) { return MAKELONG(8, 16); }

static int du_x(int v) { return v * 8 / 4; }
static int du_y(int v) { return v * 16 / 8; }

static const BYTE *skip_sz_or_ord(const BYTE *p, char *out, int n)
{
    const uint16_t *w = (const uint16_t *)p;
    int i = 0;

    if (out && n)
        out[0] = 0;
    if (w[0] == 0)
        return p + 2;
    if (w[0] == 0xffff) {
        if (out)
            snprintf(out, (size_t)n, "#%u", (unsigned)w[1]);
        return p + 4;
    }
    while (*w) {
        if (out && i < n - 1)
            out[i++] = *w < 0x100 ? (char)*w : '?';
        w++;
    }
    if (out && n)
        out[i] = 0;
    return (const BYTE *)(w + 1);
}

static uint16_t rd16(const BYTE *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const BYTE *p) { return (uint32_t)(p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24); }

static const char *atom_class(unsigned a)
{
    switch (a) {
    case 0x80: return "button";
    case 0x81: return "edit";
    case 0x82: return "static";
    case 0x83: return "listbox";
    case 0x84: return "scrollbar";
    case 0x85: return "combobox";
    }
    return "static";
}

HWND w32_create_control(HWND dlg, const char *cls, const char *text, DWORD style, int x, int y,
                        int w, int h, int id)
{
    return w32_CreateWindowEx(0, cls, text, style | WS_CHILD, x, y, w, h, dlg,
                              (HMENU)(uintptr_t)id, NULL, NULL);
}

static HWND first_tabstop(HWND dlg)
{
    HWND c, best = NULL;

    for (c = w32_next_window(NULL); c; c = w32_next_window(c))
        if ((c->u.win.style & WS_CHILD) && c->u.win.parent == dlg &&
            (c->u.win.style & WS_TABSTOP) && c->u.win.visible && !c->u.win.disabled &&
            (!best || c->u.win.seq < best->u.win.seq))
            best = c;
    return best;
}

static HWND make_dialog(const BYTE *tpl, HWND parent, DLGPROC proc, LPARAM lp)
{
    DWORD style = rd32(tpl), exstyle = rd32(tpl + 4);
    int n = rd16(tpl + 8), i;
    int x = (short)rd16(tpl + 10), y = (short)rd16(tpl + 12);
    int cx = (short)rd16(tpl + 14), cy = (short)rd16(tpl + 16);
    char title[256], cls[64];
    const BYTE *p = tpl + 18;
    HWND dlg, owner = parent, focus_to;
    RECT r;
    POINT o;

    p = skip_sz_or_ord(p, NULL, 0);           /* menu */
    p = skip_sz_or_ord(p, cls, sizeof cls);   /* class */
    p = skip_sz_or_ord(p, title, sizeof title);
    if (style & DS_SETFONT) {
        p += 2;
        p = skip_sz_or_ord(p, NULL, 0);
    }
    if (style & DS_MODALFRAME)
        exstyle |= WS_EX_DLGMODALFRAME;
    r.left = 0;
    r.top = 0;
    r.right = du_x(cx);
    r.bottom = du_y(cy);
    w32_AdjustWindowRectEx(&r, style, FALSE, exstyle);
    if (style & WS_CHILD) {
        o.x = du_x(x);
        o.y = du_y(y);
    } else {
        while (owner && (owner->u.win.style & WS_CHILD))
            owner = owner->u.win.parent;
        o.x = du_x(x);
        o.y = du_y(y);
        if (!(style & DS_ABSALIGN) && parent)
            w32_ClientToScreen(parent, &o);
        o.x += r.left;
        o.y += r.top;
        if (style & DS_CENTER) {
            o.x = (w32_desktop_w - (r.right - r.left)) / 2;
            o.y = (w32_desktop_h - (r.bottom - r.top)) / 2;
        }
    }
    dlg = w32_CreateWindowEx(exstyle, "#32770", title, style & ~WS_VISIBLE, o.x, o.y,
                             r.right - r.left, r.bottom - r.top,
                             (style & WS_CHILD) ? parent : owner, NULL, NULL, NULL);
    if (!dlg)
        return NULL;
    dlg->u.win.dlgproc = proc;
    for (i = 0; i < n; i++) {
        DWORD istyle, iex;
        int ix, iy, icx, icy, id;
        char icls[64], itext[256];
        const char *c;
        unsigned extra;

        p = (const BYTE *)(((uintptr_t)p + 3) & ~(uintptr_t)3);
        istyle = rd32(p);
        iex = rd32(p + 4);
        ix = (short)rd16(p + 8);
        iy = (short)rd16(p + 10);
        icx = (short)rd16(p + 12);
        icy = (short)rd16(p + 14);
        id = (short)rd16(p + 16);
        p += 18;
        if (rd16(p) == 0xffff) {
            c = atom_class(rd16(p + 2));
            p += 4;
        } else {
            p = skip_sz_or_ord(p, icls, sizeof icls);
            c = icls;
        }
        p = skip_sz_or_ord(p, itext, sizeof itext);
        extra = rd16(p);
        p += 2 + extra;
        (void)iex;
        w32_create_control(dlg, c, itext, istyle, du_x(ix), du_y(iy), du_x(icx), du_y(icy), id);
        if (istyle & WS_DISABLED) {
            HWND ctl = w32_GetDlgItem(dlg, id);
            if (ctl)
                ctl->u.win.disabled = 1;
        }
    }
    focus_to = first_tabstop(dlg);
    if (w32_SendMessage(dlg, WM_INITDIALOG, (WPARAM)focus_to, lp) && w32_IsWindow(dlg)) {
        focus_to = first_tabstop(dlg);
        if (focus_to)
            w32_SetFocus(focus_to);
    }
    if (w32_IsWindow(dlg) && (style & WS_VISIBLE))
        w32_ShowWindow(dlg, SW_SHOW);
    return w32_IsWindow(dlg) ? dlg : NULL;
}

HWND w32_CreateDialogIndirectParam(HINSTANCE inst, LPCDLGTEMPLATE tpl, HWND parent, DLGPROC proc,
                                   LPARAM lp)
{
    (void)inst;
    return make_dialog((const BYTE *)tpl, parent, proc, lp);
}

HWND w32_CreateDialogParam(HINSTANCE inst, LPCSTR name, HWND parent, DLGPROC proc, LPARAM lp)
{
    uint32_t size;
    const void *tpl = exe_resource(RT_DIALOG, name, &size);

    (void)inst;
    return tpl ? make_dialog((const BYTE *)tpl, parent, proc, lp) : NULL;
}

INT_PTR w32_DialogBoxParam(HINSTANCE inst, LPCSTR name, HWND parent, DLGPROC proc, LPARAM lp)
{
    uint32_t size;
    const void *tpl = exe_resource(RT_DIALOG, name, &size);

    return tpl ? w32_DialogBoxIndirectParam(inst, (LPCDLGTEMPLATE)tpl, parent, proc, lp) : -1;
}

/* a modal dialog from a template in memory (the port's own dialogs build theirs) */
INT_PTR w32_DialogBoxIndirectParam(HINSTANCE inst, LPCDLGTEMPLATE tpl, HWND parent, DLGPROC proc,
                                   LPARAM lp)
{
    HWND dlg, owner = parent, was_focus = w32_GetFocus();
    int owner_was_disabled = 0;
    INT_PTR result;
    MSG m;

    (void)inst;
    if (!tpl)
        return -1;
    while (owner && (owner->u.win.style & WS_CHILD))
        owner = owner->u.win.parent;
    dlg = make_dialog((const BYTE *)tpl, parent, proc, lp);
    if (!dlg)
        return -1;
    if (owner) {
        owner_was_disabled = !w32_IsWindowEnabled(owner);
        w32_EnableWindow(owner, FALSE);
    }
    if (nmodal < 8)
        modal_stack[nmodal++] = dlg;
    w32_modal_enter();
    if (!dlg->u.win.ended && !dlg->u.win.visible)
        w32_ShowWindow(dlg, SW_SHOW);
    if (!w32_GetFocus() || !(w32_GetFocus() == dlg || w32_is_descendant(w32_GetFocus(), dlg))) {
        HWND f = first_tabstop(dlg);
        w32_SetFocus(f ? f : dlg);
    }
    while (w32_IsWindow(dlg) && !dlg->u.win.ended) {
        if (!w32_PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            SDL_Delay(5);
            continue;
        }
        if (m.message == WM_QUIT) {
            w32_PostQuitMessage((int)m.wParam);
            break;
        }
        if (!w32_IsDialogMessage(dlg, &m)) {
            w32_TranslateMessage(&m);
            w32_DispatchMessage(&m);
        }
    }
    result = w32_IsWindow(dlg) ? dlg->u.win.result : IDCANCEL;
    if (nmodal)
        nmodal--;
    w32_modal_leave();
    if (owner && !owner_was_disabled)
        w32_EnableWindow(owner, TRUE);
    if (w32_IsWindow(dlg))
        w32_DestroyWindow(dlg);
    if (was_focus && w32_IsWindow(was_focus))
        w32_SetFocus(was_focus);
    else if (owner)
        w32_SetFocus(owner);
    return result;
}

BOOL w32_EndDialog(HWND h, INT_PTR r)
{
    if (!w32_IsWindow(h))
        return FALSE;
    h->u.win.ended = 1;
    h->u.win.result = r;
    w32_ShowWindow(h, SW_HIDE);
    return TRUE;
}

/* the dialogs' window procedure: the program's dialog procedure, then the defaults */
LRESULT w32_dialog_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (h->u.win.dlgproc) {
        INT_PTR r;
        h->u.win.msgresult = 0;
        r = h->u.win.dlgproc(h, msg, wp, lp);
        if (!w32_IsWindow(h))
            return 0;
        if (r) {
            switch (msg) {
            case WM_CTLCOLORMSGBOX:
            case WM_CTLCOLOREDIT:
            case WM_CTLCOLORLISTBOX:
            case WM_CTLCOLORBTN:
            case WM_CTLCOLORDLG:
            case WM_CTLCOLORSCROLLBAR:
            case WM_CTLCOLORSTATIC:
            case WM_COMPAREITEM:
            case WM_VKEYTOITEM:
            case WM_CHARTOITEM:
            case WM_QUERYDRAGICON:
            case WM_INITDIALOG:
                return r;
            }
            return h->u.win.msgresult;
        }
    }
    return w32_DefDlgProc(h, msg, wp, lp);
}

LRESULT w32_DefDlgProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_ERASEBKGND: {
        RECT r;
        HBRUSH b = (HBRUSH)w32_SendMessage(h, WM_CTLCOLORDLG, wp, (LPARAM)h);
        if (!b)
            b = (HBRUSH)w32_DefWindowProc(h, WM_CTLCOLORDLG, wp, (LPARAM)h);
        w32_GetClientRect(h, &r);
        w32_FillRect((HDC)wp, &r, b);
        return 1;
    }
    case WM_CLOSE: {
        HWND c = w32_GetDlgItem(h, IDCANCEL);
        if (!c || !c->u.win.disabled)
            w32_SendMessage(h, WM_COMMAND, IDCANCEL, (LPARAM)c);
        return 0;
    }
    case DM_GETDEFID: {
        HWND c;
        for (c = w32_next_window(NULL); c; c = w32_next_window(c))
            if ((c->u.win.style & WS_CHILD) && c->u.win.parent == h && cls_is(c, "button") &&
                btype(c) == BS_DEFPUSHBUTTON)
                return MAKELONG(c->u.win.id, DC_HASDEFID);
        return MAKELONG(IDOK, DC_HASDEFID);
    }
    }
    return w32_DefWindowProc(h, msg, wp, lp);
}

/* the dialog's controls in their order, for Tab and the arrows */
static int dialog_controls(HWND dlg, HWND *out)
{
    HWND c;
    int n = 0, i, j;

    for (c = w32_next_window(NULL); c; c = w32_next_window(c))
        if ((c->u.win.style & WS_CHILD) && c->u.win.parent == dlg && n < 128) {
            for (j = n; j > 0 && out[j - 1]->u.win.seq > c->u.win.seq; j--)
                out[j] = out[j - 1];
            out[j] = c;
            n++;
        }
    (void)i;
    return n;
}

static int can_focus(HWND c)
{
    return c->u.win.visible && !c->u.win.disabled &&
           !(cls_is(c, "static") || (cls_is(c, "button") && btype(c) == BS_GROUPBOX));
}

HWND w32_GetNextDlgTabItem(HWND dlg, HWND ctl, BOOL prev)
{
    HWND all[128];
    int n = dialog_controls(dlg, all), i, at = -1, k;

    for (i = 0; i < n; i++)
        if (all[i] == ctl)
            at = i;
    for (k = 1; k <= n; k++) {
        int j = ((at < 0 ? (prev ? n : -1) : at) + (prev ? -k : k) + 2 * n) % n;
        if ((all[j]->u.win.style & WS_TABSTOP) && can_focus(all[j]))
            return all[j];
    }
    return ctl;
}

/* the next control in the group, around */
static HWND next_in_group(HWND dlg, HWND ctl, int prev)
{
    HWND all[128];
    int n = dialog_controls(dlg, all), i, at = -1, start = 0, end;

    for (i = 0; i < n; i++)
        if (all[i] == ctl)
            at = i;
    if (at < 0)
        return ctl;
    for (i = at; i >= 0; i--)
        if (all[i]->u.win.style & WS_GROUP) {
            start = i;
            break;
        }
    for (end = start + 1; end < n && !(all[end]->u.win.style & WS_GROUP); end++)
        ;
    for (i = 1; i < end - start; i++) {
        int j = start + ((at - start) + (prev ? -i : i) + 2 * (end - start)) % (end - start);
        if (can_focus(all[j]))
            return all[j];
    }
    return ctl;
}

/* the letter after a single '&' in a control's text, lower case; 0 if none */
static int mnemonic_of(const char *t)
{
    for (; t && *t; t++)
        if (*t == '&') {
            if (t[1] == '&')
                t++;
            else
                return tolower((unsigned char)t[1]);
        }
    return 0;
}

/* A mnemonic, as Windows takes it: the letter alone when the focus does not want characters,
 * or with Alt. A button with that underlined letter is clicked (a push button sends its
 * command); a static's moves the focus to the control after it. */
static BOOL dialog_mnemonic(HWND dlg, int ch)
{
    HWND c, to;

    ch = tolower(ch);
    if (!ch)
        return FALSE;
    for (c = w32_next_window(NULL); c; c = w32_next_window(c)) {
        if (!(c->u.win.style & WS_CHILD) || c->u.win.parent != dlg || !c->u.win.visible ||
            c->u.win.disabled || mnemonic_of(c->u.win.text) != ch)
            continue;
        if (cls_is(c, "button")) {
            if (btype(c) != BS_GROUPBOX) {
                w32_SetFocus(c);
                click(c);
                return TRUE;
            }
        } else if (cls_is(c, "static") && !(c->u.win.style & SS_NOPREFIX)) {
            to = w32_GetNextDlgTabItem(dlg, c, FALSE);
            if (to)
                w32_SetFocus(to);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL w32_IsDialogMessage(HWND dlg, MSG *m)
{
    HWND f;
    LRESULT code = 0;

    if (!w32_IsWindow(dlg) || !m->hwnd || (m->hwnd != dlg && !w32_is_descendant(m->hwnd, dlg)))
        return FALSE;
    f = w32_GetFocus();
    if (f && !(f == dlg || w32_is_descendant(f, dlg)))
        f = NULL;
    if (m->message == WM_KEYDOWN) {
        if (f)
            code = w32_SendMessage(f, WM_GETDLGCODE, m->wParam, (LPARAM)m);
        if ((w32_GetKeyState(VK_MENU) & 0x8000) &&
            ((m->wParam >= 'A' && m->wParam <= 'Z') || (m->wParam >= '0' && m->wParam <= '9')) &&
            dialog_mnemonic(dlg, (int)m->wParam))
            return TRUE;
        switch (m->wParam) {
        case VK_TAB:
            if (!(code & (DLGC_WANTTAB | DLGC_WANTALLKEYS))) {
                HWND to = w32_GetNextDlgTabItem(dlg, f, (w32_GetKeyState(VK_SHIFT) & 0x8000) != 0);
                if (to)
                    w32_SetFocus(to);
                return TRUE;
            }
            break;
        case VK_LEFT:
        case VK_RIGHT:
        case VK_UP:
        case VK_DOWN:
            if (f && !(code & (DLGC_WANTARROWS | DLGC_WANTALLKEYS))) {
                HWND to = next_in_group(dlg, f, m->wParam == VK_LEFT || m->wParam == VK_UP);
                if (to != f) {
                    w32_SetFocus(to);
                    if (cls_is(to, "button") && btype(to) == BS_AUTORADIOBUTTON)
                        click(to);
                }
                return TRUE;
            }
            break;
        case VK_RETURN:
            if (!(code & DLGC_WANTALLKEYS)) {
                int id;
                HWND b;
                if (f && cls_is(f, "button") &&
                    (btype(f) == BS_PUSHBUTTON || btype(f) == BS_DEFPUSHBUTTON))
                    id = f->u.win.id;
                else
                    id = (int)LOWORD(w32_SendMessage(dlg, DM_GETDEFID, 0, 0));
                b = w32_GetDlgItem(dlg, id);
                if (!b || !b->u.win.disabled)
                    w32_SendMessage(dlg, WM_COMMAND, MAKELONG(id, BN_CLICKED), (LPARAM)b);
                return TRUE;
            }
            break;
        case VK_ESCAPE:
            if (!(code & DLGC_WANTALLKEYS)) {
                HWND b = w32_GetDlgItem(dlg, IDCANCEL);
                if (!b || !b->u.win.disabled)
                    w32_SendMessage(dlg, WM_COMMAND, MAKELONG(IDCANCEL, BN_CLICKED), (LPARAM)b);
                return TRUE;
            }
            break;
        }
    }
    if (m->message == WM_CHAR) {
        if (f)
            code = w32_SendMessage(f, WM_GETDLGCODE, m->wParam, (LPARAM)m);
        if (!(code & (DLGC_WANTCHARS | DLGC_WANTALLKEYS)) && dialog_mnemonic(dlg, (int)m->wParam))
            return TRUE;
    }
    w32_TranslateMessage(m);
    w32_DispatchMessage(m);
    return TRUE;
}

/* --- dialog items -------------------------------------------------------------------------- */

HWND w32_GetDlgItem(HWND dlg, int id)
{
    HWND c;

    for (c = w32_next_window(NULL); c; c = w32_next_window(c))
        if ((c->u.win.style & WS_CHILD) && c->u.win.parent == dlg && c->u.win.id == id)
            return c;
    return NULL;
}

int w32_GetDlgCtrlID(HWND h) { return w32_IsWindow(h) ? h->u.win.id : 0; }

LRESULT w32_SendDlgItemMessage(HWND dlg, int id, UINT msg, WPARAM wp, LPARAM lp)
{
    return w32_SendMessage(w32_GetDlgItem(dlg, id), msg, wp, lp);
}

BOOL w32_CheckDlgButton(HWND dlg, int id, UINT check)
{
    w32_SendMessage(w32_GetDlgItem(dlg, id), BM_SETCHECK, check, 0);
    return TRUE;
}

UINT w32_IsDlgButtonChecked(HWND dlg, int id)
{
    return (UINT)w32_SendMessage(w32_GetDlgItem(dlg, id), BM_GETCHECK, 0, 0);
}

BOOL w32_CheckRadioButton(HWND dlg, int first, int last, int id)
{
    int i;

    for (i = first; i <= last; i++)
        w32_CheckDlgButton(dlg, i, i == id);
    return TRUE;
}

BOOL w32_SetDlgItemText(HWND dlg, int id, LPCSTR text)
{
    return w32_SetWindowText(w32_GetDlgItem(dlg, id), text);
}

UINT w32_GetDlgItemText(HWND dlg, int id, LPSTR buf, int n)
{
    return (UINT)w32_GetWindowText(w32_GetDlgItem(dlg, id), buf, n);
}

BOOL w32_SetDlgItemInt(HWND dlg, int id, UINT v, BOOL is_signed)
{
    char s[16];

    snprintf(s, sizeof s, is_signed ? "%d" : "%u", v);
    return w32_SetDlgItemText(dlg, id, s);
}

UINT w32_GetDlgItemInt(HWND dlg, int id, BOOL *ok, BOOL is_signed)
{
    char s[32];

    w32_GetDlgItemText(dlg, id, s, sizeof s);
    if (ok)
        *ok = s[0] != 0;
    return is_signed ? (UINT)atoi(s) : (UINT)strtoul(s, NULL, 10);
}

/* --- message boxes: a dialog made here ----------------------------------------------------- */

/* shows a dialog made here and runs it until it ends; the owner is disabled meanwhile */
static INT_PTR run_modal(HWND dlg, HWND owner)
{
    INT_PTR result = IDCANCEL;
    MSG m;

    if (owner)
        w32_EnableWindow(owner, FALSE);
    w32_ShowWindow(dlg, SW_SHOW);
    w32_SetFocus(first_tabstop(dlg));
    w32_modal_enter();
    while (w32_IsWindow(dlg) && !dlg->u.win.ended) {
        if (!w32_PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
            SDL_Delay(5);
            continue;
        }
        if (m.message == WM_QUIT) {
            w32_PostQuitMessage((int)m.wParam);
            break;
        }
        if (!w32_IsDialogMessage(dlg, &m))
            w32_DispatchMessage(&m);
    }
    w32_modal_leave();
    if (w32_IsWindow(dlg)) {
        result = dlg->u.win.result;
        w32_DestroyWindow(dlg);
    }
    if (owner) {
        w32_EnableWindow(owner, TRUE);
        w32_SetFocus(owner);
    }
    return result;
}

/* places a dialog made here: a client area w x h, centred on the screen */
static void place_dialog(HWND dlg, int w, int h)
{
    RECT wr;

    wr.left = wr.top = 0;
    wr.right = w;
    wr.bottom = h;
    w32_AdjustWindowRectEx(&wr, dlg->u.win.style, FALSE, dlg->u.win.exstyle);
    w32_MoveWindow(dlg, (w32_desktop_w - (wr.right - wr.left)) / 2,
                   (w32_desktop_h - (wr.bottom - wr.top)) / 2, wr.right - wr.left,
                   wr.bottom - wr.top, TRUE);
}

static INT_PTR CALLBACK msgbox_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)lp;
    if (msg == WM_INITDIALOG)
        return TRUE;
    if (msg == WM_COMMAND && LOWORD(wp) >= IDOK && LOWORD(wp) <= IDNO) {
        w32_EndDialog(h, LOWORD(wp));
        return TRUE;
    }
    return FALSE;
}

int w32_MessageBox(HWND h, LPCSTR text, LPCSTR caption, UINT type)
{
    static const struct { int id; const char *label; } sets[6][3] = {
        {{IDOK, "OK"}}, {{IDOK, "OK"}, {IDCANCEL, "Cancel"}},
        {{IDABORT, "&Abort"}, {IDRETRY, "&Retry"}, {IDIGNORE, "&Ignore"}},
        {{IDYES, "&Yes"}, {IDNO, "&No"}, {IDCANCEL, "Cancel"}},
        {{IDYES, "&Yes"}, {IDNO, "&No"}}, {{IDRETRY, "&Retry"}, {IDCANCEL, "Cancel"}}};
    BYTE tpl[64];
    HWND dlg, owner = h ? h : w32_main_window;
    HDC dc;
    RECT tr;
    int set = (int)(type & MB_TYPEMASK), nb = 0, i, w, hgt, bw = 75, bh = 23;
    INT_PTR result;

    fprintf(stderr, "message: %s: %s\n", caption ? caption : "", text ? text : "");
    if (set > 5)
        set = 0;
    for (i = 0; i < 3; i++)
        if (sets[set][i].label)
            nb++;
    memset(tpl, 0, sizeof tpl);
    tpl[0] = 0x80;          /* DS_MODALFRAME */
    tpl[2] = 0xc0;          /* WS_CAPTION */
    tpl[3] = 0x80;          /* WS_POPUP */
    dlg = make_dialog(tpl, owner, msgbox_proc, 0);
    if (!dlg)
        return IDOK;
    w32_SetWindowText(dlg, caption ? caption : "");
    dc = w32_GetDC(dlg);
    tr.left = tr.top = 0;
    tr.right = 360;
    tr.bottom = 0;
    w32_DrawText(dc, text ? text : "", -1, &tr, DT_CALCRECT | DT_WORDBREAK);
    w32_ReleaseDC(dlg, dc);
    w = tr.right + 40;
    if (w < nb * (bw + 8) + 32)
        w = nb * (bw + 8) + 32;
    hgt = tr.bottom + 24 + bh + 16;
    w32_create_control(dlg, "static", text ? text : "", WS_VISIBLE | SS_LEFT, 20, 16, tr.right + 4,
                       tr.bottom, -1);
    for (i = 0; i < nb; i++)
        w32_create_control(dlg, "button", sets[set][i].label,
                           WS_VISIBLE | WS_TABSTOP | (i ? BS_PUSHBUTTON : BS_DEFPUSHBUTTON) |
                               (i ? 0 : WS_GROUP),
                           (w - nb * (bw + 8) + 8) / 2 + i * (bw + 8), hgt - bh - 12, bw, bh,
                           sets[set][i].id);
    place_dialog(dlg, w, hgt);
    result = run_modal(dlg, owner);
    return (int)result;
}

/* --- the port's About box (Help > About Endorfun Port...) ----------------------------------- */

#define ABOUT_URL "https://github.com/wootbeer"
#define IDC_ABOUT_LINK 100
#ifndef ENDORFUN_VERSION
#define ENDORFUN_VERSION "?"
#endif

static INT_PTR CALLBACK about_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)lp;
    if (msg == WM_INITDIALOG)
        return TRUE;
    if (msg == WM_COMMAND && LOWORD(wp) == IDC_ABOUT_LINK) {
        SDL_OpenURL(ABOUT_URL);
        return TRUE;
    }
    if (msg == WM_COMMAND && (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL)) {
        w32_EndDialog(h, LOWORD(wp));
        return TRUE;
    }
    return FALSE;
}

void w32_about_port(HWND owner)
{
    static const char text[] =
        "Endorfun port, version " ENDORFUN_VERSION "\n"
        "\n"
        "Decompiled and ported by wootbeer\n"
        "\n"
        "Endorfun (1995) by Onesong Partners,\n"
        "published by Time Warner Interactive\n"
        "\n"
        "Also: SDL2, font8x8, stb_vorbis\n"
        "(see the licenses folder)";
    BYTE tpl[64];
    HWND dlg;
    HDC dc;
    RECT tr;
    int w, hgt, lw, bw = 75, bh = 23;   /* OK first: it has the focus */

    if (!owner)
        owner = w32_main_window;
    memset(tpl, 0, sizeof tpl);
    tpl[0] = 0x80;          /* DS_MODALFRAME */
    tpl[2] = 0xc0;          /* WS_CAPTION */
    tpl[3] = 0x80;          /* WS_POPUP */
    dlg = make_dialog(tpl, owner, about_proc, 0);
    if (!dlg)
        return;
    w32_SetWindowText(dlg, "About Endorfun Port");
    dc = w32_GetDC(dlg);
    tr.left = tr.top = 0;
    tr.right = 360;
    tr.bottom = 0;
    w32_DrawText(dc, text, -1, &tr, DT_CALCRECT | DT_WORDBREAK);
    lw = 0;
    {
        RECT lr = {0, 0, 0, 0};
        w32_DrawText(dc, ABOUT_URL, -1, &lr, DT_CALCRECT | DT_SINGLELINE);
        lw = lr.right + 24;
    }
    w32_ReleaseDC(dlg, dc);
    w = tr.right + 40;
    if (w < lw + 40)
        w = lw + 40;
    hgt = 16 + tr.bottom + 12 + bh + 12 + bh + 12;
    w32_create_control(dlg, "static", text, WS_VISIBLE | SS_LEFT, 20, 16, tr.right + 4, tr.bottom,
                       -1);
    w32_create_control(dlg, "button", "OK", WS_VISIBLE | WS_TABSTOP | WS_GROUP | BS_DEFPUSHBUTTON,
                       (w - bw) / 2, hgt - bh - 12, bw, bh, IDOK);
    w32_create_control(dlg, "button", ABOUT_URL, WS_VISIBLE | WS_TABSTOP | WS_GROUP | BS_PUSHBUTTON,
                       (w - lw) / 2, 16 + tr.bottom + 12, lw, bh, IDC_ABOUT_LINK);
    place_dialog(dlg, w, hgt);
    run_modal(dlg, owner);
}
