/*
 * stubs.c: empty functions (0x0041c270 - 0x0041c3a0)
 *
 * The level editor's menu commands and hooks, compiled out of the game: WindowsMAKER calls them
 * from the main window's command table (main.c) and its start-up and exit code. Each is a bare
 * `ret`.
 */
#include "endorfun.h"

void editor_exit_b(void) {}                                                /* 0x0041c270 */
void editor_exit_a(void) {}                                                /* 0x0041c280 */
void editor_register_b(HINSTANCE hinst) {}                                 /* 0x0041c290 */
void editor_register_a(HINSTANCE hinst) {}                                 /* 0x0041c2a0 */
void editor_view_close(HWND h, UINT m, WPARAM w, LPARAM l) {}              /* 0x0041c2b0 */
void editor_view_restore(HWND h, UINT m, WPARAM w, LPARAM l) {}            /* 0x0041c2c0 */
void editor_view_save(HWND h, UINT m, WPARAM w, LPARAM l) {}               /* 0x0041c2d0 */
void editor_edit_levels(HWND h, UINT m, WPARAM w, LPARAM l) {}             /* 0x0041c2e0 */
void editor_edit_settings(HWND h, UINT m, WPARAM w, LPARAM l) {}           /* 0x0041c2f0 */
void editor_setup_board_views(HWND h, UINT m, WPARAM w, LPARAM l) {}       /* 0x0041c300 */
void editor_close(HWND h, UINT m, WPARAM w, LPARAM l) {}                   /* 0x0041c310 */
void editor_save(HWND h, UINT m, WPARAM w, LPARAM l) {}                    /* 0x0041c320 */
void editor_reset_board(HWND h, UINT m, WPARAM w, LPARAM l) {}             /* 0x0041c330 */
void editor_set_life_force_position(HWND h, UINT m, WPARAM w, LPARAM l) {} /* 0x0041c340 */
void editor_set_light_body_start(HWND h, UINT m, WPARAM w, LPARAM l) {}    /* 0x0041c350 */
void editor_unused_1(void) {}                                              /* 0x0041c360 */
void editor_unused_2(void) {}                                              /* 0x0041c370 */
void editor_unused_3(void) {}                                              /* 0x0041c380 */
void editor_paste_level(HWND h, UINT m, WPARAM w, LPARAM l) {}             /* 0x0041c390 */
void editor_copy_level(HWND h, UINT m, WPARAM w, LPARAM l) {}              /* 0x0041c3a0 */
