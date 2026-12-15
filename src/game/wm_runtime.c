/*
 * wm_runtime.c: the WindowsMAKER run-time (0x0040a2b0 - 0x0040d620)
 *
 * The library WindowsMAKER links into the programs it generates. The first part holds the
 * functions that do the work (the wm_ names); the second part, from 0x0040d010, is a row of
 * thin functions that pass their arguments on to them (the bld_ names), which is what the
 * generated code calls.
 *
 * What it does for Endorfun: message boxes with a string from the string table, bitmaps and
 * icons drawn into owner-drawn controls ("WMP3DBUTTON" buttons get a 3-D frame), dialogs
 * created from their templates as child windows ("client" windows and tool bars, told apart
 * by the value each one answers to the "BLDToolbarMessage"), the layout of tool bars around a
 * window's client, scrolled windows, fonts and brushes for controls kept as window properties,
 * a list of modeless dialogs for the message loop, and the F1 / Shift+F1 help.
 *
 * All of the object is decompiled.
 */
#include "endorfun.h"

#define GREY RGB(192, 192, 192)

/* .data */
/* 0x00434914 */ int help_mode EXE_DATA(0x00434914);           /* Shift+F1: the next click asks for help */
/* 0x00434918 */ HBRUSH grey_brush EXE_DATA(0x00434918);
/* 0x0043491c */ HBRUSH control_grey_brush EXE_DATA(0x0043491c);
/* 0x00434920 */ HGLOBAL modeless_list EXE_DATA(0x00434920);    /* ModelessEntry[] */
/* 0x00434924 */ int modeless_count EXE_DATA(0x00434924);

typedef struct ModelessEntry {
    HWND hwnd;
    DLGPROC proc;
} ModelessEntry;

/* --- message boxes, bitmaps and icons ------------------------------------------------------ */
MATCH_PAD(wm_message_box, 5)

/* 0x0040a2b0: a message box with string id (none for 0) and extra text after it */
int wm_message_box(HWND owner, UINT id, LPCSTR extra, UINT flags)
{
    char text[204];
    int len;

    if (id) {
        if (!LoadString(main_hinstance, id, text, 200)) {
            MessageBox(owner, "Cannot load string.", "Endorfun", MB_ICONHAND | MB_SYSTEMMODAL);
            return 0;
        }
    } else
        text[0] = 0;
    if (extra && (len = lstrlen(text)) + lstrlen(extra) + 1 <= 200) {
        lstrcat(text, " ");
        lstrcat(text, extra);
    }
    return MessageBox(owner, text, "Endorfun", flags);
}

/* 0x0040a380: the bitmap resource name, copied or stretched into w x h at x, y */
int wm_draw_bitmap(HDC dc, LPCSTR name, int x, int y, int w, int h, DWORD rop, int stretch)
{
    HBITMAP bmp;
    HDC mem;
    BITMAP bm;

    if (!bitmap_instance)
        bitmap_instance = main_hinstance;
    bmp = bld_load_bitmap(bitmap_instance, name);
    if (!bmp) {
        bld_message_box(GetActiveWindow(), 4004, name, MB_ICONASTERISK);
        return 0;
    }
    mem = CreateCompatibleDC(dc);
    if (!mem) {
        DeleteObject(bmp);
        return 0;
    }
    if (!SelectObject(mem, bmp)) {
        DeleteObject(bmp);
        DeleteDC(mem);
        return 0;
    }
    if (stretch) {
        if (!GetObject(bmp, sizeof(BITMAP), &bm)) {
            DeleteObject(bmp);
            return 0;
        }
        StretchBlt(dc, x, y, w, h, mem, 0, 0, bm.bmWidth, bm.bmHeight, rop);
    } else
        BitBlt(dc, x, y, w, h, mem, 0, 0, rop);
    DeleteDC(mem);
    DeleteObject(bmp);
    return 1;
}

/* 0x0040a4b0: an icon at the top left of an owner-drawn control */
int wm_draw_item_icon(DRAWITEMSTRUCT *dis, LPCSTR name)
{
    HICON icon = LoadIcon(main_hinstance, name);

    if (!icon) {
        bld_message_box(GetActiveWindow(), 4003, name, MB_ICONASTERISK);
        return 0;
    }
    SetMapMode(dis->hDC, MM_TEXT);
    return DrawIcon(dis->hDC, 0, 0, icon);
}

/* 0x0040a510: a bitmap over the whole of an owner-drawn control */
int wm_draw_item_bitmap(DRAWITEMSTRUCT *dis, LPCSTR name, int stretch)
{
    if (!(GetDeviceCaps(dis->hDC, RASTERCAPS) & RC_BITBLT))
        return 0;
    return bld_draw_bitmap(dis->hDC, name, dis->rcItem.left, dis->rcItem.top,
                           dis->rcItem.right - dis->rcItem.left,
                           dis->rcItem.bottom - dis->rcItem.top, SRCCOPY, stretch);
}

/* 0x0040a560: WM_PAINT: an icon where the dialog's control id is */
int wm_paint_icon(HWND dlg, PAINTSTRUCT *ps, LPCSTR name, int id)
{
    HWND ctrl = GetDlgItem(dlg, id);
    RECT r, tmp;
    HICON icon;

    if (!ctrl)
        return 0;
    GetWindowRect(ctrl, &r);
    ScreenToClient(dlg, (POINT *)&r.left);
    ScreenToClient(dlg, (POINT *)&r.right);
    icon = LoadIcon(main_hinstance, name);
    if (!icon) {
        bld_message_box(GetActiveWindow(), 4003, name, MB_ICONASTERISK);
        return 0;
    }
    if (!IntersectRect(&tmp, &r, &ps->rcPaint))
        return 1;
    SetMapMode(ps->hdc, MM_TEXT);
    return DrawIcon(ps->hdc, r.left, r.top, icon);
}

/* 0x0040a630: WM_PAINT: a bitmap where the control id is, or over the (scrolled) client */
int wm_paint_bitmap(HWND hwnd, PAINTSTRUCT *ps, LPCSTR name, int id, int stretch, int in_control)
{
    int vs, hs;
    RECT r, tmp;

    if (!(GetDeviceCaps(ps->hdc, RASTERCAPS) & RC_BITBLT))
        return 0;
    if (in_control) {
        HWND ctrl = GetDlgItem(hwnd, id);
        if (!ctrl)
            return 0;
        GetWindowRect(ctrl, &r);
        ScreenToClient(hwnd, (POINT *)&r.left);
        ScreenToClient(hwnd, (POINT *)&r.right);
    } else {
        GetClientRect(hwnd, &r);
        if (!stretch) {
            bld_get_scroll(hwnd, &hs, &vs);
            r.left -= hs;
            r.top -= vs;
        }
    }
    if (!IntersectRect(&tmp, &r, &ps->rcPaint))
        return 1;
    return bld_draw_bitmap(ps->hdc, name, r.left, r.top, r.right - r.left, r.bottom - r.top,
                           SRCCOPY, stretch);
}

/* 0x0040a740: an owner-drawn button: grey, or a bitmap or an icon, pushed in by a pixel when
 * it is down, dotted with grey when it is disabled, in a 3-D frame */
