/* ui.c: the game's windows and dialogs, made by WindowsMAKER (0x00411c60-0x00416e70).
 *
 * For each pop-up window (the score board "ef_score", the "overcoat" behind the board)
 * WindowsMAKER writes a class registration, a create function and a window procedure; for
 * each dialog, a function that runs it and a dialog procedure. Dialog procedures first pass
 * the message to bld_dialog_user_proc (main.c) and give the controls a grey (0xc0c0c0)
 * background.
 *
 * Where the original has one line per control, this file loops over a table of the controls
 * in the same order.
 */
#include "endorfun.h"

#define DIALOG_GREY RGB(192, 192, 192)

LRESULT CALLBACK score_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK overcoat_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK scores_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK status_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK select_game_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK mouse_sensitivity_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK about_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK keymap_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

/* --- the score board window, "ef_score" ------------------------------------------------------ */


/* 0x00411c60 */
BOOL score_register_class(HINSTANCE hinst)
{
    WNDCLASS wc;

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = score_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "BLD_ef_score";
    return RegisterClass(&wc);
}

/* 0x00411ce0 */
int score_init(void)
{
    return 1;
}

/* 0x00411cf0: the window, at the top left of the top-level window's client area */
HWND score_create(HWND parent, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT r;
    HWND hwnd;

    while (GetWindowLong(parent, GWL_STYLE) & WS_CHILD)
        parent = GetParent(parent);
    r.left = 0;
    r.top = 0;
    r.right = 100;  /* the width */
    r.bottom = 30;  /* the height */
    ClientToScreen(parent, (POINT *)&r);
    hwnd = CreateWindowEx(0, "BLD_ef_score", "ef_score", WS_POPUP, r.left, r.top, r.right,
                          r.bottom, parent, NULL, main_hinstance, NULL);
    if (!hwnd) {
        bld_message_box(GetActiveWindow(), 4005, "ef_score", MB_ICONASTERISK);
        return NULL;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return hwnd;
}

/* 0x00411dc0: the generated part of the window procedure (score_proc calls it) */
LRESULT score_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    LRESULT result = 0;

    if (bld_user_proc(hwnd, msg, wparam, lparam, 0, &result))
        return result;
    switch (msg) {
    case WM_CREATE:
        return score_on_create(hwnd, msg, wparam, lparam);
    case WM_MOVE:
        bld_focus_toolbars(hwnd);
        return 0;
    case WM_SIZE:
        bld_layout_toolbars(hwnd, msg, wparam, LOWORD(lparam), HIWORD(lparam), 0);
        return DefWindowProc(hwnd, msg, wparam, lparam);
    case WM_SETFOCUS:
        bld_focus_client(hwnd);
        return 0;
    case WM_PAINT:
        return score_paint(hwnd, msg, wparam, lparam);
    }
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

/* --- the window behind the board, "overcoat" ------------------------------------------------- */


/* 0x00411ee0 */
BOOL overcoat_register_class(HINSTANCE hinst)
{
    WNDCLASS wc;

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = overcoat_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "BLD_overcoat";
    return RegisterClass(&wc);
}

/* 0x00411f60 */
int overcoat_init(void)
{
    return 1;
}

/* 0x00411f70 */
HWND overcoat_create(HWND parent, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT r;
    HWND hwnd;

    while (GetWindowLong(parent, GWL_STYLE) & WS_CHILD)
        parent = GetParent(parent);
    r.left = 10;
    r.top = 10;
    r.right = 300;
    r.bottom = 230;
    ClientToScreen(parent, (POINT *)&r);
    hwnd = CreateWindowEx(0, "BLD_overcoat", "overcoat", WS_POPUP | WS_CLIPSIBLINGS, r.left,
                          r.top, r.right, r.bottom, parent, NULL, main_hinstance, NULL);
    if (!hwnd) {
        bld_message_box(GetActiveWindow(), 4005, "overcoat", MB_ICONASTERISK);
        return NULL;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return hwnd;
}

MATCH_PAD(overcoat_bld_proc, 2)
/* 0x00412050 */
LRESULT overcoat_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    LRESULT result = 0;

    if (bld_user_proc(hwnd, msg, wparam, lparam, 0, &result))
        return result;
    switch (msg) {
    case WM_MOVE:
        bld_focus_toolbars(hwnd);
        return 0;
    case WM_SIZE:
        bld_layout_toolbars(hwnd, msg, wparam, LOWORD(lparam), HIWORD(lparam), 0);
        return DefWindowProc(hwnd, msg, wparam, lparam);
    case WM_SETFOCUS:
        bld_focus_client(hwnd);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

/* --- the high scores dialog, "HIGH_SCORES" --------------------------------------------------- */


/* 0x00412110: run the dialog (template NULL: HIGH_SCORES) */
INT_PTR high_scores_dialog(HWND parent, LPCSTR name)
{
    INT_PTR r = DialogBoxParam(main_hinstance, name ? name : "HIGH_SCORES", parent, scores_proc,
                               0);
    if (r == -1)
        bld_message_box(parent, 4001, name ? name : "HIGH_SCORES", MB_ICONHAND);
    return r;
}

/* 0x00412170: the generated part of the dialog procedure (scores_proc calls it) */
INT_PTR high_scores_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int handled = 0;

    if (bld_dialog_user_proc(hwnd, msg, wparam, lparam, 6, 0, &handled))
        return handled;
    switch (msg) {
    case WM_DESTROY:
        bld_free_brush(GetDlgItem(hwnd, 0xd5));
        bld_free_brush(GetDlgItem(hwnd, 0xb5));
        bld_free_brush(GetDlgItem(hwnd, 0xb6));
        bld_free_brush(GetDlgItem(hwnd, 0xbf));
        bld_free_brush(GetDlgItem(hwnd, 0xc9));
        bld_free_brush(GetDlgItem(hwnd, 0xc0));
        bld_free_brush(GetDlgItem(hwnd, 0xca));
        bld_free_brush(GetDlgItem(hwnd, 0xb7));
        bld_free_brush(GetDlgItem(hwnd, 0xc1));
        bld_free_brush(GetDlgItem(hwnd, 0xcb));
        bld_free_brush(GetDlgItem(hwnd, 0xd0));
        bld_free_brush(GetDlgItem(hwnd, 0xb8));
        bld_free_brush(GetDlgItem(hwnd, 0xc2));
        bld_free_brush(GetDlgItem(hwnd, 0xcc));
        bld_free_brush(GetDlgItem(hwnd, 0xb9));
        bld_free_brush(GetDlgItem(hwnd, 0xc3));
        bld_free_brush(GetDlgItem(hwnd, 0xcd));
        bld_free_brush(GetDlgItem(hwnd, 0xba));
        bld_free_brush(GetDlgItem(hwnd, 0xc4));
        bld_free_brush(GetDlgItem(hwnd, 0xce));
        bld_free_brush(GetDlgItem(hwnd, 0xbb));
        bld_free_brush(GetDlgItem(hwnd, 0xc5));
        bld_free_brush(GetDlgItem(hwnd, 0xcf));
        bld_free_brush(GetDlgItem(hwnd, 0xbc));
        bld_free_brush(GetDlgItem(hwnd, 0xc6));
        bld_free_brush(GetDlgItem(hwnd, 0xbd));
        bld_free_brush(GetDlgItem(hwnd, 0xc7));
        bld_free_brush(GetDlgItem(hwnd, 0xd1));
        bld_free_brush(GetDlgItem(hwnd, 0xbe));
        bld_free_brush(GetDlgItem(hwnd, 0xc8));
        bld_free_brush(GetDlgItem(hwnd, 0xd2));
        bld_free_brush(GetDlgItem(hwnd, 0xd6));
        break;
    case WM_DRAWITEM:
        if (bld_draw_3d_button(hwnd, (DRAWITEMSTRUCT *)lparam))
            return 1;
        break;
    case WM_INITDIALOG:
        handled = 1;
        bld_set_brush(GetDlgItem(hwnd, 0xd5), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xb5), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xb6), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xbf), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc9), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc0), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xca), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xb7), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc1), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xcb), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xd0), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xb8), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc2), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xcc), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xb9), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc3), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xcd), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xba), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc4), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xce), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xbb), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc5), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xcf), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xbc), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc6), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xbd), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc7), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xd1), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xbe), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xc8), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xd2), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0xd6), DIALOG_GREY);
        break;
    case WM_COMMAND:
        /* a menu command or an accelerator */
        if (lparam == 0 && bld_command(hwnd, msg, wparam, lparam))
            return 1;
        break;
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 1);
        switch (GetDlgCtrlID((HWND)lparam)) {
        case 0xd5:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xb5:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xb6:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xbf:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc9:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc0:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xca:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xb7:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc1:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xcb:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xd0:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xb8:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc2:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xcc:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xb9:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc3:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xcd:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xba:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc4:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xce:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xbb:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc5:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xcf:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xbc:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc6:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xbd:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc7:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xd1:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xbe:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xc8:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xd2:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0xd6:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        }
        break;
    }
    return handled;
}

