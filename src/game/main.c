/*
 * main.c: WinMain and the main window (0x0041cfd0 - 0x0041e480)
 *
 * Most of this is the code WindowsMAKER generates for a program's main window (the `BLD`
 * names): the window class, the menu command table, accelerators, menus switched by name. The
 * game's own part is WinMain's set-up and message loop, which calls game_tick whenever there
 * is no message, and the window procedure's handling of focus and activation.
 */
#include "endorfun.h"


/* .bss */
/* 0x0042bc5c */ int main_loop_running;
/* 0x0042bc60 */ UINT unique_msg;               /* a second copy asks the first to come forward */

/* .data */
/* 0x00435f98 */ HINSTANCE main_hinstance;
/* 0x00435f9c */ HWND main_hwnd;
/* 0x00435fa0 */ UINT toolbar_msg EXE_DATA(0x00435fa0);
/* 0x00435fa4 */ UINT help_msg EXE_DATA(0x00435fa4);
/* 0x00435fbc */ HACCEL main_accel EXE_DATA(0x00435fbc);
/* 0x00435fa8 */ int help_enabled EXE_DATA(0x00435fa8);   /* 0: the run-time's help is off */
/* 0x00435fac */ int grey_controls EXE_DATA(0x00435fac);  /* 0: which controls the run-time greys */
/* 0x00435fb4 */ HINSTANCE bitmap_instance EXE_DATA(0x00435fb4);
/* 0x00435fc0 */ HWND modeless_dialog EXE_DATA(0x00435fc0);
/* 0x00435fc4 */ DLGPROC modeless_proc EXE_DATA(0x00435fc4);
/* 0x00435fc8 */ HWND mdi_client EXE_DATA(0x00435fc8);   /* none: Endorfun is not an MDI program */
/* 0x00435fd0 */ int app_active EXE_DATA(0x00435fd0);    /* 1 */

LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

/* 0x0041cfd0 */
int bld_init_app(HINSTANCE hinst, HINSTANCE prev, int *show, LPSTR cmdline)
{
    toolbar_msg = RegisterWindowMessage("BLDToolbarMessage");
    help_msg = RegisterWindowMessage("BLDHelpMessage");
    return 1;
}

/* 0x0041d000 */
int bld_register_classes(HINSTANCE hinst)
{
    int ok = bld_register_main_class_thunk(hinst);

    score_register(hinst);
    editor_register_a(hinst);
    editor_register_b(hinst);
    overcoat_register(hinst);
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
    score_init_2();
    editor_exit_a();
    editor_exit_b();
    overcoat_init_2();
    return 1;
}

/* 0x0041d090: 1 when the message was an accelerator or a modeless dialog's */
int bld_translate(MSG *msg)
{
    if (TranslateAccelerator(main_hwnd, main_accel, msg))
        return 1;
    if (bld_modeless_message(msg))
        return 1;
    if (modeless_dialog && IsDialogMessage(modeless_dialog, msg))
        return 1;
    return 0;
}

/* 0x0041d0f0 */
BOOL bld_register_main_class(HINSTANCE hinst)
{
    WNDCLASS wc;

    wc.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = main_wnd_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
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
        bld_focus_toolbars(hwnd);
        return 0;
    case WM_SIZE:
        bld_layout_toolbars(hwnd, msg, wparam, LOWORD(lparam), HIWORD(lparam), 0);
        return window_size(hwnd, msg, wparam, lparam);
    case WM_SETFOCUS:
        bld_focus_client(hwnd);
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
        ui_new_game(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ReplayGame:
        ui_replay(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ResumeGame:
        ui_resume(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveGame:
        ui_save_game(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveGameAs:
        files_save_as(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_PlaySavedGame:
        ui_load_game(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Exit:
        ui_send_destroy(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Music:
        ui_sound_mode(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SoundEffects:
        ui_sound_mode(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_NoSound:
        ui_sound_mode(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ColorAnimation:
        ui_toggle_colour_animation(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_TexturedCube:
        ui_toggle_textured_cube(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ShowGameStatus:
        ui_toggle_option(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SaveGameAlert:
        ui_toggle_option(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_QuickPlayButtons:
        ui_toggle_option(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ShowBestTimes:
        scores_show_times(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_ShowHighScores:
        scores_show_high(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetMouseSensitivity:
        ui_mouse_sensitivity(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_SetKeyboardControl:
        ui_keymap(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_Contents:
        ui_help(hwnd, msg, wparam, lparam);
        return 1;
    case IDM_AboutEndorfun:
        ui_about(hwnd, msg, wparam, lparam);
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
int bld_post_help(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    PostMessage(hwnd, help_msg, 0, 0);
    return 0;
}

/* 0x0041d8a0 */
int bld_user_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, int kind, LRESULT *result)
{
    return bld_runtime_proc(hwnd, msg, wparam, lparam, kind, result, 0);
}

MATCH_PAD(bld_dialog_user_proc, 7)
/* 0x0041d8d0: for the dialogs: the toolbar message hands over a value */
int bld_dialog_user_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, int value, int kind,
                         int *handled)
{
    LRESULT h = 0;
    int r;

    if (msg == toolbar_msg) {
        *(int *)lparam = value;
        *handled = 1;
        return 1;
    }
    r = bld_runtime_proc(hwnd, msg, wparam, lparam, kind, &h, 1);
    *handled = (int)h;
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
            bld_message_box(hwnd, 4002, name, 0x40);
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

MATCH_PAD(bld_load_menu, 12)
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
    RECT desk, r, wr;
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
    if (!bld_init_app(hinst, prev, &show, cmdline))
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

    overcoat_show(main_hwnd, 0, 0, 0);
    board_clear();
    if (board_init(640, 480)) {
        overcoat_hide();
        gdrv_uninit();
        DestroyWindow(main_hwnd);
        return 0;
    }
    sound_init();
    if (game_init()) {
        overcoat_hide();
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
            if (!playing && bld_translate(&msg))
                continue;       /* an accelerator: the loop starts again */
            TranslateMessage(&msg);
            DispatchMessage(&msg);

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
BOOL bld_register_main_class_thunk(HINSTANCE hinst)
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

#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)
/* port: losing the focus stops the music (game_pause); a loop with no game going on (the
 * title's, an end screen's) starts again when the window comes back */
extern int sound_loop_on;
void sound_replay_loop(void);
static int port_loop_stopped;
#endif

/* 0x0041e0f0 */
LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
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
#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)
                if (port_loop_stopped)  /* the title's or an end screen's music */
                    sound_replay_loop();
                port_loop_stopped = 0;
#endif
            }
            return 0;
        }
#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)
        port_loop_stopped = sound_loop_on && !game_playing() && !game_paused();
#endif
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
            ui_replay(hwnd, msg, wparam, lparam);
        else if (LOWORD(wparam) == 101)
            ui_new_game(hwnd, msg, wparam, lparam);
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