int wm_draw_button(DRAWITEMSTRUCT *dis, LPCSTR name, int is_bitmap, int stretch)
{
    int pressed, enabled, off, left, top, w, h, x, y;

    if (dis->CtlType != ODT_BUTTON)
        return 0;
    if (!(dis->itemAction & (ODA_DRAWENTIRE | ODA_SELECT)))
        return 0;
    pressed = dis->itemState & ODS_SELECTED;
    enabled = !(dis->itemState & ODS_DISABLED);
    left = dis->rcItem.left;
    top = dis->rcItem.top;
    w = dis->rcItem.right - left - 6;
    h = dis->rcItem.bottom - top - 6;
    off = pressed ? 4 : 3;
    if (!*name) {
        HGDIOBJ old = SelectObject(dis->hDC, GetStockObject(LTGRAY_BRUSH));
        x = left + off;
        y = top + off;
        PatBlt(dis->hDC, x, y, w, h, PATCOPY);
        SelectObject(dis->hDC, old);
    } else if (is_bitmap) {
        y = top + off;
        x = left + off;
        if (!bld_draw_bitmap(dis->hDC, name, x, y, w, h, SRCCOPY, stretch))
            return 0;
    } else {
        HICON icon = LoadIcon(main_hinstance, name);
        if (!icon)
            return 0;
        y = top + off;
        x = left + off;
        DrawIcon(dis->hDC, x, y, icon);
    }
    if (!enabled) {
        /* BUG: the rows and columns run up to h and w, not y + h and x + w */
        for (; y < h; y++) {
            int dot = y % 2, i;
            for (i = x; i < w; i++) {
                if (dot)
                    SetPixel(dis->hDC, i, y, GREY);
                dot = !dot;
            }
        }
    }
    wm_draw_3d_frame(dis->hDC, left, top, w, h, pressed);
    return 1;
}

MATCH_PAD(wm_draw_bitmap_button, 6)
/* 0x0040a910: a bitmap button: the bitmap for its state, or a grey button when only the first
 * name is given */
int wm_draw_bitmap_button(DRAWITEMSTRUCT *dis, LPCSTR up, LPCSTR focus, LPCSTR down,
                          LPCSTR disabled, int stretch)
{
    if (!*focus && !*down && !*disabled)
        return bld_draw_button(dis, up, 1, stretch);
    if ((dis->itemState & ODS_DISABLED) && *disabled)
        return bld_draw_item_bitmap(dis, disabled, stretch);
    if ((dis->itemState & ODS_SELECTED) && *down)
        return bld_draw_item_bitmap(dis, down, stretch);
    if ((dis->itemState & ODS_FOCUS) && *focus)
        return bld_draw_item_bitmap(dis, focus, stretch);
    if (*up)
        return bld_draw_item_bitmap(dis, up, stretch);
    return 1;
}

/* 0x0040a9e0: the same with icons */
int wm_draw_icon_button(DRAWITEMSTRUCT *dis, LPCSTR up, LPCSTR focus, LPCSTR down,
                        LPCSTR disabled)
{
    if (!*focus && !*down && !*disabled)
        return bld_draw_button(dis, up, 0, 0);
    if ((dis->itemState & ODS_DISABLED) && *disabled)
        return bld_draw_item_icon(dis, disabled);
    if ((dis->itemState & ODS_SELECTED) && *down)
        return bld_draw_item_icon(dis, down);
    if ((dis->itemState & ODS_FOCUS) && *focus)
        return bld_draw_item_icon(dis, focus);
    if (*up)
        return bld_draw_item_icon(dis, up);
    return 1;
}

/* 0x0040aaa0: WM_DRAWITEM: buttons titled "WMP3DBUTTON" are drawn as grey 3-D buttons */
int wm_draw_3d_button(HWND hwnd, DRAWITEMSTRUCT *dis)
{
    char text[20];

    if (dis->CtlType == ODT_BUTTON) {
        GetWindowText(dis->hwndItem, text, 20);
        if (!lstrcmpi(text, "WMP3DBUTTON")) {
            bld_draw_bitmap_button(dis, "", "", "", "", 1);
            return 1;
        }
    }
    return 0;
}

/* 0x0040ab10: a black outline with a white and grey (or grey and white, pushed) bevel */
int wm_draw_3d_frame(HDC dc, int x, int y, int w, int h, int pressed)
{
    HPEN black = CreatePen(PS_SOLID, 1, 0);
    HPEN shadow = CreatePen(PS_SOLID, 1, GetDeviceCaps(dc, NUMCOLORS) > 2 ? 0x7f7f7f : 0xffffff);
    HPEN white = CreatePen(PS_SOLID, 1, 0xffffff);
    HPEN face = CreatePen(PS_SOLID, 1, GetDeviceCaps(dc, NUMCOLORS) > 2 ? 0xc0c0c0 : 0xffffff);
    HGDIOBJ old = SelectObject(dc, black);
    int right, bottom, right2, bottom2;

    wm_move_to(dc, x + 1, y);
    LineTo(dc, x + w + 5, y);
    wm_move_to(dc, x + 1, y + h + 5);
    LineTo(dc, x + w + 5, y + h + 5);
    wm_move_to(dc, x, y + 1);
    LineTo(dc, x, y + h + 5);
    wm_move_to(dc, x + w + 5, y + 1);
    LineTo(dc, x + w + 5, y + h + 5);
    if (pressed) {
        wm_move_to(dc, x + 1, y + 1);
        LineTo(dc, x + w + 5, y + 1);
        wm_move_to(dc, x + 1, y + 2);
        LineTo(dc, x + 1, y + h + 5);
        right = x + w + 4;
        wm_move_to(dc, right, y + h + 4);
        LineTo(dc, x, y + h + 4);
        wm_move_to(dc, right, y + h + 3);
        LineTo(dc, right, y);
        SelectObject(dc, shadow);
        wm_move_to(dc, x + 2, y + 2);
        LineTo(dc, right, y + 2);
        wm_move_to(dc, x + 2, y + 3);
        LineTo(dc, x + 2, y + h + 4);
        SelectObject(dc, face);
        wm_move_to(dc, x + 3, y + 3);
        LineTo(dc, right, y + 3);
        wm_move_to(dc, x + 3, y + 4);
        LineTo(dc, x + 3, y + h + 4);
    } else {
        SelectObject(dc, white);
        wm_move_to(dc, x + 1, y + 1);
        right = x + w + 4;
        LineTo(dc, right, y + 1);
        wm_move_to(dc, x + 1, y + 2);
        bottom = y + h + 4;
        LineTo(dc, x + 1, bottom);
        wm_move_to(dc, x + 2, y + 2);
        right2 = x + w + 3;
        LineTo(dc, right2, y + 2);
        wm_move_to(dc, x + 2, y + 3);
        bottom2 = y + h + 3;
        LineTo(dc, x + 2, bottom2);
        SelectObject(dc, shadow);
        wm_move_to(dc, right, bottom);
        LineTo(dc, x, bottom);
        wm_move_to(dc, right, bottom2);
        LineTo(dc, right, y);
        wm_move_to(dc, right2, bottom2);
        LineTo(dc, x + 1, bottom2);
        wm_move_to(dc, right2, y + h + 2);
        LineTo(dc, right2, y + 1);
    }
    SelectObject(dc, old);
    DeleteObject(black);
    DeleteObject(white);
    DeleteObject(shadow);
    DeleteObject(face);
    return 1;
}

/* 0x0040aed0 */
BOOL wm_move_to(HDC dc, int x, int y)
{
    return MoveToEx(dc, x, y, NULL);
}

/* --- scrolled windows: the scroll position is kept in two window properties ---------------- */

/* 0x0040aef0 */
void wm_get_scroll(HWND hwnd, int *h, int *v)
{
    *h = (int)(intptr_t)GetProp(hwnd, "BLDPROPHSCROLLED");
    *v = (int)(intptr_t)GetProp(hwnd, "BLDPROPVSCROLLED");
}