/* --- choosing a game and its experience level, "SEL_GAME_EXP" -------------------------------- */


/* 0x00412b70 */
INT_PTR select_game_dialog(HWND parent, LPCSTR name)
{
    INT_PTR r = DialogBoxParam(main_hinstance, name ? name : "SEL_GAME_EXP", parent, select_game_proc,
                               0);
    if (r == -1)
        bld_message_box(parent, 4001, name ? name : "SEL_GAME_EXP", MB_ICONHAND);
    return r;
}

/* 0x00412bd0 */
INT_PTR select_game_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int handled = 0;
    PAINTSTRUCT ps;

    if (bld_dialog_user_proc(hwnd, msg, wparam, lparam, 6, 0, &handled))
        return handled;
    switch (msg) {
    case WM_DESTROY:
        bld_free_brush(GetDlgItem(hwnd, 0x69));
        bld_free_brush(GetDlgItem(hwnd, 0x65));
        bld_free_brush(GetDlgItem(hwnd, 0x7d));
        bld_free_brush(GetDlgItem(hwnd, 0x68));
        bld_free_brush(GetDlgItem(hwnd, 0x64));
        bld_free_brush(GetDlgItem(hwnd, 0x66));
        bld_free_brush(GetDlgItem(hwnd, 0x6b));
        bld_free_brush(GetDlgItem(hwnd, 0x81));
        bld_free_brush(GetDlgItem(hwnd, 0x83));
        bld_free_brush(GetDlgItem(hwnd, 0x82));
        bld_free_control_font(hwnd, 0x76); /* its font */
        bld_free_brush(GetDlgItem(hwnd, 0x76));
        bld_free_brush(GetDlgItem(hwnd, 0x84));
        bld_free_brush(GetDlgItem(hwnd, 0x89));
        break;
    case WM_PAINT:
        /* the icon, drawn where the two hidden frames are */
        BeginPaint(hwnd, &ps);
        bld_paint_icon(hwnd, &ps, "ENDORFUN", 0x7d);
        bld_paint_icon(hwnd, &ps, "ENDORFUN", 0x89);
        EndPaint(hwnd, &ps);
        break;
    case WM_DRAWITEM:
        if (bld_draw_3d_button(hwnd, (DRAWITEMSTRUCT *)lparam))
            return 1;
        break;
    case WM_INITDIALOG:
        handled = 1;
        bld_set_brush(GetDlgItem(hwnd, 0x69), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x65), DIALOG_GREY);
        ShowWindow(GetDlgItem(hwnd, 0x7d), SW_HIDE);
        bld_set_brush(GetDlgItem(hwnd, 0x68), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x64), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x66), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x6b), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x81), RGB(255, 255, 255));
        bld_set_brush(GetDlgItem(hwnd, 0x83), RGB(255, 255, 255));
        bld_set_brush(GetDlgItem(hwnd, 0x82), RGB(255, 255, 255));
        /* a CreateFont for the control: 13 pixels, bold, System */
        bld_set_control_font(hwnd, 0x76, -13, 0, 0, 0, 700, 0, 0, 0, 0, 1, 2, 1, 0x22, "System");
        bld_set_brush(GetDlgItem(hwnd, 0x84), DIALOG_GREY);
        ShowWindow(GetDlgItem(hwnd, 0x89), SW_HIDE);
        break;
    case WM_COMMAND:
        if (lparam == 0 && bld_command(hwnd, msg, wparam, lparam))
            return 1;
        break;
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 1);
        switch (GetDlgCtrlID((HWND)lparam)) {
        case 0x64:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x65:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x66:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x68:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x69:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x6b:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x7d: /* the hidden frame */
            break;
        case 0x81:
            SetTextColor((HDC)wparam, RGB(0, 0, 255));
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x82:
            SetTextColor((HDC)wparam, RGB(0, 0, 0));
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x83:
            SetTextColor((HDC)wparam, RGB(255, 0, 0));
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x84:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        }
        break;
    }
    return handled;
}

/* --- the mouse sensitivity dialog, "MOUSE_SENSITIVITY" --------------------------------------- */


/* 0x004130c0 */
INT_PTR mouse_sensitivity_dialog(HWND parent, LPCSTR name)
{
    INT_PTR r = DialogBoxParam(main_hinstance, name ? name : "MOUSE_SENSITIVITY", parent,
                               mouse_sensitivity_proc, 0);
    if (r == -1)
        bld_message_box(parent, 4001, name ? name : "MOUSE_SENSITIVITY", MB_ICONHAND);
    return r;
}

/* 0x00413120 */
INT_PTR mouse_sensitivity_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int handled = 0;

    if (bld_dialog_user_proc(hwnd, msg, wparam, lparam, 6, 0, &handled))
        return handled;
    switch (msg) {
    case WM_DESTROY:
        bld_free_brush(GetDlgItem(hwnd, 0x66));
        bld_free_brush(GetDlgItem(hwnd, 0x65));
        break;
    case WM_DRAWITEM:
        if (bld_draw_3d_button(hwnd, (DRAWITEMSTRUCT *)lparam))
            return 1;
        break;
    case WM_INITDIALOG:
        handled = 1;
        bld_set_brush(GetDlgItem(hwnd, 0x66), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x65), DIALOG_GREY);
        break;
    case WM_COMMAND:
        if (lparam == 0 && bld_command(hwnd, msg, wparam, lparam))
            return 1;
        break;
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 1);
        switch (GetDlgCtrlID((HWND)lparam)) {
        case 0x66:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x65:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        }
        break;
    }
    return handled;
}

/* --- the about box, "EF_ABOUT" --------------------------------------------------------------- */


/* 0x004132e0 */
INT_PTR about_dialog(HWND parent, LPCSTR name)
{
    INT_PTR r = DialogBoxParam(main_hinstance, name ? name : "EF_ABOUT", parent, about_proc, 0);
    if (r == -1)
        bld_message_box(parent, 4001, name ? name : "EF_ABOUT", MB_ICONHAND);
    return r;
}

/* 0x00413340 */
INT_PTR about_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int handled = 0;

    if (bld_dialog_user_proc(hwnd, msg, wparam, lparam, 6, 0, &handled))
        return handled;
    switch (msg) {
    case WM_DESTROY:
        bld_free_control_font(hwnd, 0x74);
        bld_free_brush(GetDlgItem(hwnd, 0x74));
        bld_free_brush(GetDlgItem(hwnd, 0x76));
        bld_free_brush(GetDlgItem(hwnd, 0x78));
        bld_free_brush(GetDlgItem(hwnd, 0x79));
        bld_free_brush(GetDlgItem(hwnd, 0x7a));
        bld_free_brush(GetDlgItem(hwnd, 0x7d));
        bld_free_brush(GetDlgItem(hwnd, 0x7e));
        bld_free_brush(GetDlgItem(hwnd, 0x7f));
        bld_free_brush(GetDlgItem(hwnd, 0x80));
        bld_free_brush(GetDlgItem(hwnd, 0x96));
        bld_free_brush(GetDlgItem(hwnd, 0x97));
        bld_free_brush(GetDlgItem(hwnd, 0x84));
        bld_free_brush(GetDlgItem(hwnd, 0x87));
        bld_free_brush(GetDlgItem(hwnd, 0x88));
        bld_free_brush(GetDlgItem(hwnd, 0x89));
        bld_free_brush(GetDlgItem(hwnd, 0x8a));
        bld_free_brush(GetDlgItem(hwnd, 0x8b));
        bld_free_brush(GetDlgItem(hwnd, 0x8c));
        bld_free_brush(GetDlgItem(hwnd, 0x8d));
        bld_free_control_font(hwnd, 0x90);
        bld_free_brush(GetDlgItem(hwnd, 0x90));
        bld_free_control_font(hwnd, 0x91);
        bld_free_brush(GetDlgItem(hwnd, 0x91));
        bld_free_control_font(hwnd, 0x92);
        bld_free_brush(GetDlgItem(hwnd, 0x92));
        bld_free_control_font(hwnd, 0x93);
        bld_free_brush(GetDlgItem(hwnd, 0x93));
        break;
    case WM_DRAWITEM:
        if (bld_draw_3d_button(hwnd, (DRAWITEMSTRUCT *)lparam))
            return 1;
        break;
    case WM_INITDIALOG:
        handled = 1;
        /* the fonts: a CreateFont of 12 pixels, normal weight, Times New Roman */
        bld_set_brush(GetDlgItem(hwnd, 0x74), DIALOG_GREY);
        bld_set_control_font(hwnd, 0x74, -12, 0, 0, 0, 400, 0, 0, 0, 0, 3, 2, 1, 0x12,
                             "Times New Roman");
        bld_set_brush(GetDlgItem(hwnd, 0x76), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x78), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x79), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x7a), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x7d), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x7e), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x7f), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x80), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x96), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x97), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x84), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x87), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x88), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x89), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x8a), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x8b), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x8c), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x8d), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x90), DIALOG_GREY);
        bld_set_control_font(hwnd, 0x90, -12, 0, 0, 0, 400, 0, 0, 0, 0, 3, 2, 1, 0x12,
                             "Times New Roman");
        bld_set_brush(GetDlgItem(hwnd, 0x91), DIALOG_GREY);
        bld_set_control_font(hwnd, 0x91, -12, 0, 0, 0, 400, 0, 0, 0, 0, 3, 2, 1, 0x12,
                             "Times New Roman");
        bld_set_brush(GetDlgItem(hwnd, 0x92), DIALOG_GREY);
        bld_set_control_font(hwnd, 0x92, -12, 0, 0, 0, 400, 0, 0, 0, 0, 3, 2, 1, 0x12,
                             "Times New Roman");
        bld_set_brush(GetDlgItem(hwnd, 0x93), DIALOG_GREY);
        bld_set_control_font(hwnd, 0x93, -12, 0, 0, 0, 400, 0, 0, 0, 0, 3, 2, 1, 0x12,
                             "Times New Roman");
        break;
    case WM_COMMAND:
        if (lparam == 0 && bld_command(hwnd, msg, wparam, lparam))
            return 1;
        break;
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 1);
        switch (GetDlgCtrlID((HWND)lparam)) {
        case 0x74:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x76:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x78:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x79:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x7a:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x7d:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x7e:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x7f:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x80:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x96:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x97:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x84:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x87:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x88:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x89:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x8a:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x8b:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x8c:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x8d:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x90:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x91:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x92:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x93:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        }
        break;
    }
    return handled;
}

