/*
 * main.c: WinMain and the main window (0x0041cfd0 - 0x0041e480)
 *
 * Most of this is the code WindowsMAKER generates for a program's main window (the `BLD`
 * names): the window class, the menu command table, accelerators, menus switched by name. The
 * game's own part is WinMain's set-up and message loop, which calls game_tick whenever there
 * is no message, and the window procedure's handling of focus and activation.
 */
#include "endorfun.h"

/* The menu commands (the names are those of the resources' IDM_ symbols) */
enum {
    IDM_SelectNewGame = 4000,
    IDM_ReplayGame,
    IDM_ResumeGame,
    IDM_SaveGame,
    IDM_SaveGameAs,
    IDM_PlaySavedGame,
    IDM_Exit,
    IDM_Music,
    IDM_SoundEffects,
    IDM_NoSound,
    IDM_ColorAnimation,
    IDM_TexturedCube,
    IDM_ShowGameStatus,
    IDM_SaveGameAlert,
    IDM_QuickPlayButtons,
    IDM_ShowBestTimes,
    IDM_ShowHighScores,
    IDM_SetMouseSensitivity,
    IDM_SetKeyboardControl,
    IDM_Contents,
    IDM_AboutEndorfun,
    /* the level editor's, not in the game's menu */
    IDM_SetLightBodyStart,
    IDM_SetLifeForcePosition,
    IDM_ResetBoard,
    IDM_OpenLevelDefs,
    IDM_Save,
    IDM_SaveAs,
    IDM_Close,
    IDM_CopyLevel,
    IDM_PasteLevel,
    IDM_SetupBoardViews,
    IDM_EditExperienceSettings,
    IDM_EditBonusLevels,
    IDM_EditGameLevels,
    IDM_Save4034,
    IDM_Restore,
    IDM_Close4036
};

/* .bss */
/* 0x0042bc5c */ int main_loop_running;
/* 0x0042bc60 */ UINT unique_msg;               /* a second copy asks the first to come forward */

/* .data */
/* 0x00435f98 */ HINSTANCE main_hinstance;
/* 0x00435f9c */ HWND main_hwnd;
/* 0x00435fa0 */ UINT toolbar_msg EXE_DATA(0x00435fa0);
/* 0x00435fa4 */ UINT help_msg EXE_DATA(0x00435fa4);
/* 0x00435fbc */ HACCEL main_accel EXE_DATA(0x00435fbc);
/* 0x00435fc0 */ HWND modeless_dialog EXE_DATA(0x00435fc0);
/* 0x00435fd0 */ int app_active EXE_DATA(0x00435fd0);    /* 1 */

LRESULT main_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

/* 0x0041cfd0 */
int bld_init_app(HINSTANCE hinst, HINSTANCE prev, LPSTR *cmdline, int show)
{
    toolbar_msg = RegisterWindowMessage("BLDToolbarMessage");
    help_msg = RegisterWindowMessage("BLDHelpMessage");
    return 1;
}

/* 0x0041d000 */
int bld_register_classes(HINSTANCE hinst)
{
    int ok = bld_register_main_class_thunk(hinst);

    sub_414610(hinst);
    editor_register_a(hinst);
    editor_register_b(hinst);
    sub_415130(hinst);
    return ok;
}

/* 0x0041d040 */
HWND bld_create_main_window(HINSTANCE hinst)
{
    return bld_create_window_thunk();
}

/* 0x0041d050 */
int bld_load_accelerators(HWND hwnd)
{
    main_accel = LoadAccelerators(main_hinstance, MAKEINTRESOURCE(2));
    return 1;
}

/* 0x0041d070 */
int bld_exit_app(void)
{
    bld_exit_hook_thunk();
    sub_414620();
    editor_exit_a();
    editor_exit_b();
    sub_415140();
    return 1;
}

/* 0x0041d090: 1 when the message was an accelerator or a modeless dialog's */
int bld_translate(MSG *msg)
{
    if (TranslateAccelerator(main_hwnd, main_accel, msg))
        return 1;
    if (sub_40d610(msg))
        return 1;
    if (modeless_dialog && IsDialogMessage(modeless_dialog, msg))
        return 1;
    return 0;
}