/* 0x0040af20 */
void wm_set_scroll(HWND hwnd, int h, int v)
{
    if (h)
        SetProp(hwnd, "BLDPROPHSCROLLED", (HANDLE)(intptr_t)h);
    else if (GetProp(hwnd, "BLDPROPHSCROLLED"))
        RemoveProp(hwnd, "BLDPROPHSCROLLED");
    if (v)
        SetProp(hwnd, "BLDPROPVSCROLLED", (HANDLE)(intptr_t)v);
    else if (GetProp(hwnd, "BLDPROPVSCROLLED"))
        RemoveProp(hwnd, "BLDPROPVSCROLLED");
}

MATCH_PAD(wm_clear_scroll, 20)
/* 0x0040afa0 */
int wm_clear_scroll(HWND hwnd)
{
    if (GetProp(hwnd, "BLDPROPHSCROLLED"))
        RemoveProp(hwnd, "BLDPROPHSCROLLED");
    if (GetProp(hwnd, "BLDPROPVSCROLLED"))
        RemoveProp(hwnd, "BLDPROPVSCROLLED");
    return 1;
}

/* 0x0040aff0: the right and bottom edges of the window's children */
void wm_children_extent(HWND hwnd, int *right, int *bottom)
{
    RECT r;
    HWND child;

    *right = 0;
    *bottom = 0;
    for (child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        GetWindowRect(child, &r);
        ScreenToClient(hwnd, (POINT *)&r.right);
        *right = *right > r.right ? *right : r.right;
        *bottom = *bottom > r.bottom ? *bottom : r.bottom;
    }
}

MATCH_PAD(wm_scroll_range, 11)
/* 0x0040b070: how far the window can scroll each way */
void wm_scroll_range(HWND hwnd, int *hrange, int *vrange, int hpos, int vpos, int hmargin,
                     int vmargin)
{
    int bottom, right;
    RECT rc;
    int n;

    bld_children_extent(hwnd, &right, &bottom);
    GetClientRect(hwnd, &rc);
    right += hmargin + hpos;
    bottom += vpos + vmargin;
    n = right - rc.right;
    *hrange = n > 0 ? n : 0;
    n = bottom - rc.bottom;
    *vrange = n > 0 ? n : 0;
}

/* 0x0040b0e0: WM_HSCROLL and WM_VSCROLL for a scrolled window */
int wm_scroll(HWND hwnd, UINT msg, WPARAM code, LPARAM pos, int vline, int hline, int vpage,
              int hpage, int hmargin, int vmargin, int repaint)
{
    int hpos, vpos, vrange, hrange;
    int dy = 0, dx = 0, units;
    int oldh, oldv;

    bld_get_scroll(hwnd, &hpos, &vpos);
    bld_scroll_range(hwnd, &hrange, &vrange, hpos, vpos, hmargin, vmargin);
    units = 0;
    switch (msg) {
    case WM_HSCROLL:
        switch (code) {
        case SB_LINEUP:
            dx = -hline;
            units = 1;
            break;
        case SB_LINEDOWN:
            dx = hline;
            units = 1;
            break;
        case SB_PAGEUP:
            if (vpage) { /* BUG: tests the vertical page and uses the client's height */
                RECT rc;
                GetClientRect(hwnd, &rc);
                dx = -MulDiv(rc.bottom, hpage, 100);
                units = 0;
            }
            break;
        case SB_PAGEDOWN:
            if (vpage) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                dx = MulDiv(rc.right, hpage, 100);
                units = 0;
            }
            break;
        case SB_THUMBPOSITION:
            dx = MulDiv((int)pos, hrange, 100) - hpos;
            units = 0;
            break;
        case SB_TOP:
            dx = -hpos;
            units = 0;
            break;
        case SB_BOTTOM:
            dx = hrange - hpos;
            units = 0;
            break;
        }
        break;
    case WM_VSCROLL:
        switch (code) {
        case SB_LINEUP:
            dy = -vline;
            units = 1;
            break;
        case SB_LINEDOWN:
            dy = vline;
            units = 1;
            break;
        case SB_PAGEUP:
            if (vpage) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                dy = -MulDiv(rc.bottom, vpage, 100);
                units = 0;
            }
            break;
        case SB_PAGEDOWN:
            if (vpage) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                dy = MulDiv(rc.bottom, vpage, 100);
                units = 0;
            }
            break;
        case SB_THUMBPOSITION:
            dy = MulDiv((int)pos, vrange, 100) - vpos;
            units = 0;
            break;
        case SB_TOP:
            dy = -vpos;
            units = 0;
            break;
        case SB_BOTTOM:
            dy = vrange - vpos;
            units = 0;
            break;
        }
        break;
    }
    if (!dx && !dy)
        goto done;
    if (units) { /* lines are in dialog units */
        int negy = 0, negx = 0;
        if (dx < 0) {
            dx = -dx;
            negx = 1;
        }
        if (dy < 0) {
            dy = -dy;
            negy = 1;
        }
        dx = (int)(LOWORD(GetDialogBaseUnits()) * dx) / 4;
        dy = (int)(HIWORD(GetDialogBaseUnits()) * dy) / 8;
        if (negx)
            dx = -dx;
        if (negy)
            dy = -dy;
    }
    oldh = hpos;
    oldv = vpos;
    hpos += dx;
    vpos += dy;
    if (hpos > hrange)
        hpos = hrange;
    if (hpos < 0)
        hpos = 0;
    if (vpos > vrange)
        vpos = vrange;
    if (vpos < 0)
        vpos = 0;
    dx = hpos - oldh;
    dy = vpos - oldv;
    if (!dx && !dy)
        goto done;
    ScrollWindow(hwnd, -dx, -dy, NULL, NULL);
    if (hrange) {
        dx = MulDiv(hpos, 100, hrange);
        SetScrollPos(hwnd, SB_HORZ, dx, TRUE);
    }
    if (vrange) {
        dy = MulDiv(vpos, 100, vrange);
        SetScrollPos(hwnd, SB_VERT, dy, TRUE);
    }
    if (repaint)
        InvalidateRect(hwnd, NULL, FALSE);
    bld_set_scroll(hwnd, hpos, vpos);
done:
    return 1;
}

/* --- dialogs as child windows, and tool bars ------------------------------------------------ */

/* 0x0040b480: a modeless dialog for the message loop's IsDialogMessage */
HWND wm_show_modeless(LPCSTR name, DLGPROC proc)
{
    HWND hwnd = bld_create_dialog(name, main_hwnd, 0, proc, 5, 1);

    if (hwnd) {
        modeless_dialog = hwnd;
        modeless_proc = proc;
        ShowWindow(hwnd, SW_SHOW);
    }
    return hwnd;
}

/* 0x0040b4c0: MoveWindow, kept on the screen */
BOOL wm_move_on_screen(HWND hwnd, int x, int y, int w, int h, BOOL repaint)
{
    int cx = GetSystemMetrics(SM_CXSCREEN);
    int cy = GetSystemMetrics(SM_CYSCREEN);

    if (cx >= w && x + w > cx) {
        cx -= w;
        x = cx;
    }
    if (cy >= h && y + h > cy) {
        cy -= h;
        y = cy;
    }
    return MoveWindow(hwnd, x, y, w, h, repaint);
}