/* --- the Status Bar (a modeless dialog in the score window) -------------------------------- */

/* protos-skip: overcoat_hwnd play_button quick_play_buttons new_game_button status_hwnd score_hwnd */
/* 0x0042c59c */ HWND overcoat_hwnd;    /* the strip over the game window's caption and menu */
/* 0x0042c5a0 */ HWND play_button;      /* the quick play buttons */
/* 0x0042c5a4 */ int quick_play_buttons;
/* 0x0042c5a8 */ HWND new_game_button;
/* 0x0042c5b8 */ HWND status_hwnd;      /* the Status Bar dialog */
/* 0x0042c5bc */ HWND score_hwnd;       /* the score window that holds it */
/* 0x0042c5c0 */ int scores_mode;       /* the high scores dialog: 1 scores, 0 best times */

MATCH_PAD(status_dialog, 9)
/* 0x00413c00: create the Status Bar dialog (template NULL: SCBD_CLIENT_LONG) */
HWND status_dialog(HWND parent, LPCSTR name, int param)
{
    HWND hwnd = (HWND)bld_create_dialog(name ? name : "SCBD_CLIENT_LONG", parent, param, status_proc, 5, 0);

    if (!hwnd) {
        bld_message_box(parent, 4001, name ? name : "SCBD_CLIENT_LONG", MB_ICONHAND);
        return hwnd;
    }

    if (!bld_add_modeless(hwnd, status_proc)) {
        bld_message_box(parent, 4001, name ? name : "SCBD_CLIENT_LONG", MB_ICONHAND);
        DestroyWindow(hwnd);
        return NULL;
    }
    ShowWindow(hwnd, SW_SHOW);
    return hwnd;
}

/* 0x00413ca0: the generated part of the Status Bar's procedure */
INT_PTR status_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int handled = 0;

    if (bld_dialog_user_proc(hwnd, msg, wparam, lparam, 5, 0, &handled))
        return handled;
    switch (msg) {
    case WM_DESTROY:
        bld_free_brush(GetDlgItem(hwnd, 0x6c));
        bld_free_brush(GetDlgItem(hwnd, 0x6d));
        bld_free_brush(GetDlgItem(hwnd, 0x71));
        bld_free_brush(GetDlgItem(hwnd, 0x72));
        bld_free_brush(GetDlgItem(hwnd, 0x73));
        break;
    case WM_DRAWITEM:
        if (bld_draw_3d_button(hwnd, (DRAWITEMSTRUCT *)lparam))
            return 1;
        break;
    case WM_NCDESTROY:
        bld_remove_modeless(hwnd);
        break;
    case WM_INITDIALOG:
        handled = 1;
        if (GetParent(hwnd))
            bld_fit_client(GetParent(hwnd), hwnd);
        bld_set_brush(GetDlgItem(hwnd, 0x6c), RGB(0, 0, 0));
        bld_set_brush(GetDlgItem(hwnd, 0x6d), RGB(0, 0, 0));
        bld_set_brush(GetDlgItem(hwnd, 0x71), RGB(0, 0, 0));
        bld_set_brush(GetDlgItem(hwnd, 0x72), RGB(0, 0, 0));
        bld_set_brush(GetDlgItem(hwnd, 0x73), RGB(0, 0, 0));
        break;
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 5);
        switch (GetDlgCtrlID((HWND)lparam)) {
        case 0x6c:
            SetTextColor((HDC)wparam, DIALOG_GREY);
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x6d:
            SetTextColor((HDC)wparam, DIALOG_GREY);
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x71:
            SetTextColor((HDC)wparam, DIALOG_GREY);
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x72:
            SetTextColor((HDC)wparam, DIALOG_GREY);
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x73:
            SetTextColor((HDC)wparam, DIALOG_GREY);
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        }
        break;
    }
    return handled;
}

/* --- the keyboard dialog, "KEYMAP" ------------------------------------------------------------ */

/* 0x00413ff0 */
INT_PTR keymap_dialog(HWND parent, LPCSTR name)
{
    INT_PTR r = DialogBoxParam(main_hinstance, name ? name : "KEYMAP", parent,
                               keymap_proc, 0);
    if (r == -1)
        bld_message_box(parent, 4001, name ? name : "KEYMAP", MB_ICONHAND);
    return r;
}

/* 0x00414050 */
INT_PTR keymap_bld_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int handled = 0;

    if (bld_dialog_user_proc(hwnd, msg, wparam, lparam, 6, 0, &handled))
        return handled;
    switch (msg) {
    case WM_DESTROY:
        bld_free_brush(GetDlgItem(hwnd, 0x6f));
        bld_free_brush(GetDlgItem(hwnd, 0x69));
        bld_free_brush(GetDlgItem(hwnd, 0x6c));
        bld_free_brush(GetDlgItem(hwnd, 0x6b));
        bld_free_brush(GetDlgItem(hwnd, 0x6a));
        break;
    case WM_DRAWITEM:
        if (bld_draw_3d_button(hwnd, (DRAWITEMSTRUCT *)lparam))
            return 1;
        break;
    case WM_INITDIALOG:
        handled = 1;
        bld_set_brush(GetDlgItem(hwnd, 0x6f), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x69), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x6c), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x6b), DIALOG_GREY);
        bld_set_brush(GetDlgItem(hwnd, 0x6a), DIALOG_GREY);
        break;
    case WM_COMMAND:
        if (lparam == 0 && bld_command(hwnd, msg, wparam, lparam))
            return 1;
        break;
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 1);
        switch (GetDlgCtrlID((HWND)lparam)) {
        case 0x6f:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x69:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x6c:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x6b:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        case 0x6a:
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)bld_control_brush((HWND)lparam);
        }
        break;
    }
    return handled;
}

/* --- the hand-written parts --------------------------------------------------------------------- */

/* 0x004142e0 */
int ui_send_destroy(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    SendMessage(hwnd, WM_DESTROY, 0, 0);
    return 1;
}

/* 0x00414300: the Status Bar that fits the game window: wide, normal or narrow */
HWND status_create(HWND parent, UINT msg, WPARAM wparam, LPARAM lparam)
{
    LPCSTR name;
    RECT r;

    GetWindowRect(overcoat_hwnd, &r);
    if (r.right - r.left >= 640)
        name = NULL;
    else if (r.right - r.left >= 432)
        name = "SCBD_CLIENT";
    else
        name = "SCBD_CLIENT_SHORT";
    /* the third argument is the message, as in the original */
    return status_dialog(parent, name, (int)msg);
}