/* 0x0041d0f0 */
ATOM bld_register_main_class(HINSTANCE hinst)
{
    WNDCLASS wc;

    wc.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
    wc.hInstance = hinst;
    wc.lpfnWndProc = main_wnd_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hIcon = LoadIcon(hinst, "ENDORFUN");
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    wc.lpszMenuName = MAKEINTRESOURCE(2);
    wc.lpszClassName = "BLDENDORFUN";
    return RegisterClass(&wc);
}

/* 0x0041d170 */
int bld_exit_hook(void)
{
    return 1;
}

/* 0x0041d180 */
HWND bld_create_window(void)
{
    return CreateWindowEx(0, "BLDENDORFUN", "Endorfun", WS_OVERLAPPEDWINDOW, 139, 59, 382, 382,
                          NULL, NULL, main_hinstance, NULL);
}

/* 0x0041d1c0: the main window's messages after main_wnd_proc */
LRESULT bld_default_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    LRESULT result = 0;

    if (bld_user_proc(hwnd, msg, wparam, lparam, 0, &result))
        return result;
    switch (msg) {
    case WM_CREATE:
        return window_create(hwnd, msg, wparam, lparam);
    case WM_MOVE:
        sub_40d320(hwnd);
        return 0;
    case WM_SIZE:
        sub_40d390(hwnd, msg, wparam, LOWORD(lparam), HIWORD(lparam), 0);
        return window_size(hwnd, msg, wparam, lparam);
    case WM_SETFOCUS:
        sub_40d310(hwnd);
        return 0;
    case WM_PAINT:
        return window_paint(hwnd, msg, wparam, lparam);
    case WM_KEYDOWN:
        return window_key_down(hwnd, msg, wparam, lparam);
    case WM_KEYUP:
        return window_key_up(hwnd, msg, wparam, lparam);
    case WM_MOUSEMOVE:
        return window_mouse_move(hwnd, msg, wparam, lparam);
    case WM_LBUTTONDOWN:
        return window_toggle_playing(hwnd, msg, wparam, lparam);
    case WM_LBUTTONUP:
        return window_nothing(hwnd, msg, wparam, lparam);
    }
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