/* 0x0040b520: sizes the window so that the client window fits between its tool bars */
void wm_fit_client(HWND hwnd, HWND client)
{
    int top, left, bottom, right;
    RECT wr, cr2, cr;
    int extra, dw, dh;

    bld_toolbar_margins(hwnd, &left, &top, &right, &bottom);
    GetClientRect(hwnd, &cr);
    GetWindowRect(hwnd, &wr);
    GetWindowRect(client, &cr2);
    if ((GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD) && GetParent(hwnd)) {
        ScreenToClient(GetParent(hwnd), (POINT *)&wr.left);
        ScreenToClient(GetParent(hwnd), (POINT *)&wr.right);
    }
    dw = cr2.right - cr.right - cr2.left + cr.left;
    dh = cr2.bottom - cr.bottom - cr2.top + cr.top;
    if ((GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD) && GetParent(hwnd))
        MoveWindow(hwnd, wr.left, wr.top, dw - wr.left + wr.right + right + left,
                   dh - wr.top + wr.bottom + bottom + top, TRUE);
    else
        bld_move_on_screen(hwnd, wr.left, wr.top, dw - wr.left + wr.right + right + left,
                           dh - wr.top + wr.bottom + bottom + top, TRUE);
    MoveWindow(client, left, top, cr2.right - cr2.left, cr2.bottom - cr2.top, TRUE);
    GetClientRect(hwnd, &cr);
    if (cr2.bottom - cr2.top + bottom + top > cr.bottom - cr.top) {
        /* the menu bar took more lines */
        extra = cr2.bottom - cr.bottom - cr2.top + cr.top;
        if ((GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD) && GetParent(hwnd))
            MoveWindow(hwnd, wr.left, wr.top, dw - wr.left + wr.right + right + left,
                       dh - wr.top + extra + wr.bottom + bottom + top, TRUE);
        else
            bld_move_on_screen(hwnd, wr.left, wr.top, dw - wr.left + wr.right + right + left,
                               dh - wr.top + extra + wr.bottom + bottom + top, TRUE);
    }
}

/* 0x0040b760: WM_SETFOCUS: the focus goes to the client window */
void wm_focus_client(HWND hwnd)
{
    HWND child;
    int kind;

    for (child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        kind = 0;
        SendMessage(child, toolbar_msg, 0, (LPARAM)&kind);
        if (kind == 5) {
            SetFocus(child);
            return;
        }
    }
}

/* 0x0040b7d0: WM_MOVE */
void wm_focus_toolbars(HWND hwnd)
{
    HWND child;
    int kind;

    if (GetActiveWindow() != hwnd && GetActiveWindow() != main_hwnd)
        return;
    for (child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        kind = 0;
        SendMessage(child, toolbar_msg, 0, (LPARAM)&kind);
        if (kind >= 1 && kind <= 5)
            SetFocus(child);
    }
}

/* 0x0040b860: a dialog template made into a child window of parent (or of the main window):
 * kind 1 - 4 a tool bar at the top, bottom, left or right, 5 the client. A window of the same
 * kind is replaced. */