MATCH_PAD(status_proc, 4)
/* 0x00414350: the Status Bar's dialog procedure */
INT_PTR CALLBACK status_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    HWND ctrl;
    int t;

    switch (msg) {
    default:
        return status_bld_proc(hwnd, msg, wparam, lparam);
    case WM_INITDIALOG:
        status_hwnd = hwnd;

        SetWindowText(GetDlgItem(hwnd, 0x71), level_set_get_title());
        status_show_level(0);
        status_show_time(0);
        return status_bld_proc(hwnd, msg, wparam, lparam);
    case WM_NCDESTROY:
        return status_bld_proc(hwnd, msg, wparam, lparam);
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDOK:
            return status_bld_proc(hwnd, msg, wparam, lparam);
        case IDCANCEL:
            return status_bld_proc(hwnd, msg, wparam, lparam);
        }
        return status_bld_proc(hwnd, msg, wparam, lparam);
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORSCROLLBAR:
    case WM_CTLCOLORSTATIC:
        ctrl = (HWND)lparam;
        if (msg == WM_CTLCOLORDLG)
            return (INT_PTR)bld_dialog_brush(hwnd, 5);
        /* the time blinks in its last 30 seconds; the Bonus Level line shows when reached */
        if ((GetDlgCtrlID(ctrl) == 0x6d && (short)(t = game_get_time_left()) <= 30 &&
             (t & 1)) ||
            (GetDlgCtrlID(ctrl) == 0x73 && game_bonus_reached())) {
            SetTextColor((HDC)wparam, RGB(0, 0, 0));
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)GetStockObject(LTGRAY_BRUSH);
        }
        switch (GetDlgCtrlID(ctrl)) {
        case 0x6c:
        case 0x6d:
        case 0x71:
        case 0x72:
        case 0x73:
            SetTextColor((HDC)wparam, DIALOG_GREY);
            SetBkMode((HDC)wparam, TRANSPARENT);
            return (INT_PTR)wm_control_brush(ctrl);
        }
        return status_bld_proc(hwnd, msg, wparam, lparam);

    }
    return status_bld_proc(hwnd, msg, wparam, lparam);
}

/* 0x00414610 */
ATOM score_register(HINSTANCE hinst)
{
    return score_register_class(hinst);
}

/* 0x00414620 */
int score_init_2(void)
{
    return score_init();
}

/* 0x00414630: the score window, when Show Game Status is checked and the window is wide enough */
HWND score_show(HWND parent, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT r;

    if (GetMenuState(GetMenu(window_get_hwnd()), IDM_ShowGameStatus, MF_BYCOMMAND) & MF_CHECKED) {
        GetWindowRect(overcoat_hwnd, &r);
        if (r.right - r.left >= 240) {
            score_hwnd = score_create(parent, msg, wparam, lparam);
            return score_hwnd;
        }
    }
    return NULL;
}

/* 0x004146a0: the menu's check marks for Show Game Status, Save Game Alert and Quick Play
 * Buttons */
int ui_toggle_option(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    int on;
    UINT check;
    UINT id = LOWORD(wparam);

    if (GetMenuState(GetMenu(hwnd), id, MF_BYCOMMAND) & MF_CHECKED) {
        check = MF_UNCHECKED;
        on = 0;
    } else {
        check = MF_CHECKED;
        on = 1;
    }
    CheckMenuItem(GetMenu(hwnd), id, check);
    if (id == IDM_ShowGameStatus) {
        game_set_show_status(on);
        return 1;
    }
    if (id == IDM_SaveGameAlert) {
        game_set_save_alert(on);
        return 1;
    }
    if (id == IDM_QuickPlayButtons) {
        quick_buttons_set(on);
        if (on) {
            quick_buttons_show();
            return 1;
        }
        if (play_button)
            quick_buttons_hide();
    }
    return 1;
}

/* 0x00414760: the score window's procedure */
LRESULT CALLBACK score_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_COMMAND && bld_command(hwnd, msg, wparam, lparam))
        return 0;
    return score_bld_proc(hwnd, msg, wparam, lparam);
}

/* 0x004147c0: WM_PAINT of the score window: keep it on top */
LRESULT score_paint(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
    return bld_def_proc(hwnd, msg, wparam, lparam);
}

/* 0x00414800: the Status Bar's Life Force and level lines */
void status_show_level(int unused)
{
    char text[40];
    int experience;

    if (!status_hwnd)
        return;
    sprintf(text, load_string(48, 0), game_life_force_left());          /* "Life Force: %2d" */
    SetWindowText(GetDlgItem(status_hwnd, 0x6c), text);
    experience = level_set_get_experience();
    if (game_in_bonus_2() && experience != EXP_LONGEVITY) {
        if (experience == EXP_ABUNDANCE)
            strcpy(text, load_string(88, 0));                       /* "Bonus Level" */
        else
            strcpy(text, load_string(50, 1));                       /* "Challenge!" */
    } else {
        sprintf(text, load_string(49, 1), game_levels_played() + 1); /* "Level: %3d " */
        if (experience != EXP_LONGEVITY)
            sprintf(text + strlen(text), load_string(89, 0), game_level_count()); /* "of %3d " */
    }
    SetWindowText(GetDlgItem(status_hwnd, 0x72), text);
}

/* 0x00414950: WM_CREATE of the score window: the Status Bar in it, centred under the
 * overcoat */
LRESULT score_on_create(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT oc, r;
    int w, ow;

    status_create(hwnd, msg, wparam, lparam);
    GetWindowRect(overcoat_hwnd, &oc);
    GetWindowRect(hwnd, &r);
    w = r.right - r.left;
    ow = oc.right - oc.left;
    SetWindowPos(hwnd, NULL, oc.left + (ow - w) / 2, oc.top, 0, 0,
                 SWP_NOSIZE | SWP_NOACTIVATE);
    return 0;
}

/* 0x004149d0 */
INT_PTR scores_show(int mode)
{
    scores_mode = mode;
    return high_scores_dialog(window_get_hwnd(), NULL);
}

/* 0x004149f0: Show High Scores */
INT_PTR scores_show_high(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    scores_mode = 1;
    return high_scores_dialog(hwnd, NULL);
}

/* 0x00414a10: Show Best Times */
INT_PTR scores_show_times(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    scores_mode = 0;
    return high_scores_dialog(hwnd, NULL);
}

MATCH_PAD(scores_fill, 3)
/* 0x00414a30: the ten lines of the high scores dialog */
void scores_fill(HWND hwnd)
{
    char text[100];
    int n = scores_count();
    int i, valid;

    for (i = 0; i < 10; i++) {
        valid = i < n;
        SetWindowText(GetDlgItem(hwnd, 0xb5 + i), valid ? scores_name(i) : "");
        /* a time of 2 hours (7200 s) is a lost Quickening game: no time shown */
        if (valid && (level_set_get_experience() != EXP_QUICKENING || scores_value(i) != 7200)) {
            if (scores_mode == 1)
                sprintf(text, "%ld00", (long)scores_value(i));
            else
                sprintf(text, "%02ld:%02ld", (long)(scores_value(i) / 60),
                        (long)(scores_value(i) % 60));
        } else
            strcpy(text, "");
        SetWindowText(GetDlgItem(hwnd, 0xbf + i), text);
        if (valid && (level_set_get_experience() != EXP_QUICKENING || scores_value(i) == 7200))
            sprintf(text, load_string(80, 0), scores_levels(i) + 1);  /* "Level %2d" */
        else
            strcpy(text, "");
        SetWindowText(GetDlgItem(hwnd, 0xc9 + i), valid ? text : "");
    }
    if (scores_mode != 1) {
        strcpy(text, load_string(74, 0));                          /* "Endorfun Best Times: " */
        if (level_set_get_experience() == EXP_QUICKENING)
            strcat(text, load_string(90, 0));
        else
            strcat(text, load_string(91, 0));
        SetWindowText(hwnd, text);
    }
}