/* 0x0041d370: the menu commands; 1 when handled */
int bld_command(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (LOWORD(wparam)) {
    case IDM_SelectNewGame:
        sub_4157e0(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ReplayGame:
        sub_416350(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ResumeGame:
        sub_416360(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveGame:
        sub_415110(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveGameAs:
        files_save_as(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_PlaySavedGame:
        sub_415120(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Exit:
        sub_4142e0(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Music:
        sub_416190(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SoundEffects:
        sub_416190(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_NoSound:
        sub_416190(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ColorAnimation:
        sub_416230(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_TexturedCube:
        sub_416290(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ShowGameStatus:
        sub_4146a0(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveGameAlert:
        sub_4146a0(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_QuickPlayButtons:
        sub_4146a0(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ShowBestTimes:
        sub_414a10(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ShowHighScores:
        sub_4149f0(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetMouseSensitivity:
        sub_415f70(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetKeyboardControl:
        sub_416650(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Contents:
        sub_416370(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_AboutEndorfun:
        sub_416390(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetLightBodyStart:
        editor_set_light_body_start(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetLifeForcePosition:
        editor_set_life_force_position(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ResetBoard:
        editor_reset_board(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_OpenLevelDefs:
        files_choose_level_set(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Save:
        editor_save(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveAs:
        files_true(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Close:
        editor_close(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_CopyLevel:
        editor_copy_level(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_PasteLevel:
        editor_paste_level(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetupBoardViews:
        editor_setup_board_views(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_EditExperienceSettings:
        editor_edit_settings(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_EditBonusLevels:
        editor_edit_levels(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_EditGameLevels:
        editor_edit_levels(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Save4034:
        editor_view_save(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Restore:
        editor_view_restore(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Close4036:
        editor_view_close(hwnd, msg, wparam, lparam);
        return 1;
    }
    return 0;
}

/* 0x0041d880 */
int bld_post_help(HWND hwnd)
{
    PostMessage(hwnd, help_msg, 0, 0);
    return 0;
}

/* 0x0041d8a0 */
int bld_user_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, int kind, LRESULT *result)
{
    return sub_40d590(hwnd, msg, wparam, lparam, kind, result, 0);
}

/* 0x0041d8d0: for the dialogs: the toolbar message hands over a value */
int bld_dialog_user_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, int value, int kind,
                         int *handled)
{
    int h = 0;
    int r;

    if (msg == toolbar_msg) {
        *(int *)lparam = value;
        *handled = 1;
        return 1;
    }
    r = sub_40d590(hwnd, msg, wparam, lparam, kind, &h, 1);
    *handled = h;
    return r;
}

/* 0x0041d940: the help file's path: next to the program if it is there */
int bld_help_path(char *out)
{
    char path[256];
    OFSTRUCT of;
    char *p;

    GetModuleFileName(main_hinstance, path, 256);
    p = path + lstrlen(path) - 1;
    if (p > path) {
        do {
            if (*p == '\\') {
                lstrcpy(p + 1, "ENDORF95.HLP");
                if (OpenFile(path, &of, OF_EXIST | OF_SHARE_DENY_NONE) == -1)
                    break;
                lstrcpy(out, path);
                return 1;
            }
            p--;
        } while (p > path);
    }
    lstrcpy(out, "ENDORF95.HLP");
    return 1;
}

/* 0x0041da10: switch a window's menu by name */
int bld_set_menu(HWND hwnd, LPCSTR name)
{
    HMENU m = NULL, menu, old;
    LONG style;

    style = GetWindowLong(hwnd, GWL_STYLE);
    if (style & WS_CHILD) {
        hwnd = GetParent(hwnd);
        if (!hwnd)
            return 0;
        style = GetWindowLong(hwnd, GWL_STYLE);
        if (style & WS_CHILD)
            return 0;
    }
    if ((style & WS_CAPTION) != WS_CAPTION)
        return 0;
    old = GetMenu(hwnd);
    if (lstrcmpi(name, "ENDFUN") == 0)
        menu = bld_load_menu(hwnd, 2, &m);
    else
        menu = m;
    if (lstrcmpi(name, "ELV_POPUPS") == 0)
        menu = bld_load_menu(hwnd, 3, &m);
    if (lstrcmpi(name, "LEVEL_EDITOR") == 0)
        menu = bld_load_menu(hwnd, 4, &m);
    if (lstrcmpi(name, "BV_MENU") == 0)
        menu = bld_load_menu(hwnd, 5, &m);
    if (!menu) {
        menu = LoadMenu(main_hinstance, name);
        if (!menu) {
            sub_40d010(hwnd, 4002, name, 0x40);
            return 0;
        }
    }
    if (!SetMenu(hwnd, menu))
        return 0;
    if (old)
        DestroyMenu(old);
    DrawMenuBar(hwnd);
    return 1;
}

/* 0x0041db80: a menu, and the main window's accelerators that go with it */
HMENU bld_load_menu(HWND hwnd, int id, HMENU *out)
{
    HMENU menu;

    *out = NULL;
    menu = LoadMenu(main_hinstance, MAKEINTRESOURCE(id & 0xffff));
    if (!menu)
        return NULL;
    if (id == 2 && main_hwnd == hwnd)
        main_accel = LoadAccelerators(main_hinstance, MAKEINTRESOURCE(2));
    if (id == 3 && main_hwnd == hwnd)
        main_accel = NULL;
    if (id == 4 && main_hwnd == hwnd)
        main_accel = LoadAccelerators(main_hinstance, MAKEINTRESOURCE(4));
    if (id == 5 && main_hwnd == hwnd)
        main_accel = NULL;
    return menu;
}

/* 0x0041dc30 */
int bld_default_font(LOGFONT *lf)
{
    lf->lfHeight = 13;
    lf->lfWidth = 0;
    lf->lfEscapement = 0;
    lf->lfOrientation = 0;
    lf->lfItalic = 0;
    lf->lfUnderline = 0;
    lf->lfStrikeOut = 0;
    lf->lfCharSet = 0;
    lf->lfOutPrecision = 0;
    lf->lfClipPrecision = 0;
    lf->lfQuality = 0;
    lf->lfPitchAndFamily = 0;
    lf->lfWeight = 400;
    lstrcpy(lf->lfFaceName, "System");
    return 1;
}

/* 0x0041dc80 */
int zero_memory(void *p, int n)
{
    if (n > 0)
        memset(p, 0, n);
    return 1;
}

/* 0x0041dcb0 */
int WINAPI WinMain(HINSTANCE hinst, HINSTANCE prev, LPSTR cmdline, int show)
{
    HWND other;
    HCURSOR old_cursor;
    RECT r, desk, wr;
    POINT pt;
    MSG msg;

    unique_msg = RegisterWindowMessage("EndorfunUniqueMsgString");
    other = FindWindow("BLDENDORFUN", NULL);
    if (other) {
        SendMessage(other, unique_msg, 0, 0);
        return 0;
    }
    main_hinstance = hinst;
    files_init();
    if (!bld_init_app(hinst, prev, &cmdline, show))
        return 0;
    if (!prev && !bld_register_classes(hinst))
        return 0;
    main_hwnd = bld_create_main_window(hinst);
    if (!main_hwnd)
        return 0;
    gdrv_init(hinst, main_hwnd);
    old_cursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
    SetWindowText(main_hwnd, load_string(0x45, 0));

    /* where the window was last time, if it fits on the screen */
    files_load_window_rect(&r);
    GetWindowRect(GetDesktopWindow(), &desk);
    if (r.right >= 0 && r.right - r.left <= desk.right - desk.left &&
        r.bottom - r.top <= desk.bottom - desk.top) {
        if (r.right > desk.right)
            OffsetRect(&r, desk.right - r.right, 0);
        if (r.bottom > desk.bottom)
            OffsetRect(&r, 0, desk.bottom - r.bottom);
        SetWindowPos(main_hwnd, NULL, r.left, r.top, r.right - r.left, r.bottom - r.top,
                     SWP_SHOWWINDOW);
    } else
        ShowWindow(main_hwnd, SW_MAXIMIZE);

    sub_415150(main_hwnd, 0, 0, 0);
    board_clear();
    if (board_init(640, 480)) {
        sub_4152d0();
        gdrv_uninit();
        DestroyWindow(main_hwnd);
        return 0;
    }
    sound_init();
    if (game_init()) {
        sub_4152d0();
        MessageBox(main_hwnd, load_string(0x44, 0), "", MB_ICONHAND);
        sound_shutdown();
        board_free();
        gdrv_uninit();
        DestroyWindow(main_hwnd);
        return 0;
    }
    window_check_menu();
    UpdateWindow(main_hwnd);
    bld_load_accelerators(main_hwnd);
    SetCursor(old_cursor);
    window_unused_flag = 1;
    game_title();
    while (ShowCursor(TRUE) < 0)
        ;
    if (!board_colour_animation()) {
        /* no palette animation on this display */
        window_stop_playing();
        MessageBox(main_hwnd, load_string(0x3e, 0), load_string(0x3f, 1), MB_ICONASTERISK);
    }

    main_loop_running = 1;
    for (;;) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT)
                break;
            if (playing || !bld_translate(&msg)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        if (playing && !window_unused_flag) {
            /* keep the pointer in the window while the mouse steers */
            GetWindowRect(main_hwnd, &wr);
            GetCursorPos(&pt);
            if (pt.x < wr.left || pt.x > wr.right || pt.y < wr.top || pt.y > wr.bottom)
                SetCursorPos(mouse_centre_x, mouse_centre_y);
        }
        if (app_active)
            game_tick();
    }
    game_shutdown();
    sound_shutdown();
    board_free();
    gdrv_uninit();
    bld_exit_app();
    return (int)msg.wParam;
}

/* 0x0041e0c0 */
ATOM bld_register_main_class_thunk(HINSTANCE hinst)
{
    return bld_register_main_class(hinst);
}

/* 0x0041e0d0 */
int bld_exit_hook_thunk(void)
{
    return bld_exit_hook();
}

/* 0x0041e0e0 */
HWND bld_create_window_thunk(void)
{
    return bld_create_window();
}

/* 0x0041e0f0 */
LRESULT main_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    WINDOWPLACEMENT wp;
    MINMAXINFO *mmi;
    HMENU menu;
    HWND w, p;
    UINT grey;

    if (msg == unique_msg) {
        if (IsIconic(hwnd))
            ShowWindow(hwnd, SW_RESTORE);
        SetForegroundWindow(hwnd);
        return 0;
    }
    switch (msg) {
    case WM_CREATE:
        return bld_default_proc(hwnd, msg, wparam, lparam);

    case WM_DESTROY:
        if (main_loop_running) {
            wp.length = sizeof wp;
            if (GetWindowPlacement(hwnd, &wp) && wp.showCmd != SW_SHOWMINIMIZED) {
                if (wp.showCmd == SW_SHOWMAXIMIZED)
                    wp.rcNormalPosition.right = -1; /* maximized next time too */
                else
                    GetWindowRect(hwnd, &wp.rcNormalPosition);
                files_save_window_rect(&wp.rcNormalPosition);
            }
            game_save_alert();
            PostQuitMessage(0);
        }
        return bld_default_proc(hwnd, msg, wparam, lparam);

    case WM_SETFOCUS:
        gdrv_get_focus();
        game_resume(1);
        return bld_default_proc(hwnd, msg, wparam, lparam);

    case WM_KILLFOCUS:
        gdrv_kill_focus();
        game_pause(1);
        return 0;

    case WM_ACTIVATEAPP:
        if (LOWORD(wparam)) {
            if (!app_active) {
                app_active = 1;
                board_reset_palette();
                InvalidateRect(main_hwnd, NULL, TRUE);
                UpdateWindow(main_hwnd);
                title_timer_start(0);
            }
            return 0;
        }
        app_active = 0;
        window_stop_playing();
        InvalidateRect(main_hwnd, NULL, TRUE);
        return 0;

    case WM_MOUSEACTIVATE:
        w = GetFocus();
        while ((p = GetParent(w)) != NULL)
            w = p;
        return w == main_hwnd ? MA_ACTIVATE : MA_ACTIVATEANDEAT;

    case WM_GETMINMAXINFO:
        mmi = (MINMAXINFO *)lparam;
        mmi->ptMinTrackSize.x = 213;
        mmi->ptMinTrackSize.y = 160;
        return 0;

    case WM_COMMAND:
        if (bld_command(hwnd, msg, wparam, lparam))
            return 0;
        if (LOWORD(wparam) == 100)
            sub_416350(hwnd, msg, wparam, lparam);
        else if (LOWORD(wparam) == 101)
            sub_4157e0(hwnd, msg, wparam, lparam);
        return bld_default_proc(hwnd, msg, wparam, lparam);

    case WM_INITMENU:
        window_stop_playing();
        grey = !game_paused();
        menu = GetMenu(hwnd);
        EnableMenuItem(menu, IDM_ReplayGame, !game_get_started());
        EnableMenuItem(menu, IDM_ResumeGame, grey);
        EnableMenuItem(menu, IDM_SaveGame,
                       grey || !game_get_unsaved() || !game_get_was_saved() ? MF_GRAYED : grey);
        EnableMenuItem(menu, IDM_SaveGameAs, grey);
        return 0;

    case WM_PALETTECHANGED:
        if (!app_active)
            InvalidateRect(main_hwnd, NULL, TRUE);
        return 0;
    }
    return bld_default_proc(hwnd, msg, wparam, lparam);
}
