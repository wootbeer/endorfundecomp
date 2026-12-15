/* window.c: the game window's painting, keys and mouse (0x0041c400-0x0041cd70, one object).
 *
 * "Playing" means the mouse is captured: the cursor is hidden and kept at the window's
 * centre, and a move of more than the mouse sensitivity (in pixels) left, right, up or down
 * rolls the cube that way. Directions: 0 left, 1 right, 2 up, 3 down, -1 none.
 * Functions of other files still unnamed are left as sub_XXXXXX.
 */
#include "endorfun.h"

/* 0x0042bc64 */ int window_unused_flag;
/* 0x0042bc68 */ int mouse_dir;               /* direction the mouse asks for */
/* 0x0042bc6c */ int playing;                 /* the mouse is captured */
/* 0x0042bc70 */ int last_key;                /* the key giving key_dir */
/* 0x0042bc74 */ HWND game_hwnd;
/* 0x0042bc78 */ POINT saved_cursor;          /* where the cursor was before playing */
/* 0x0042bc80 */ POINT mouse_pos;             /* last position while not playing */
/* 0x0042bc88 */ int mouse_last_dir;
/* 0x0042bc8c */ int mouse_centre_x;          /* screen coordinates */
/* 0x0042bc90 */ int mouse_centre_y;
/* 0x00435f80 */ int key_dir = -1;            /* direction of the key held down */
/* 0x00435f84 */ int mouse_sensitivity EXE_DATA(0x00435f84);
/* 0x00435f90 */ char window_text_probe[] = "S";

/* 0x0041c400: WM_PAINT */
int window_paint(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT wr, cr;
    PAINTSTRUCT ps;
    POINT pt; /* pt.x is not set: only y is used */

    GetWindowRect(hwnd, &wr);
    GetClientRect(game_hwnd, &cr);
    BeginPaint(hwnd, &ps);
    if (cr.right - cr.left > 640 || cr.bottom - cr.top > 480)
        FillRect(ps.hdc, &cr, (HBRUSH)GetStockObject(BLACK_BRUSH));
    EndPaint(hwnd, &ps);
    pt.y = cr.top;
    ClientToScreen(hwnd, &pt);
    if (wr.top < 0)
        wr.top = 0;
    board_window_resized(&cr, pt.y - wr.top);
    if (!g_435f8c) {
        board_show();
        if (game_get_lost())
            window_show_status();
        quick_buttons_show();
    } else {
        g_435f8c = 0;
    }
    return 0;
}

/* 0x0041c4f0 */
void window_clear(void)
{
    RECT r;
    HDC dc;

    GetClientRect(game_hwnd, &r);
    dc = GetDC(game_hwnd);
    FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
    ReleaseDC(game_hwnd, dc);
}

/* 0x0041c540: white text centred on the board */
void window_draw_text(const char *text)
{
    RECT cr, r;
    HDC dc;
    int y, mode;

    GetClientRect(game_hwnd, &cr);
    r = cr;
    r.bottom = cr.top;
    dc = GetDC(game_hwnd);
    DrawText(dc, text, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_CENTER);
    y = board_get_origin_y() - r.bottom / 2 + 240;
    r.right = cr.right;
    r.top = y;
    r.bottom += y;
    r.left = cr.left;
    SetTextColor(dc, RGB(255, 255, 255));
    mode = SetBkMode(dc, TRANSPARENT);
    DrawText(dc, text, -1, &r, DT_WORDBREAK | DT_CENTER);
    SetBkMode(dc, mode);
    SetTextColor(dc, RGB(0, 0, 0));
    ReleaseDC(game_hwnd, dc);
}

/* 0x0041c630 */
void window_show_status(void)
{
    window_draw_text(level_message());
}

/* 0x0041c640: WM_CREATE: size the window for a 496 x 376 board plus the status line and
 * centre it on the desktop */
int window_create(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT desk, wr, cr;
    int h, status_h, w, ht;

    game_hwnd = hwnd;
    GetWindowRect(GetDesktopWindow(), &desk);
    GetWindowRect(hwnd, &wr);
    GetClientRect(hwnd, &cr);
    text_size(hwnd, window_text_probe, NULL, &h);
    game_set_ui_c(h * 5 / 2);
    status_h = game_get_ui_c();
    ht = status_h - cr.bottom - wr.top + cr.top + wr.bottom + 396 - 20;
    w = cr.left - cr.right + wr.right - wr.left + 496;
    MoveWindow(hwnd, (desk.right - desk.left - w) / 2, (desk.bottom - desk.top - ht) / 2, w, ht,
               FALSE);
    return 0;
}

/* 0x0041c710 */
int window_size(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    quick_buttons_hide();
    InvalidateRect(hwnd, NULL, TRUE);
    return 0;
}