/* 0x00414c30: the high scores dialog: a new score's name is typed over its line */
INT_PTR CALLBACK scores_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    char text[100];
    RECT r;
    HWND h;
    int idx;
    WORD notify;

    switch (msg) {
    default:
        return high_scores_bld_proc(hwnd, msg, wparam, lparam);
    case WM_INITDIALOG:
        if (scores_new_index() == -1)
            games_remember();
        games_fill_combo(GetDlgItem(hwnd, 0xd4), scores_mode);
        scores_fill(hwnd);
        if (scores_mode == 1) {
            SetWindowText(hwnd, load_string(77, 0));                  /* "Endorfun High Scores" */
            SetWindowText(GetDlgItem(hwnd, 0xd5), load_string(78, 0)); /* "Record High Scores" */
            SetWindowText(GetDlgItem(hwnd, 0x64), load_string(79, 0)); /* "Clear Scores" */
        } else {
            SetWindowText(GetDlgItem(hwnd, 0xd5), load_string(75, 0)); /* "Record Best Times" */
            SetWindowText(GetDlgItem(hwnd, 0x64), load_string(76, 0)); /* "Clear Times" */
        }
        idx = scores_new_index();
        if (idx != -1) {
            /* the edit box takes the place of the new line's name */
            h = GetDlgItem(hwnd, 0xb5 + idx);
            GetWindowRect(h, &r);
            ShowWindow(h, SW_HIDE);
            ScreenToClient(hwnd, (POINT *)&r);
            h = GetDlgItem(hwnd, 0xd3);
            SetWindowPos(h, NULL, r.left, r.top - 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            SendMessage(h, EM_LIMITTEXT, 19, 0);
            ShowWindow(GetDlgItem(hwnd, 0xd4), SW_HIDE);
            SetWindowText(GetDlgItem(hwnd, 0xd6), level_set_get_title());
        } else {
            ShowWindow(GetDlgItem(hwnd, 0xd3), SW_HIDE);
            ShowWindow(GetDlgItem(hwnd, 0xd6), SW_HIDE);
            games_restore();
        }
        CheckDlgButton(hwnd, 0xd5, scores_get_record());
        ui_center_dialog(main_hwnd, hwnd);
        return high_scores_bld_proc(hwnd, msg, wparam, lparam);
    case WM_COMMAND:
        notify = HIWORD(wparam);
        switch (LOWORD(wparam)) {
        default:
            return high_scores_bld_proc(hwnd, msg, wparam, lparam);
        case IDOK:
            if (scores_new_index() != -1) {
                idx = (int)SendMessage(GetDlgItem(hwnd, 0xd3), WM_GETTEXT, 20, (LPARAM)text);
                text[idx] = 0;
                scores_set_name(text);
            }
            if (!high_scores_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDOK);
            break;
        case IDCANCEL:
            if (!high_scores_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDCANCEL);
            break;
        case 0x64: /* Clear */
            if (notify == BN_CLICKED) {
                ShowWindow(GetDlgItem(hwnd, 0xd3), SW_HIDE);
                games_remember();
                h = GetDlgItem(hwnd, 0xd4);
                SendMessage(h, CB_GETLBTEXT, SendMessage(h, CB_GETCURSEL, 0, 0), (LPARAM)text);
                games_select(text);
                scores_clear();
                scores_fill(hwnd);
                scores_save();
                games_restore();
            }
            break;
        case 0xd4: /* the game */
            if (notify == CBN_SELCHANGE) {
                games_remember();
                h = GetDlgItem(hwnd, 0xd4);
                SendMessage(h, CB_GETLBTEXT, SendMessage(h, CB_GETCURSEL, 0, 0), (LPARAM)text);
                games_select(text);
                scores_fill(hwnd);
                games_restore();
            }
            break;
        case 0xd5: /* Record */
            if (notify == BN_CLICKED)
                scores_toggle_record();
            break;
        }
        break;
    }
    return 1;
}

/* 0x00415110: Save Game */
int ui_save_game(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    game_save();
    return 1;
}

/* 0x00415120: Play Saved Game */
int ui_load_game(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    game_load();
    return 1;
}

/* 0x00415130 */
ATOM overcoat_register(HINSTANCE hinst)
{
    return overcoat_register_class(hinst);
}

/* 0x00415140 */
int overcoat_init_2(void)
{
    return overcoat_init();
}

/* 0x00415150: the overcoat while a game is on, and the score window when it is running */
HWND overcoat_show(HWND parent, UINT msg, WPARAM wparam, LPARAM lparam)
{
    HWND hwnd;
    int running;

    if (overcoat_hwnd)
        return overcoat_hwnd;
    quick_buttons_hide();
    running = game_running();
    hwnd = overcoat_create(parent, msg, wparam, lparam);
    if (running)
        score_hwnd = score_show(hwnd, msg, wparam, lparam);
    window_focus();
    return hwnd;
}

/* 0x004151b0: the overcoat's procedure. It covers the game window's caption and menu bar. */
LRESULT CALLBACK overcoat_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    RECT wr;
    RECT cr;
    PAINTSTRUCT ps;
    HWND game;
    int width;
    int height;
    int dx;

    switch (msg) {
    case WM_CREATE:
        overcoat_hwnd = hwnd;
        game = window_get_hwnd();
        GetWindowRect(game, &wr);
        GetClientRect(game, &cr);
        width = cr.right - cr.left;
        ClientToScreen(game, (POINT *)&cr);
        dx = cr.left - wr.left;
        height = cr.top - wr.top - dx;
        MoveWindow(hwnd, wr.left + dx, wr.top + dx, width, height, FALSE);

        return 0;
    case WM_PAINT:
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        board_update_window_origin();
        return 0;
    case WM_COMMAND:
        if (bld_command(hwnd, msg, wparam, lparam))
            return 0;
        break;
    }
    return overcoat_bld_proc(hwnd, msg, wparam, lparam);
}

/* 0x004152d0 */
void overcoat_hide(void)
{
    if (score_hwnd) {
        DestroyWindow(score_hwnd);
        score_hwnd = NULL;
        status_hwnd = NULL;
    }
    DestroyWindow(overcoat_hwnd);
    overcoat_hwnd = NULL;
    quick_buttons_show();
}

/* 0x00415320 */
HWND overcoat_get(void)
{
    return overcoat_hwnd;
}

/* 0x00415330 */
void overcoat_clear(void)
{
    RECT r;
    HDC dc;

    if (!overcoat_hwnd)
        return;
    GetClientRect(overcoat_hwnd, &r);
    dc = GetDC(overcoat_hwnd);
    FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
    ReleaseDC(overcoat_hwnd, dc);
}

/* 0x00415380 */
int quick_buttons_shown(void)
{
    return play_button != NULL;
}

/* 0x00415390: the two quick play buttons at the bottom of the title screen, side by side or
 * one over the other */
void quick_buttons_show(void)
{
    int stacked;
    RECT rc;
    char text[120];
    SIZE size;
    HDC dc;
    int width;
    int w;
    int w_new;
    int h;
    int x;
    int y;
    int gap;

    if (!quick_play_buttons || play_button || overcoat_hwnd || game_paused()) {
        if (play_button) {
            InvalidateRect(play_button, NULL, TRUE);
            InvalidateRect(new_game_button, NULL, TRUE);
        }
        return;
    }
    GetClientRect(main_hwnd, &rc);
    if (game_get_started())
        strcpy(text, load_string(70, 0));                       /* "&Replay Game" */
    else
        strcpy(text, load_string(64, 0));                       /* "&Play Game" */
    strcat(text, ": ");
    strcat(text, level_set_get_title());
    dc = GetDC(main_hwnd);
    GetTextExtentPoint(dc, text, (int)strlen(text), &size);
    w = size.cx + (unsigned)(size.cx * 4) / strlen(text);
    h = size.cy * 7 / 4;
    /* BUG: measures the Play button's text with the New Game text's length */
    GetTextExtentPoint(dc, text, (int)strlen(load_string(73, 0)), &size);
    w_new = size.cx + (unsigned)(size.cx * 4) / strlen(load_string(73, 0));
    ReleaseDC(main_hwnd, dc);

    width = rc.right - rc.left;
    if (w * 2 > width) {
        if (width < w) {
            if (width < w_new)
                return;
            strcpy(text, load_string(64, 0));                   /* "&Play Game" */
            w = w_new;
        }
        stacked = 1;
    } else
        stacked = 0;
    if (w_new >= w)
        w = w_new;
    y = rc.bottom - h * 3 / 2 - rc.top;
    if (!stacked) {
        width -= w * 2;
        gap = width / 3;
        if (h < gap)
            gap = h;
        x = (width - gap) / 2;
    } else {
        y -= h / 2;
        x = (width - w) / 2;
        if (y + h * 2 > rc.bottom)
            y = rc.bottom - h * 2;
    }
    play_button = CreateWindowEx(0, "button", text, WS_CHILD | WS_VISIBLE, x, y, w, h, main_hwnd,
                                 (HMENU)100, main_hinstance, NULL);
    if (!stacked)
        x += w + gap;
    else
        y += h;
    new_game_button = CreateWindowEx(0, "button", load_string(73, 0), WS_CHILD | WS_VISIBLE, x, y,
                                     w, h, main_hwnd, (HMENU)101, main_hinstance, NULL);
}