HWND wm_create_dialog(LPCSTR name, HWND parent, int param, DLGPROC proc, int kind, int on_main)
{
    int value;
    HWND child, hwnd;
    HRSRC res;
    HGLOBAL h, mem;
    DWORD size, style;
    BYTE *tpl, *p;
    const BYTE *src;

    if (on_main)
        parent = main_hwnd;
    if (!IsWindow(parent))
        return 0;
    if (mdi_client && kind == 5 && parent == main_hwnd)
        return 0;
    value = 0;
    SendMessage(parent, toolbar_msg, 0, (LPARAM)&value);
    while (parent && value) { /* up to a window that is not one of these */
        parent = GetParent(parent);
        value = 0;
        SendMessage(parent, toolbar_msg, 0, (LPARAM)&value);
    }
    if (!IsWindow(parent))
        return 0;
    for (child = GetWindow(parent, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        value = 0;
        SendMessage(child, toolbar_msg, 0, (LPARAM)&value);
        if (value == kind) {
            DestroyWindow(child);
            break;
        }
    }
    res = FindResource(main_hinstance, name, RT_DIALOG);
    if (!res)
        return 0;
    h = LoadResource(main_hinstance, res);
    if (!h)
        return 0;
    size = SizeofResource(main_hinstance, res);
    src = (const BYTE *)LockResource(h);
    if (!src)
        return 0;
    mem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!mem)
        return 0;
    tpl = (BYTE *)GlobalLock(mem);
    if (!tpl) {
        GlobalFree(mem);
        return 0;
    }
    for (p = tpl; size; size--)
        *p++ = *src++;
    if (!tpl)
        return 0;
    style = *(DWORD *)tpl;
    switch (kind) {
    case 1:
    case 2:
        *(DWORD *)tpl &= 0x5efffffd;
        *(DWORD *)tpl |= WS_CHILD | WS_CLIPSIBLINGS;
        hwnd = CreateDialogIndirectParam(main_hinstance, (LPCDLGTEMPLATE)tpl, parent, proc, 0);
        if (!hwnd)
            return 0;
        break;
    case 3:
    case 4:
        *(DWORD *)tpl &= 0x5efffffd;
        *(DWORD *)tpl |= WS_CHILD | WS_CLIPSIBLINGS;
        hwnd = CreateDialogIndirectParam(main_hinstance, (LPCDLGTEMPLATE)tpl, parent, proc, 0);
        if (!hwnd)
            return 0;
        break;
    case 5:
        *(DWORD *)tpl &= 0x5e33ff7d;
        *(DWORD *)tpl |= WS_CHILD | WS_CLIPSIBLINGS;
        hwnd = CreateDialogIndirectParam(main_hinstance, (LPCDLGTEMPLATE)tpl, parent, proc, 0);
        if (!hwnd)
            return 0;
        bld_fit_client(parent, hwnd);
        SetFocus(hwnd);
        break;
    default:
        hwnd = (HWND)mem; /* BUG: no window; the template's memory handle is returned */
        break;
    }
    *(DWORD *)tpl = style;
    GlobalUnlock(mem);
    GlobalFree(mem);
    if (param == WM_COMMAND && kind != 5) {
        for (child = GetWindow(parent, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
            value = 0;
            SendMessage(child, toolbar_msg, 0, (LPARAM)&value);
            if (value == 5) {
                bld_fit_client(parent, child);
                break;
            }
        }
    }
    {
        RECT rc;

        GetClientRect(parent, &rc);
        PostMessage(parent, WM_SIZE, 0, MAKELONG(rc.right - rc.left, rc.bottom - rc.top));
    }
    return hwnd;

}

MATCH_PAD(wm_toolbar_margins, 7)
/* 0x0040bbd0: the room the tool bars take on each side */
void wm_toolbar_margins(HWND hwnd, int *left, int *top, int *right, int *bottom)
{
    int kind;
    RECT r;
    HWND child;

    *bottom = 0;
    *right = 0;
    *top = 0;
    *left = 0;
    for (child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        kind = 0;
        SendMessage(child, toolbar_msg, 0, (LPARAM)&kind);
        GetWindowRect(child, &r);
        ScreenToClient(hwnd, (POINT *)&r.left);
        ScreenToClient(hwnd, (POINT *)&r.right);
        switch (kind) {
        case 1:
            *top = r.bottom - r.top;
            break;
        case 2:
            *bottom = r.bottom - r.top;
            break;
        case 3:
            *left = r.right - r.left;
            break;
        case 4:
            *right = r.right - r.left;
            break;
        }
    }
}

/* 0x0040bcd0: WM_SIZE: the tool bars along the edges, the client between them */
int wm_layout_toolbars(HWND hwnd, UINT msg, WPARAM type, int cx, int cy, int corners)
{
    int top, left, bottom, right;
    int kind;
    RECT r;
    HWND child;

    if (type != SIZE_RESTORED && type != SIZE_MAXIMIZED)
        return 0;
    bld_toolbar_margins(hwnd, &left, &top, &right, &bottom);
    for (child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        kind = 0;
        SendMessage(child, toolbar_msg, 0, (LPARAM)&kind);
        GetWindowRect(child, &r);
        ScreenToClient(hwnd, (POINT *)&r.left);
        ScreenToClient(hwnd, (POINT *)&r.right);
        switch (kind) {
        case 1:
            r.bottom -= r.top;
            if (!corners) {
                r.left = left;
                r.right = cx - right - left;
            } else {
                r.left = 0;
                r.right = cx;
            }
            r.top = 0;
            MoveWindow(child, r.left, 0, r.right, r.bottom, TRUE);
            InvalidateRect(child, NULL, TRUE);
            break;
        case 2:
            r.bottom -= r.top;
            if (!corners) {
                r.left = left;
                r.right = cx - right - left;
            } else {
                r.left = 0;
                r.right = cx;
            }
            r.top = cy - r.bottom;
            MoveWindow(child, r.left, r.top, r.right, r.bottom, TRUE);
            InvalidateRect(child, NULL, TRUE);
            break;
        case 3:
            r.right -= r.left;
            r.left = 0;
            if (corners) {
                r.top = top;
                r.bottom = cy - top - bottom;
            } else {
                r.top = 0;
                r.bottom = cy;
            }
            MoveWindow(child, 0, r.top, r.right, r.bottom, TRUE);
            InvalidateRect(child, NULL, TRUE);
            break;
        case 4:
            r.right -= r.left;
            r.left = cx - r.right;
            if (corners) {
                r.top = top;
                r.bottom = cy - top - bottom;
            } else {
                r.top = 0;
                r.bottom = cy;
            }
            MoveWindow(child, r.left, r.top, r.right, r.bottom, TRUE);
            InvalidateRect(child, NULL, TRUE);
            break;
        case 5:
            GetClientRect(hwnd, &r);
            r.left += left;
            r.top += top;
            r.right -= right;
            r.bottom -= bottom;
            MoveWindow(child, r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
            break;
        }
    }
    if (mdi_client && hwnd == main_hwnd) {
        GetClientRect(hwnd, &r);
        r.left += left;
        r.top += top;
        r.right -= right;
        r.bottom -= bottom;
        MoveWindow(mdi_client, r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
    }
    return 1;
}

MATCH_PAD(wm_mdi_command, 12)
/* 0x0040c010: the MDI commands of the Window menu */
int wm_mdi_command(HWND hwnd, UINT msg)
{
    LRESULT active;

    if (mdi_client) {
        if (msg == WM_MDIGETACTIVE) { /* close the active child */
            active = SendMessage(mdi_client, WM_MDIGETACTIVE, 0, 0);
            if (active)
                SendMessage(mdi_client, WM_MDIDESTROY, (WPARAM)active, 0);
            return 1;
        }
        SendMessage(mdi_client, msg, 0, 0);
        return 1;
    }
    return 0;

}

/* 0x0040c070: grows the window to show all of its children (and a margin) */
int wm_fit_children(HWND hwnd, int hmargin, int vmargin)
{
    int bottom, right;
    RECT cr, wr, now;
    int cx, cy;
    int kind;
    HWND child;

    bld_children_extent(hwnd, &right, &bottom);
    right += hmargin;
    bottom += vmargin;
    GetClientRect(hwnd, &cr);
    if (right <= cr.right && bottom <= cr.bottom)
        return 1;
    if (right > cr.right)
        cr.right = right;
    if (bottom > cr.bottom)
        cr.bottom = bottom;
    GetWindowRect(hwnd, &wr);
    if (!(GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD))
        ClientToScreen(hwnd, (POINT *)&cr.left);
    else
        ScreenToClient(GetParent(hwnd), (POINT *)&wr.left);
    cr.right += cr.left;
    cr.bottom += cr.top;
    AdjustWindowRectEx(&cr, GetWindowLong(hwnd, GWL_STYLE), GetMenu(hwnd) != NULL,
                       GetWindowLong(hwnd, GWL_EXSTYLE));
    if (wr.top != cr.top) {
        cr.bottom += wr.top - cr.top;
        cr.top = wr.top;
    }
    if (wr.left != cr.left) {
        cr.right += wr.left - cr.left;
        cr.left = wr.left;
    }
    cx = GetSystemMetrics(SM_CXSCREEN);
    cy = GetSystemMetrics(SM_CYSCREEN);
    if (cr.right - cr.left <= cx && cx < cr.right)
        cr.left += cx - cr.right;
    if (cr.bottom - cr.top <= cy && cy < cr.bottom)
        cr.top += cy - cr.bottom;
    MoveWindow(hwnd, cr.left, cr.top, cr.right - cr.left, cr.bottom - cr.top, TRUE);
    GetClientRect(hwnd, &now);
    if (bottom != now.bottom) {
        cr.bottom += bottom - now.bottom;
        MoveWindow(hwnd, cr.left, cr.top, cr.right - cr.left, cr.bottom - cr.top, TRUE);
    }
    if (right != now.right) {
        cr.right += right - now.right;
        MoveWindow(hwnd, cr.left, cr.top, cr.right - cr.left, cr.bottom - cr.top, TRUE);
    }
    kind = 0;
    SendMessage(hwnd, toolbar_msg, 0, (LPARAM)&kind);
    if (kind >= 1 && kind <= 4) {
        for (child = GetWindow(GetParent(hwnd), GW_CHILD); child;
             child = GetWindow(child, GW_HWNDNEXT)) {
            kind = 0;
            SendMessage(child, toolbar_msg, 0, (LPARAM)&kind);
            if (kind == 5)
                break;
        }
        if (child)
            bld_fit_client(GetParent(hwnd), child);
    } else if (kind == 5) {
        for (child = GetWindow(GetParent(hwnd), GW_CHILD); child;
             child = GetWindow(child, GW_HWNDNEXT)) {
            kind = 0;
            SendMessage(child, toolbar_msg, 0, (LPARAM)&kind);
            if (kind == 5)
                break;
        }
        if (child)
            bld_fit_client(GetParent(hwnd), child);
    }
    return 1;
}

/* --- fonts and brushes of controls, kept as window properties ------------------------------- */

/* 0x0040c370 */
int wm_set_control_font(HWND dlg, int id, int height, int width, int escapement,
                        int orientation, int weight, BYTE italic, BYTE underline, BYTE strike,
                        BYTE charset, BYTE out_precision, BYTE clip_precision, BYTE quality,
                        BYTE pitch, LPCSTR face)
{
    HWND ctrl = GetDlgItem(dlg, id);
    HFONT font;

    if (!ctrl)
        return 0;
    font = CreateFont(height, width, escapement, orientation, weight, italic, underline, strike,
                      charset, out_precision, clip_precision, quality, pitch, face);
    if (font) {
        SetProp(ctrl, "BLDCTRLPROPHFONT", font);
        SendDlgItemMessage(dlg, id, WM_SETFONT, (WPARAM)font, TRUE);
        return 1;
    }
    return 0;
}

/* 0x0040c420 */
int wm_free_control_font(HWND dlg, int id)
{
    HWND ctrl = GetDlgItem(dlg, id);
    HFONT font;

    if (!ctrl)
        return 0;
    font = (HFONT)GetProp(ctrl, "BLDCTRLPROPHFONT");
    if (font) {
        SendDlgItemMessage(dlg, id, WM_SETFONT, 0, 0);
        DeleteObject(font);
        RemoveProp(ctrl, "BLDCTRLPROPHFONT");
        return 1;
    }
    return 0;
}

/* 0x0040c490: the window's brush, lined up with the scrolled client */
HBRUSH wm_select_brush(HWND hwnd, HDC dc)
{
    HBRUSH brush = (HBRUSH)GetProp(hwnd, "BLDPROPHBRUSH");
    int hs, vs;
    int x, y;
    POINT org;

    if (brush) {
        UnrealizeObject(brush);
        GetBrushOrgEx(dc, &org);
        x = org.x;
        y = org.y;
        bld_get_scroll(hwnd, &hs, &vs);
        hs = x - hs;
        vs = y - vs;
        SetBrushOrgEx(dc, hs, vs, NULL);
        SelectObject(dc, brush);
    }
    return brush;
}

/* 0x0040c520 */
int wm_set_brush(HWND hwnd, COLORREF colour)
{
    HBRUSH brush;

    if (!hwnd)
        return 0;
    brush = CreateSolidBrush(colour);
    if (brush) {
        SetProp(hwnd, "BLDPROPHBRUSH", brush);
        return 1;
    }
    return 0;

}

/* 0x0040c560 */
int wm_set_pattern_brush(HWND hwnd, LPCSTR bitmap)
{
    HBRUSH brush;
    HBITMAP bmp;


    if (!hwnd)
        return 0;
    bmp = bld_load_bitmap(main_hinstance, bitmap);
    if (bmp) {
        brush = CreatePatternBrush(bmp);
        DeleteObject(bmp);
        if (brush) {
            SetProp(hwnd, "BLDPROPHBRUSH", brush);
            return 1;
        }
    }
    return 0;

}

/* 0x0040c5c0 */
int wm_free_brush(HWND hwnd)
{
    HBRUSH brush;

    if (!hwnd)
        return 0;
    brush = (HBRUSH)GetProp(hwnd, "BLDPROPHBRUSH");
    if (brush) {
        DeleteObject(brush);
        RemoveProp(hwnd, "BLDPROPHBRUSH");
        return 1;
    }
    return 0;

}

/* 0x0040c600 */
HBRUSH wm_stock_brush(HWND hwnd, int stock)
{
    HBRUSH brush = (HBRUSH)GetStockObject(stock);

    if (!brush)
        brush = bld_class_brush(hwnd);
    return brush;
}

/* 0x0040c620 */
HBRUSH wm_control_brush(HWND ctrl)
{
    HBRUSH brush = (HBRUSH)GetProp(ctrl, "BLDPROPHBRUSH");

    if (!brush)
        brush = bld_class_brush(ctrl);
    return brush;
}

/* 0x0040c640: the grey for a standard control, else the class's background, else white */
HBRUSH wm_class_brush(HWND hwnd)
{
    HBRUSH brush = wm_ctl_colour(hwnd, NULL);

    if (!brush) {
        brush = (HBRUSH)(intptr_t)GetClassLong(hwnd, GCL_HBRBACKGROUND);
        if (!brush) {
            HGDIOBJ obj = GetStockObject(WHITE_BRUSH);
            brush = obj ? (HBRUSH)obj : NULL;
        }
    }
    return brush;
}

/* --- help ----------------------------------------------------------------------------------- */

/* 0x0040c680: F1 (shift 0) or Shift+F1 (shift 1) is down, without Ctrl or Alt */
int wm_help_key(int shift)
{
    if (GetKeyState(VK_F1) >= 0)
        return 0;
    if (shift) {
        if (GetKeyState(VK_SHIFT) >= 0)
            return 0;
    } else if (GetKeyState(VK_SHIFT) < 0)
        return 0;
    if (GetKeyState(VK_CONTROL) < 0)
        return 0;
    if (GetKeyState(VK_MENU) < 0)
        return 0;
    return 1;
}

/* 0x0040c6e0: the message loop's filter: Shift+F1 starts help mode, F1 asks for help on the
 * active window (the active MDI child) */
void wm_help_filter(MSG *msg)
{
    HWND hwnd;
    WPARAM mdi;
    HCURSOR cursor;
    LRESULT active;

    if (msg->message != WM_KEYDOWN)
        return;
    if (bld_help_key(1)) {
        if (GetMenu(GetActiveWindow())) {
            help_mode = 1;
            cursor = LoadCursor(main_hinstance, "HELP");
            if (cursor)
                SetCursor(cursor);
        }
        return;
    }
    mdi = 0;
    if (bld_help_key(0)) {
        help_mode = 0;
        hwnd = GetActiveWindow();
        if (mdi_client && hwnd == main_hwnd) {
            active = SendMessage(mdi_client, WM_MDIGETACTIVE, 0, 0);
            if (active) {
                hwnd = (HWND)active;
                mdi = 1;
            }
        }
        PostMessage(hwnd, help_msg, mdi, 0);
    }
}

/* 0x0040c7a0: WinHelp with the help file next to the program */
BOOL wm_help(HWND hwnd, UINT command, DWORD data)
{
    char path[256];

    bld_help_path(path);
    SetCursor(LoadCursor(NULL, IDC_WAIT));
    return WinHelp(hwnd, path, command, data);
}

/* 0x0040c800: the run-time's part of every window and dialog procedure: grey controls (when
 * the program asked for them), the help messages and help mode. 1 when it handled the message;
 * *result is the procedure's result. */
int wm_user_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, int kind, LRESULT *result,
                 int is_dialog)
{
    HCURSOR cursor;

    if (grey_controls & 1) {
        switch (msg) {
        case WM_CTLCOLORMSGBOX:
        case WM_CTLCOLORLISTBOX:
            *result = (LRESULT)wm_ctl_colour((HWND)lparam, (HDC)wparam);
            return 0;
        case WM_CTLCOLOREDIT:
            if (!(grey_controls & 0x10))
                return 0;
            goto grey;
        case WM_CTLCOLORBTN:
            if (!(grey_controls & 2))
                return 0;
            goto grey;
        case WM_CTLCOLORSCROLLBAR:
            if (!(grey_controls & 0x20))
                return 0;
            goto grey;
        case WM_CTLCOLORSTATIC:
            if (!(grey_controls & 0x40))
                return 0;
            goto grey;
        case WM_CTLCOLORDLG:
        grey:
            SetBkColor((HDC)wparam, GREY);
            if (!grey_brush)
                grey_brush = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
            *result = (LRESULT)grey_brush;
            return 0;
        }
    }
    if (!help_enabled)
        return 0;
    if (msg == help_msg) {
        if (lparam) {
            bld_help(hwnd, HELP_CONTEXT, (DWORD)lparam);
            return 1;
        }
        if (wparam)
            PostMessage(main_hwnd, help_msg, 0, 0);
    }
    switch (msg) {
    case WM_DESTROY:
        if (main_hwnd == hwnd)
            bld_help(hwnd, HELP_QUIT, 0);
        return 0;
    case WM_ACTIVATE:
        help_mode = 0;
        return 0;
    case WM_SETCURSOR:
        if (!help_mode)
            return 0;
        cursor = LoadCursor(main_hinstance, "HELP");
        if (!cursor)
            return 0;
        SetCursor(cursor);
        *result = 1;
        if (is_dialog)
            SetWindowLong(hwnd, DWL_MSGRESULT, 1);
        return 1;
    case WM_KEYDOWN:
        if (wparam != VK_ESCAPE || !help_mode)
            return 0;
        help_mode = 0;
        SetCursor((HCURSOR)(intptr_t)GetClassLong(GetActiveWindow(), GCL_HCURSOR));
        return 0;
    case WM_COMMAND:
        if (!help_mode)
            return 0;
        help_mode = 0;
        if (!(GetKeyState(VK_ESCAPE) & 0x8000)) {
            if (!lparam && (HIWORD(wparam) == 0 || HIWORD(wparam) == 1))
                bld_post_help(hwnd, msg, wparam, lparam); /* help on the menu command */
            else
                PostMessage(hwnd, help_msg, 0, 0);
        }
        SetCursor((HCURSOR)(intptr_t)GetClassLong(GetActiveWindow(), GCL_HCURSOR));
        *result = 1;
        return 1;
    case WM_ENTERIDLE:
        if (wparam == MSGF_MENU && bld_help_key(0)) { /* F1 on a menu item: choose it */
            help_mode = 1;
            PostMessage(GetActiveWindow(), WM_KEYDOWN, VK_RETURN, 0);
            *result = 0;
            return 1;
        }
        if (bld_help_key(1)) {
            if (GetMenu(GetActiveWindow())) {
                help_mode = 1;
                cursor = LoadCursor(main_hinstance, "HELP");
                if (cursor)
                    SetCursor(cursor);
            }
            *result = 0;
            return 1;
        }
        if (bld_help_key(0)) {
            help_mode = 0;
            PostMessage(GetActiveWindow(), help_msg, 0, 0);
            *result = 0;
            return 1;
        }
        if (!help_mode || wparam != MSGF_DIALOGBOX)
            return 0;
        if (GetKeyState(VK_ESCAPE) & 0x8000) {
            help_mode = 0;
            SetCursor((HCURSOR)(intptr_t)GetClassLong(GetActiveWindow(), GCL_HCURSOR));
        }
        *result = 0;
        return 1;
    }
    return 0;
}

/* 0x0040cc10: the grey brush for the standard controls the program asked to have grey */
HBRUSH wm_ctl_colour(HWND ctrl, HDC dc)
{
    char cls[24];

    if (!ctrl)
        return 0;
    if (!control_grey_brush)
        control_grey_brush = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    if (!GetClassName(ctrl, cls, 20))
        return 0;
    if (!lstrcmpi(cls, "EDIT")) {
        if (!(grey_controls & 0x10))
            return 0;
    } else if (!lstrcmpi(cls, "COMBOBOX")) {
        if (!(grey_controls & 4))
            return 0;
    } else if (!lstrcmpi(cls, "LISTBOX")) {
        if (!(grey_controls & 8))
            return 0;
    } else if (!lstrcmpi(cls, "BUTTON")) {
        if (!(grey_controls & 2))
            return 0;
    } else if (!lstrcmpi(cls, "SCROLLBAR")) {
        if (!(grey_controls & 0x20))
            return 0;
    } else if (lstrcmpi(cls, "STATIC") || !(grey_controls & 0x40))
        return 0;
    if (dc)
        SetBkColor(dc, GREY);
    return control_grey_brush;
}

MATCH_PAD(wm_def_proc, 3)
/* 0x0040cd50: DefWindowProc, or the MDI frame's and children's */
LRESULT wm_def_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (!mdi_client)
        return DefWindowProc(hwnd, msg, wparam, lparam);
    if (main_hwnd == hwnd)
        return DefFrameProc(hwnd, mdi_client, msg, wparam, lparam);
    if (GetParent(hwnd) == mdi_client)
        return DefMDIChildProc(hwnd, msg, wparam, lparam);
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

/* --- the modeless dialogs the message loop hands messages to -------------------------------- */

/* 0x0040cdd0 */
int wm_add_modeless(HWND hwnd, DLGPROC proc)
{
    ModelessEntry *list;

    if (!modeless_list)
        modeless_list = GlobalAlloc(GMEM_MOVEABLE, 1);
    modeless_list = GlobalReAlloc(modeless_list, (modeless_count + 2) * sizeof(ModelessEntry), GMEM_MOVEABLE);
    if (!modeless_list)
        return 0;
    list = (ModelessEntry *)GlobalLock(modeless_list);
    if (!list)
        return 0;
    list += modeless_count;
    list->hwnd = hwnd;
    list->proc = proc;
    GlobalUnlock(modeless_list);
    modeless_count++;
    return 1;
}

/* 0x0040ce60: and the parent is told to lay out its children again */
int wm_remove_modeless(HWND hwnd)
{
    ModelessEntry *list = (ModelessEntry *)GlobalLock(modeless_list);
    int found, i;
    HWND parent;
    RECT rc;

    if (!list)
        return 0;
    found = -1;
    for (i = 0; i < modeless_count && found == -1; i++)
        if (list[i].hwnd == hwnd)
            found = i;
    if (found == -1) {
        GlobalUnlock(modeless_list);
        return 0;
    }
    for (i = found + 1; i < modeless_count; i++)
        list[i - 1] = list[i];
    GlobalUnlock(modeless_list);
    if (--modeless_count)
        modeless_list = GlobalReAlloc(modeless_list, modeless_count * sizeof(ModelessEntry), GMEM_MOVEABLE);
    else {
        GlobalFree(modeless_list);
        modeless_list = 0;
    }
    parent = GetParent(hwnd);
    if (IsWindow(parent)) {
        GetClientRect(parent, &rc);
        PostMessage(parent, WM_SIZE, 0, MAKELONG(rc.right - rc.left, rc.bottom - rc.top));
    }
    return 1;
}

/* 0x0040cf90: 1 when one of the modeless dialogs took the message */
int wm_modeless_message(MSG *msg)
{
    ModelessEntry *list;
    int i;

    if (!modeless_list)
        return 0;
    list = (ModelessEntry *)GlobalLock(modeless_list);
    if (!list)
        return 0;
    for (i = 0; i < modeless_count; i++) {
        if (IsDialogMessage(list[i].hwnd, msg)) {
            GlobalUnlock(modeless_list);
            return 1;
        }
    }
    GlobalUnlock(modeless_list);
    return 0;
}

/* --- the functions the generated code calls -------------------------------------------------- */

/* 0x0040d010 */
int bld_message_box(HWND owner, UINT id, LPCSTR extra, UINT flags)
{
    return wm_message_box(owner, id, extra, flags);
}

/* 0x0040d030 */
int bld_draw_bitmap(HDC dc, LPCSTR name, int x, int y, int w, int h, DWORD rop, int stretch)
{
    return wm_draw_bitmap(dc, name, x, y, w, h, rop, stretch);
}

/* 0x0040d070 */
int bld_draw_item_icon(DRAWITEMSTRUCT *dis, LPCSTR name)
{
    return wm_draw_item_icon(dis, name);
}

/* 0x0040d090 */
int bld_draw_item_bitmap(DRAWITEMSTRUCT *dis, LPCSTR name, int stretch)
{
    return wm_draw_item_bitmap(dis, name, stretch);
}

/* 0x0040d0b0 */
int bld_paint_icon(HWND dlg, PAINTSTRUCT *ps, LPCSTR name, int id)
{
    return wm_paint_icon(dlg, ps, name, id);
}

/* 0x0040d0d0 */
int bld_paint_bitmap(HWND hwnd, PAINTSTRUCT *ps, LPCSTR name, int id, int stretch,
                     int in_control)
{
    return wm_paint_bitmap(hwnd, ps, name, id, stretch, in_control);
}

/* 0x0040d100 */
int bld_draw_button(DRAWITEMSTRUCT *dis, LPCSTR name, int is_bitmap, int stretch)
{
    return wm_draw_button(dis, name, is_bitmap, stretch);
}

/* 0x0040d120 */
int bld_draw_bitmap_button(DRAWITEMSTRUCT *dis, LPCSTR up, LPCSTR focus, LPCSTR down,
                           LPCSTR disabled, int stretch)
{
    return wm_draw_bitmap_button(dis, up, focus, down, disabled, stretch);
}

/* 0x0040d150 */
int bld_draw_icon_button(DRAWITEMSTRUCT *dis, LPCSTR up, LPCSTR focus, LPCSTR down,
                         LPCSTR disabled)
{
    return wm_draw_icon_button(dis, up, focus, down, disabled);
}

/* 0x0040d180 */
int bld_draw_3d_button(HWND hwnd, DRAWITEMSTRUCT *dis)
{
    return wm_draw_3d_button(hwnd, dis);
}

/* 0x0040d1a0 */
HBITMAP bld_load_bitmap(HINSTANCE inst, LPCSTR name)
{
    return LoadBitmap(inst, name);
}

/* 0x0040d1c0 */
void bld_get_scroll(HWND hwnd, int *h, int *v)
{
    wm_get_scroll(hwnd, h, v);
}

/* 0x0040d1e0 */
void bld_set_scroll(HWND hwnd, int h, int v)
{
    wm_set_scroll(hwnd, h, v);
}

/* 0x0040d200 */
int bld_clear_scroll(HWND hwnd)
{
    return wm_clear_scroll(hwnd);
}

/* 0x0040d210 */
void bld_children_extent(HWND hwnd, int *right, int *bottom)
{
    wm_children_extent(hwnd, right, bottom);
}

/* 0x0040d230 */
void bld_scroll_range(HWND hwnd, int *hrange, int *vrange, int hpos, int vpos, int hmargin,
                      int vmargin)
{
    wm_scroll_range(hwnd, hrange, vrange, hpos, vpos, hmargin, vmargin);
}

/* 0x0040d260 */
int bld_scroll(HWND hwnd, UINT msg, WPARAM code, LPARAM pos, int vline, int hline, int vpage,
               int hpage, int hmargin, int vmargin, int repaint)
{
    return wm_scroll(hwnd, msg, code, pos, vline, hline, vpage, hpage, hmargin, vmargin,
                     repaint);
}

/* 0x0040d2a0 */
HWND bld_show_modeless(LPCSTR name, DLGPROC proc)
{
    return wm_show_modeless(name, proc);
}

/* 0x0040d2c0 */
BOOL bld_move_on_screen(HWND hwnd, int x, int y, int w, int h, BOOL repaint)
{
    return wm_move_on_screen(hwnd, x, y, w, h, repaint);
}

/* 0x0040d2f0 */
void bld_fit_client(HWND hwnd, HWND client)
{
    wm_fit_client(hwnd, client);
}

/* 0x0040d310 */
void bld_focus_client(HWND hwnd)
{
    wm_focus_client(hwnd);
}

/* 0x0040d320 */
void bld_focus_toolbars(HWND hwnd)
{
    wm_focus_toolbars(hwnd);
}

/* 0x0040d330 */
HWND bld_create_dialog(LPCSTR name, HWND parent, int param, DLGPROC proc, int kind, int on_main)
{
    return wm_create_dialog(name, parent, param, proc, kind, on_main);
}

/* 0x0040d360 */
void bld_toolbar_margins(HWND hwnd, int *left, int *top, int *right, int *bottom)
{
    wm_toolbar_margins(hwnd, left, top, right, bottom);
}

/* 0x0040d390 */
int bld_layout_toolbars(HWND hwnd, UINT msg, WPARAM type, int cx, int cy, int corners)
{
    return wm_layout_toolbars(hwnd, msg, type, cx, cy, corners);
}

/* 0x0040d3c0 */
int bld_mdi_command(HWND hwnd, UINT msg)
{
    return wm_mdi_command(hwnd, msg);
}

/* 0x0040d3e0 */
int bld_fit_children(HWND hwnd, int hmargin, int vmargin)
{
    return wm_fit_children(hwnd, hmargin, vmargin);
}

/* 0x0040d400 */
int bld_set_control_font(HWND dlg, int id, int height, int width, int escapement,
                         int orientation, int weight, BYTE italic, BYTE underline, BYTE strike,
                         BYTE charset, BYTE out_precision, BYTE clip_precision, BYTE quality,
                         BYTE pitch, LPCSTR face)
{
    return wm_set_control_font(dlg, id, height, width, escapement, orientation, weight, italic,
                               underline, strike, charset, out_precision, clip_precision,
                               quality, pitch, face);
}

/* 0x0040d460 */
int bld_free_control_font(HWND dlg, int id)
{
    return wm_free_control_font(dlg, id);
}

/* 0x0040d480 */
HBRUSH bld_select_brush(HWND hwnd, HDC dc)
{
    return wm_select_brush(hwnd, dc);
}

/* 0x0040d4a0 */
int bld_set_brush(HWND hwnd, COLORREF colour)
{
    return wm_set_brush(hwnd, colour);
}

/* 0x0040d4c0 */
int bld_set_pattern_brush(HWND hwnd, LPCSTR bitmap)
{
    return wm_set_pattern_brush(hwnd, bitmap);
}

/* 0x0040d4e0 */
int bld_free_brush(HWND hwnd)
{
    return wm_free_brush(hwnd);
}

/* 0x0040d4f0: WM_CTLCOLORDLG: the hollow brush for kind 5 (a client), else none */
HBRUSH bld_dialog_brush(HWND hwnd, int kind)
{
    if (kind == 5)
        return wm_stock_brush(hwnd, kind);
    return 0;
}

/* 0x0040d510: the brush of controls 0x81 - 0x83 (the dialogs' backgrounds), else none */
HBRUSH bld_control_brush(HWND ctrl)
{
    int id = GetDlgCtrlID(ctrl);

    if (id == 0x81 || id == 0x82 || id == 0x83)
        return wm_control_brush(ctrl);
    return 0;
}

/* 0x0040d540 */
HBRUSH bld_class_brush(HWND hwnd)
{
    return wm_class_brush(hwnd);
}

/* 0x0040d550 */
int bld_help_key(int shift)
{
    return wm_help_key(shift);
}

/* 0x0040d560 */
void bld_help_filter(MSG *msg)
{
    wm_help_filter(msg);
}

/* 0x0040d570 */
BOOL bld_help(HWND hwnd, UINT command, DWORD data)
{
    return wm_help(hwnd, command, data);
}

/* 0x0040d590 */
int bld_runtime_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, int kind,
                     LRESULT *result, int is_dialog)
{
    return wm_user_proc(hwnd, msg, wparam, lparam, kind, result, is_dialog);
}

/* 0x0040d5c0 */
LRESULT bld_def_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return wm_def_proc(hwnd, msg, wparam, lparam);
}

/* 0x0040d5e0 */
int bld_add_modeless(HWND hwnd, DLGPROC proc)
{
    return wm_add_modeless(hwnd, proc);
}

/* 0x0040d600 */
int bld_remove_modeless(HWND hwnd)
{
    return wm_remove_modeless(hwnd);
}

/* 0x0040d610 */
int bld_modeless_message(MSG *msg)
{
    return wm_modeless_message(msg);
}