/* 0x0041c730: put the Options menu's check marks right */
void window_check_menu(void)
{
    HMENU menu = GetMenu(game_hwnd);

    CheckMenuItem(menu, 4010, palette_cycling_enabled() ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4011, cube_get_textured() ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4009, sound_get_mode() == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4008, sound_get_mode() == 2 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4007, sound_get_mode() == 0 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4012, game_get_show_status() ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4013, game_get_save_alert() ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(menu, 4014, quick_buttons_get() ? MF_CHECKED : MF_UNCHECKED);
}

/* 0x0041c820: WM_KEYDOWN */
int window_key_down(HWND hwnd, UINT msg, WPARAM key, LPARAM lparam)
{
    int dir;

    if (GetKeyState(VK_MENU) < 0 || GetKeyState(VK_CONTROL) < 0)
        dir = -1;
    else
        dir = keymap_direction(key);
    if (dir >= 0 && (game_playing() || game_paused())) {
        if (!playing && game_paused())
            window_start_playing();
        last_key = key;
        key_dir = dir;
        return 0;
    }
    switch (key) {
    case VK_RETURN:
        if (!playing)
            window_start_playing();
        else
            window_stop_playing();
        return 0;
    case VK_ESCAPE:
    case VK_SPACE:
        window_stop_playing();
        return 0;
    case 'N':
        if (!playing && quick_buttons_shown())
            ui_new_game(hwnd, msg, key, lparam);
        return 0;
    case 'P':
    case 'R':
        if (!playing && quick_buttons_shown())
            ui_replay(hwnd, msg, key, lparam);
        return 0;
    }
    return 0;
}

/* 0x0041c9a0: WM_KEYUP */
LRESULT window_key_up(HWND hwnd, UINT msg, WPARAM key, LPARAM lparam)
{
    if (last_key == (int)key)
        key_dir = -1;
    return bld_def_proc(hwnd, msg, key, lparam);
}

/* 0x0041c9d0 */
void window_focus(void)
{
    SetFocus(game_hwnd);
}

/* 0x0041c9e0 */
HWND window_get_hwnd(void)
{
    return game_hwnd;
}

/* 0x0041c9f0 */
void window_invalidate(void)
{
    InvalidateRect(game_hwnd, NULL, TRUE);
}

/* 0x0041ca10: capture the mouse and start (or go on with) the game */
void window_start_playing(void)
{
    HCURSOR old;
    RECT desk, wr;

    GetCursorPos(&saved_cursor);
    old = SetCursor(LoadCursor(NULL, IDC_WAIT));
    game_resume(0);
    SetCursor(old);
    while (ShowCursor(FALSE) >= 0)
        ;
    overcoat_show(game_hwnd, 0, 0, 0);
    GetWindowRect(GetDesktopWindow(), &desk);
    GetWindowRect(game_hwnd, &wr);
    mouse_centre_x = (wr.right + wr.left) / 2;
    mouse_centre_y = (wr.top + wr.bottom) / 2;
    SetCursorPos(mouse_centre_x, mouse_centre_y);
    mouse_dir = -1;
    mouse_last_dir = -1;
    playing = 1;
    key_dir = -1;
}

/* 0x0041cae0 */
int window_toggle_playing(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (!playing)
        window_start_playing();
    else
        window_stop_playing();
    return 0;
}

/* 0x0041cb00 */
int window_nothing(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return 0;
}

/* 0x0041cb10: give the mouse back */
void window_stop_playing(void)
{
    window_unused_flag = 0;
    if (playing) {
        SetCursorPos(saved_cursor.x, saved_cursor.y);
        while (ShowCursor(TRUE) < 0)
            ;
        playing = 0;
        game_pause(0);
        overcoat_hide();
    }
}

/* 0x0041cb60: WM_MOUSEMOVE */
LRESULT window_mouse_move(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    POINT pt;
    int dx, dy, adx, ady, d;

    pt.x = LOWORD(lparam);
    pt.y = HIWORD(lparam);
    if (playing && game_playing()) {
        ClientToScreen(hwnd, &pt);
        dx = pt.x - mouse_centre_x;
        dy = pt.y - mouse_centre_y;
        ady = abs(dy);
        adx = abs(dx);
        d = mouse_dir;
        if (ady < adx) {
            if (dx > 0 && d == 0)
                d = -1;             /* a move back cancels */
            else if (dx < 0 && d == 1)
                d = -1;
            else if (adx > mouse_sensitivity) {
                if (dx < 0)
                    d = d == 1 ? -1 : 0;
                else
                    d = d == 0 ? -1 : 1;
            }
        } else {
            if (dy > 0 && d == 2)
                d = -1;
            else if (dy < 0 && d == 3)
                d = -1;
            else if (ady > mouse_sensitivity) {
                if (dy < 0)
                    d = d == 3 ? -1 : 2;
                else
                    d = d == 2 ? -1 : 3;
            }
        }
        mouse_dir = d;
        if (mouse_last_dir != d) {
            pt.x = mouse_centre_x;
            pt.y = mouse_centre_y;
            SetCursorPos(mouse_centre_x, mouse_centre_y);
            if (cube_rolling())
                mouse_dir = -1;
            mouse_last_dir = mouse_dir;
        }
    } else {
        mouse_pos = pt;
    }
    return bld_def_proc(hwnd, msg, wparam, lparam);
}

/* 0x0041ccf0: hand a pending move to the game. 1 when a mouse move was taken. */
int window_input_tick(int force)
{
    int d;

    if (key_dir != -1) {
        game_move(key_dir);
        return 0;
    }
    d = mouse_dir;
    if (playing && d != -1 && (force || mouse_last_dir != d)) {
        game_move(d);
        mouse_dir = -1;
        return 1;
    }
    mouse_last_dir = d;
    return 0;
}

/* 0x0041cd50 */
int window_get_mouse_sensitivity(void)
{
    return mouse_sensitivity;
}

/* 0x0041cd60 */
void window_set_mouse_sensitivity(int pixels)
{
    mouse_sensitivity = pixels;
}