/* 0x004156f0 */
void quick_buttons_hide(void)
{
    if (play_button) {
        DestroyWindow(play_button);
        DestroyWindow(new_game_button);
        play_button = NULL;
        new_game_button = NULL;
    }
}

/* --- choosing a game ------------------------------------------------------------------------- */

/* 0x0042bab8 */ int select_kind;                         /* the music mode of the games listed */
/* 0x00435660 */ int play_mode EXE_DATA(0x00435660);       /* EXP_ shown; "Play Mode Showing" */
/* 0x00435664 */ int select_unused EXE_DATA(0x00435664);   /* 3; passed, never read */

/* 0x00415730 */
int play_mode_get(void)
{
    return play_mode;
}

/* 0x00415740 */
void play_mode_set(int mode)
{
    play_mode = mode;
}

MATCH_PAD(select_fill, 1)
/* 0x00415750: the list of games and the first one's description */
void select_fill(HWND hwnd)
{
    char title[128];

    games_fill_listbox(GetDlgItem(hwnd, 0x67), select_kind, play_mode, select_unused);
    SendDlgItemMessage(hwnd, 0x67, LB_SETCURSEL, 0, 0);
    SendDlgItemMessage(hwnd, 0x67, LB_GETTEXT, 0, (LPARAM)title);
    SetWindowText(GetDlgItem(hwnd, 0x76), games_description(title));
}

/* 0x004157e0: Select New Game */
INT_PTR ui_new_game(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    game_save_alert();
    return select_game_dialog(hwnd, NULL);
}

/* 0x00435640 */ int play_mode_buttons[4] EXE_DATA(0x00435640);   /* an experience's radio button */
/* 0x00435650 */ int unused_buttons[4] EXE_DATA(0x00435650);

MATCH_PAD(select_game_proc, 15)
/* 0x00415800: the Select New Game dialog: games in an owner-drawn list, coloured by
 * difficulty */
INT_PTR CALLBACK select_game_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    char text[128];
    DRAWITEMSTRUCT *dis;
    COLORREF bg, fg;
    HBRUSH brush;
    HWND lb;
    int i;
    WORD notify;

    switch (msg) {
    default:
        return select_game_bld_proc(hwnd, msg, wparam, lparam);
    case WM_DRAWITEM: {
        COLORREF colours[3];

        dis = (DRAWITEMSTRUCT *)lparam;
        colours[0] = RGB(0, 0, 255);
        colours[1] = RGB(255, 0, 0);
        colours[2] = RGB(0, 0, 0);
        SendMessage(dis->hwndItem, LB_GETTEXT, dis->itemID, (LPARAM)text);
        bg = GetSysColor(COLOR_WINDOW);
        i = (int)SendMessage(dis->hwndItem, LB_GETITEMDATA, dis->itemID, 0);
        if (i > 2)
            i = 0;
        fg = colours[i];
        if (dis->itemState & ODS_SELECTED) {
            bg = RGB(0, 0, 0);
            if (i == 2)
                fg = RGB(255, 255, 255);
        }
        if (dis->itemState & ODS_FOCUS)
            DrawFocusRect(dis->hDC, &dis->rcItem);
        brush = CreateSolidBrush(bg);
        FillRect(dis->hDC, &dis->rcItem, brush);
        SetTextColor(dis->hDC, fg);
        SetBkMode(dis->hDC, TRANSPARENT);
        TextOut(dis->hDC, dis->rcItem.left, dis->rcItem.top, text, lstrlen(text));
        DeleteObject(brush);
        break;
    }
    case WM_MEASUREITEM: {
        int height;

        text_size(hwnd, load_string(48, 0), NULL, &height);
        ((MEASUREITEMSTRUCT *)lparam)->itemHeight = height;
        break;
    }
    case WM_INITDIALOG:
        select_kind = game_get_music_mode();
        SendMessage(GetDlgItem(hwnd, play_mode_buttons[play_mode]), BM_SETCHECK, 1, 0);
        SendMessage(GetDlgItem(hwnd, unused_buttons[select_unused]), BM_SETCHECK, 1, 0);
        select_fill(hwnd);
        ui_center_dialog(main_hwnd, hwnd);
        return select_game_bld_proc(hwnd, msg, wparam, lparam);
    case WM_COMMAND:
        notify = HIWORD(wparam);
        switch (LOWORD(wparam)) {
        default:
            return select_game_bld_proc(hwnd, msg, wparam, lparam);
        case IDCANCEL:
            if (!select_game_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDCANCEL);
            break;
        case 0x64:
            play_mode = EXP_LONGEVITY;
            select_fill(hwnd);
            break;
        case 0x65:
            play_mode = EXP_QUICKENING;
            select_fill(hwnd);
            break;
        case 0x66:
            play_mode = EXP_ABUNDANCE;
            select_fill(hwnd);
            break;
        case 0x67:
            if (notify == LBN_DBLCLK)
                goto ok;
            lb = GetDlgItem(hwnd, 0x67);
            i = (int)SendMessage(lb, LB_GETCURSEL, 0, 0);
            if (i >= 0) {
                SendMessage(lb, LB_GETTEXT, i, (LPARAM)text);
                SetWindowText(GetDlgItem(hwnd, 0x76), games_description(text));
            }
            break;
        case 0x6b:
            play_mode = EXP_ALL;
            select_fill(hwnd);
            break;
        case IDOK:
        ok:
            lb = GetDlgItem(hwnd, 0x67);
            i = (int)SendMessage(lb, LB_GETCURSEL, 0, 0);
            if (i >= 0) {
                game_set_music_mode(select_kind);
                SendMessage(lb, LB_GETTEXT, i, (LPARAM)text);
                games_select(text);
                EndDialog(hwnd, IDOK);
                game_new();
            } else
                files_error(hwnd, load_string(57, 0), "");      /* "No Game Experience selected!" */
            break;
        }
        break;
    }
    return 1;
}

/* 0x00415d70 */
void score_hide(void)
{
    if (score_hwnd) {
        DestroyWindow(score_hwnd);
        score_hwnd = NULL;
        status_hwnd = NULL;
    }
}

/* 0x00415da0: the Status Bar's time and score lines; a star while the Bonus or Challenge Level
 * can still be reached */
void status_show_time(int unused)
{
    char text[40];
    int t, score;

    if (!status_hwnd)
        return;
    t = game_get_time_left();
    sprintf(text, load_string(51, 0), t / 60, t % 60);             /* "Timer %02d:%02d" */
    if (level_set_get_experience() == EXP_QUICKENING && game_bonus_possible())
        strcat(text, " *");
    SetWindowText(GetDlgItem(status_hwnd, 0x6d), text);
    if (level_set_get_experience() != EXP_ABUNDANCE) {
        t = game_get_seconds();
        sprintf(text, load_string(52, 1), t / 60, t % 60);         /* "Elapsed Time %02d:%02d" */
    } else {
        score = game_get_score();
        sprintf(text, score ? load_string(71, 1) : load_string(81, 0), game_get_score());
        if (game_bonus_possible())
            strcat(text, " *");
    }
    SetWindowText(GetDlgItem(status_hwnd, 0x73), text);
}

/* 0x00415ef0: "Click left mouse button or hit spacebar to continue..." on the overcoat */
void overcoat_show_continue(void)
{
    RECT r;
    HDC dc;
    int old;

    GetClientRect(overcoat_hwnd, &r);
    dc = GetDC(overcoat_hwnd);
    SetTextColor(dc, RGB(255, 255, 255));
    old = SetBkMode(dc, TRANSPARENT);
    DrawText(dc, load_string(53, 0), -1, &r, DT_CENTER | DT_WORDBREAK);
    SetBkMode(dc, old);
    SetTextColor(dc, RGB(0, 0, 0));
    ReleaseDC(overcoat_hwnd, dc);
}

/* 0x00415f70: Set Mouse Sensitivity */
INT_PTR ui_mouse_sensitivity(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return mouse_sensitivity_dialog(hwnd, NULL);
}

/* 0x0042bacc */ int mouse_slider EXE_DATA(0x0042bacc); /* 50 - the sensitivity, 0-49 */

MATCH_PAD(mouse_sensitivity_proc, 6)
/* 0x00415f80: the mouse sensitivity dialog: a scroll bar */
INT_PTR CALLBACK mouse_sensitivity_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_INITDIALOG:
        mouse_slider = 50 - window_get_mouse_sensitivity();
        SetScrollRange(GetDlgItem(hwnd, 0x64), SB_CTL, 1, 49, FALSE);
        SetScrollPos(GetDlgItem(hwnd, 0x64), SB_CTL, mouse_slider, TRUE);
        ui_center_dialog(main_hwnd, hwnd);
        return mouse_sensitivity_bld_proc(hwnd, msg, wparam, lparam);
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDOK:
            window_set_mouse_sensitivity(50 - mouse_slider);
            if (!mouse_sensitivity_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDOK);
            break;
        case IDCANCEL:
            if (!mouse_sensitivity_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDCANCEL);
            break;
        default:
            return mouse_sensitivity_bld_proc(hwnd, msg, wparam, lparam);
        }
        break;
    case WM_HSCROLL:
        switch (LOWORD(wparam)) {
        case SB_LINELEFT:
            mouse_slider--;
            break;
        case SB_LINERIGHT:
            mouse_slider++;
            break;
        case SB_PAGELEFT:
            mouse_slider -= 10;
            break;
        case SB_PAGERIGHT:
            mouse_slider += 10;
            break;
        case SB_THUMBPOSITION:
            mouse_slider = HIWORD(wparam);
            break;
        }
        if (mouse_slider < 0)
            mouse_slider = 0;
        else if (mouse_slider > 49)
            mouse_slider = 49;
        if (GetScrollPos(GetDlgItem(hwnd, 0x64), SB_CTL) != mouse_slider)
            SetScrollPos(GetDlgItem(hwnd, 0x64), SB_CTL, mouse_slider, TRUE);
        break;
    default:
        return mouse_sensitivity_bld_proc(hwnd, msg, wparam, lparam);
    }
    return 1;
}

/* 0x00416190: Music, Sound Effects, No Sound */
int ui_sound_mode(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    UINT id = LOWORD(wparam);

    CheckMenuItem(GetMenu(hwnd), IDM_NoSound, MF_UNCHECKED);
    CheckMenuItem(GetMenu(hwnd), IDM_SoundEffects, MF_UNCHECKED);
    CheckMenuItem(GetMenu(hwnd), IDM_Music, MF_UNCHECKED);
    CheckMenuItem(GetMenu(hwnd), id, MF_CHECKED);
    if (id == IDM_NoSound)
        sound_set_mode(1);
    else if (id == IDM_Music)
        sound_set_mode(0);
    else
        sound_set_mode(2);
    return 1;
}

MATCH_PAD(ui_toggle_colour_animation, 14)
/* 0x00416230: Color Animation */
int ui_toggle_colour_animation(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    UINT id = LOWORD(wparam);
    UINT check;
    int on;

    if (GetMenuState(GetMenu(hwnd), id, MF_BYCOMMAND) & MF_CHECKED) {
        check = MF_UNCHECKED;
        on = 0;
    } else {
        check = MF_CHECKED;
        on = 1;
    }
    CheckMenuItem(GetMenu(hwnd), id, check);
    palette_cycling_enable(on);
    return 1;
}

/* 0x00416290: Textured Cube */
int ui_toggle_textured_cube(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    UINT id = LOWORD(wparam);
    UINT check;
    int on;

    if (GetMenuState(GetMenu(hwnd), id, MF_BYCOMMAND) & MF_CHECKED) {
        check = MF_UNCHECKED;
        on = 0;
    } else {
        check = MF_CHECKED;
        on = 1;
    }
    CheckMenuItem(GetMenu(hwnd), id, check);
    cube_set_textured(on);
    return 1;
}

/* 0x004162f0 */
void ui_ask_save(void)
{
    if (MessageBox(main_hwnd, load_string(54, 0), "", MB_YESNO | MB_ICONQUESTION) == IDYES)
        files_save_as(NULL, 0, 0, 0);                         /* "Save current game?" */
}

/* 0x00416330 */
void ui_game_not_available(void)
{
    MessageBox(main_hwnd, load_string(58, 1), NULL, MB_ICONEXCLAMATION);
}

/* 0x00416350: Replay Game */
int ui_replay(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    game_save_alert();
    game_new();
    return 1;
}

/* 0x00416360: Resume Game */
int ui_resume(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    window_start_playing();
    return 1;
}

/* 0x00416370: Help Contents */
int ui_help(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    bld_help(hwnd, HELP_FINDER, 0);
    return 1;
}

/* 0x00416390: About Endorfun */
INT_PTR ui_about(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return about_dialog(hwnd, NULL);
}

/* 0x004163a0 */
INT_PTR CALLBACK about_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_INITDIALOG:
        ui_center_dialog(main_hwnd, hwnd);
        return about_bld_proc(hwnd, msg, wparam, lparam);
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case IDOK:
            if (!about_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDOK);
            break;
        case IDCANCEL:
            if (!about_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDCANCEL);
            break;
        default:
            return about_bld_proc(hwnd, msg, wparam, lparam);
        }
        return 1;
    }
    return about_bld_proc(hwnd, msg, wparam, lparam);
}

/* 0x00416480 */
int quick_buttons_get(void)
{
    return quick_play_buttons;
}

/* 0x00416490 */
void quick_buttons_set(int on)
{
    quick_play_buttons = on;
}

/* 0x004164a0: centre a dialog on a window, kept on the screen */
void ui_center_dialog(HWND owner, HWND dlg)
{
    RECT desk, d, o;
    int x, y, h, w;

    GetWindowRect(owner, &o);
    GetWindowRect(dlg, &d);
    GetWindowRect(GetDesktopWindow(), &desk);
    x = o.left + ((o.right - o.left) - (d.right - d.left)) / 2;
    y = o.top + ((o.bottom - o.top) - (d.bottom - d.top)) / 2;
    h = d.bottom - d.top;
    w = d.right - d.left;
    if (x + w > desk.right)
        x = desk.right - w;
    if (y + h > desk.bottom)
        y = desk.bottom - h;
    if (x < desk.left)
        x = desk.left;
    if (y < desk.top)
        y = desk.top;
    MoveWindow(dlg, x, y, w, h, FALSE);
}

/* --- the keyboard map ------------------------------------------------------------------------ */

/* 0x00435668: the virtual keys for left, right, up, down; Endorfun.ini's "Cube Left" etc. */
/* 0x00435668 */ int key_map[4] EXE_DATA(0x00435668);

/* 0x00416560: set direction dir's key (0 left, 1 right, 2 up, 3 down); others are ignored */
void keymap_set(int dir, int key)
{
    switch (dir) {
    case 0:
        key_map[0] = key;
        break;
    case 1:
        key_map[1] = key;
        break;
    case 2:
        key_map[2] = key;
        break;
    case 3:
        key_map[3] = key;
        break;
    }
}

/* 0x004165b0: direction dir's key; any dir but 0-2 gives the down key */
int keymap_get(int dir)
{
    switch (dir) {
    case 0:
        return key_map[0];
    case 1:
        return key_map[1];
    case 2:
        return key_map[2];
    }
    return key_map[3];
}

/* 0x004165e0: the direction a key rolls the cube (0 left, 1 right, 2 up, 3 down), -1 for none.
 * While a direction has its arrow key, the number pad's 4, 6, 8 or 2 works as well. */
int keymap_direction(int key)
{
    if (key == key_map[0] || (key_map[0] == VK_LEFT && key == VK_NUMPAD4))
        return 0;
    if (key == key_map[1] || (key_map[1] == VK_RIGHT && key == VK_NUMPAD6))
        return 1;
    if (key == key_map[2] || (key_map[2] == VK_UP && key == VK_NUMPAD8))
        return 2;
    if (key == key_map[3] || (key_map[3] == VK_DOWN && key == VK_NUMPAD2))
        return 3;
    return -1;
}

/* 0x00416650: Set Keyboard Control */
INT_PTR ui_keymap(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return keymap_dialog(hwnd, NULL);
}

/* 0x00416660: a key's name ("Left", "Num 4"), NULL when it has none */
char *key_name(WORD key, char *buf)
{
    LONG code = (LONG)MapVirtualKey((WORD)key, 0) << 16;

    if ((WORD)key >= VK_PRIOR && (WORD)key <= VK_DELETE)
        code |= 0x1000000; /* the extended keys */
    return GetKeyNameText(code, buf, 19) ? buf : NULL;
}

/* 0x00435678: the keys offered: 0x8000 starts a range (the next word ends it), 0x4000 is a
 * character looked up with MapVirtualKey, 0xffff ends the list */
/* 0x00435678 */ WORD keymap_keys[22] EXE_DATA(0x00435678);
/* 0x0042babc */ int keymap_new_up;
/* 0x0042bac0 */ int keymap_new_right;
/* 0x0042bac4 */ int keymap_new_down;
/* 0x0042bac8 */ int keymap_new_left;

/* the four combo boxes, in the order of key_map */
#define KM_LEFT 0x67
#define KM_RIGHT 0x68
#define KM_UP 0x64
#define KM_DOWN 0x66

/* 0x004166b0: the keyboard dialog: a combo box of keys for each direction; a key may be used
 * once */
INT_PTR CALLBACK keymap_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    char name[20];
    WORD *p, vk, last, is_char, code;
    int left, right, up, down, idx;

    switch (msg) {
    case WM_INITDIALOG:
        for (p = keymap_keys; *p != 0xffff; p++) {
            vk = *p & 0xff;
            is_char = *p & 0x4000;
            if (is_char) {
                /* the virtual key that types this character */
                for (last = 0x80; last < 0x100; last++)
                    if (MapVirtualKey(last, 2) == vk)
                        break;
                if (last == 0x100)
                    continue;
                name[0] = (char)vk;
                name[1] = 0;
                vk = last;
            } else if (*p & 0x8000)
                last = *++p;
            else
                last = vk;
            for (; vk <= last; vk++) {
                if (!is_char && !key_name(vk, name))
                    continue;
                idx = (WORD)SendDlgItemMessage(hwnd, KM_LEFT, CB_INSERTSTRING, (WPARAM)-1, (LPARAM)name);
                SendDlgItemMessage(hwnd, KM_LEFT, CB_SETITEMDATA, idx, vk);
                if (key_map[0] == vk)
                    SendDlgItemMessage(hwnd, KM_LEFT, CB_SETCURSEL, idx, 0);
                idx = (WORD)SendDlgItemMessage(hwnd, KM_RIGHT, CB_INSERTSTRING, (WPARAM)-1, (LPARAM)name);
                SendDlgItemMessage(hwnd, KM_RIGHT, CB_SETITEMDATA, idx, vk);
                if (key_map[1] == vk)
                    SendDlgItemMessage(hwnd, KM_RIGHT, CB_SETCURSEL, idx, 0);
                idx = (WORD)SendDlgItemMessage(hwnd, KM_UP, CB_INSERTSTRING, (WPARAM)-1, (LPARAM)name);
                SendDlgItemMessage(hwnd, KM_UP, CB_SETITEMDATA, idx, vk);
                if (key_map[2] == vk)
                    SendDlgItemMessage(hwnd, KM_UP, CB_SETCURSEL, idx, 0);
                idx = (WORD)SendDlgItemMessage(hwnd, KM_DOWN, CB_INSERTSTRING, (WPARAM)-1, (LPARAM)name);
                SendDlgItemMessage(hwnd, KM_DOWN, CB_SETITEMDATA, idx, vk);
                if (key_map[3] == vk)
                    SendDlgItemMessage(hwnd, KM_DOWN, CB_SETCURSEL, idx, 0);
            }
        }
        keymap_new_left = key_map[0];
        keymap_new_right = key_map[1];
        keymap_new_up = key_map[2];
        keymap_new_down = key_map[3];
        ui_center_dialog(main_hwnd, hwnd);
        return keymap_bld_proc(hwnd, msg, wparam, lparam);
    case WM_COMMAND:
        code = HIWORD(wparam);
        idx = (WORD)SendDlgItemMessage(hwnd, KM_LEFT, CB_GETCURSEL, 0, 0);
        left = (int)SendDlgItemMessage(hwnd, KM_LEFT, CB_GETITEMDATA, idx, 0);
        idx = (WORD)SendDlgItemMessage(hwnd, KM_RIGHT, CB_GETCURSEL, 0, 0);
        right = (int)SendDlgItemMessage(hwnd, KM_RIGHT, CB_GETITEMDATA, idx, 0);
        idx = (WORD)SendDlgItemMessage(hwnd, KM_UP, CB_GETCURSEL, 0, 0);
        up = (int)SendDlgItemMessage(hwnd, KM_UP, CB_GETITEMDATA, idx, 0);
        idx = (WORD)SendDlgItemMessage(hwnd, KM_DOWN, CB_GETCURSEL, 0, 0);
        down = (int)SendDlgItemMessage(hwnd, KM_DOWN, CB_GETITEMDATA, idx, 0);
        switch (LOWORD(wparam)) {
        case IDOK:
            key_map[0] = keymap_new_left;
            key_map[1] = keymap_new_right;
            key_map[2] = keymap_new_up;
            key_map[3] = keymap_new_down;
            if (!keymap_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDOK);
            break;
        case IDCANCEL:
            if (!keymap_bld_proc(hwnd, msg, wparam, lparam))
                EndDialog(hwnd, IDCANCEL);
            break;
        case KM_UP:
            if (code == CBN_SELENDOK || code == CBN_SELENDCANCEL) {
                if (code != CBN_SELENDCANCEL && down != up && up != left && up != right)
                    keymap_new_up = up;
                else {
                    if (code != CBN_SELENDCANCEL)
                        MessageBox(hwnd, load_string(72, 0), NULL, MB_ICONEXCLAMATION); /* in use */
                    SendDlgItemMessage(hwnd, KM_UP, CB_SETCURSEL,
                                       SendDlgItemMessage(hwnd, KM_UP, CB_FINDSTRINGEXACT, 0,
                                                          (LPARAM)key_name(keymap_new_up, name)), 0);
                }
            }
            break;
        case KM_DOWN:
            if (code == CBN_SELENDOK || code == CBN_SELENDCANCEL) {
                if (code != CBN_SELENDCANCEL && down != up && down != left && down != right)
                    keymap_new_down = down;
                else {
                    if (code != CBN_SELENDCANCEL)
                        MessageBox(hwnd, load_string(72, 0), NULL, MB_ICONEXCLAMATION);
                    SendDlgItemMessage(hwnd, KM_DOWN, CB_SETCURSEL,
                                       SendDlgItemMessage(hwnd, KM_DOWN, CB_FINDSTRINGEXACT, 0,
                                                          (LPARAM)key_name(keymap_new_down, name)), 0);
                }
            }
            break;
        case KM_LEFT:
            if (code == CBN_SELENDOK || code == CBN_SELENDCANCEL) {
                if (code != CBN_SELENDCANCEL && down != left && up != left && right != left)
                    keymap_new_left = left;
                else {
                    if (code != CBN_SELENDCANCEL)
                        MessageBox(hwnd, load_string(72, 0), NULL, MB_ICONEXCLAMATION);
                    SendDlgItemMessage(hwnd, KM_LEFT, CB_SETCURSEL,
                                       SendDlgItemMessage(hwnd, KM_LEFT, CB_FINDSTRINGEXACT, 0,
                                                          (LPARAM)key_name(keymap_new_left, name)), 0);
                }
            }
            break;
        case KM_RIGHT:
            if (code == CBN_SELENDOK || code == CBN_SELENDCANCEL) {
                if (code != CBN_SELENDCANCEL && down != right && left != right && up != right)
                    keymap_new_right = right;
                else {
                    if (code != CBN_SELENDCANCEL)
                        MessageBox(hwnd, load_string(72, 0), NULL, MB_ICONEXCLAMATION);
                    SendDlgItemMessage(hwnd, KM_RIGHT, CB_SETCURSEL,
                                       SendDlgItemMessage(hwnd, KM_RIGHT, CB_FINDSTRINGEXACT, 0,
                                                          (LPARAM)key_name(keymap_new_right, name)), 0);
                }
            }
            break;
        case 0x6d: /* the arrow keys again */
            keymap_new_left = VK_LEFT;
            keymap_new_right = VK_RIGHT;
            keymap_new_up = VK_UP;
            keymap_new_down = VK_DOWN;
            SendDlgItemMessage(hwnd, KM_LEFT, CB_SETCURSEL,
                               SendDlgItemMessage(hwnd, KM_LEFT, CB_FINDSTRINGEXACT, 0,
                                                  (LPARAM)key_name(keymap_new_left, name)), 0);
            SendDlgItemMessage(hwnd, KM_RIGHT, CB_SETCURSEL,
                               SendDlgItemMessage(hwnd, KM_RIGHT, CB_FINDSTRINGEXACT, 0,
                                                  (LPARAM)key_name(keymap_new_right, name)), 0);
            SendDlgItemMessage(hwnd, KM_UP, CB_SETCURSEL,
                               SendDlgItemMessage(hwnd, KM_UP, CB_FINDSTRINGEXACT, 0,
                                                  (LPARAM)key_name(keymap_new_up, name)), 0);
            SendDlgItemMessage(hwnd, KM_DOWN, CB_SETCURSEL,
                               SendDlgItemMessage(hwnd, KM_DOWN, CB_FINDSTRINGEXACT, 0,
                                                  (LPARAM)key_name(keymap_new_down, name)), 0);
            break;
        default:
            return keymap_bld_proc(hwnd, msg, wparam, lparam);
        }
        break;
    default:
        return keymap_bld_proc(hwnd, msg, wparam, lparam);
    }
    return 1;
}
