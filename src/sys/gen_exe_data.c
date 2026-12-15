/* gen_exe_data.c: made by decomp/tools/symbols.py port -- do not edit
 *
 * The game's initialised data marked EXE_DATA in src/game, filled from the player's
 * ENDORF95.EXE at start-up (exe.c). */
#include "endorfun.h"
#include "exe.h"

const ExeDataEntry exe_data_table[] = {
    {0x0042bacc, &mouse_slider, sizeof mouse_slider}, /* ui.c */
    {0x00434000, &cube_faces, sizeof cube_faces}, /* board.c */
    {0x00434078, &cube_points, sizeof cube_points}, /* board.c */
    {0x004340d8, &cube_points_view, sizeof cube_points_view}, /* board.c */
    {0x00434138, &cube_points_screen, sizeof cube_points_screen}, /* board.c */
    {0x00434198, &square_colours, sizeof square_colours}, /* board.c */
    {0x004341b0, &cube_textured, sizeof cube_textured}, /* board.c */
    {0x004341b8, &cube_colour_sets, sizeof cube_colour_sets}, /* board.c */
    {0x00434578, &roll_steps, sizeof roll_steps}, /* board.c */
    {0x0043457c, &roll_step_angle, sizeof roll_step_angle}, /* board.c */
    {0x00434580, &roll_frames_x, sizeof roll_frames_x}, /* board.c */
    {0x00434584, &roll_frames_y, sizeof roll_frames_y}, /* board.c */
    {0x00434588, &roll_ms, sizeof roll_ms}, /* board.c */
    {0x0043458c, &roll_step_ms, sizeof roll_step_ms}, /* board.c */
    {0x00434590, &roll_measure_wanted, sizeof roll_measure_wanted}, /* board.c */
    {0x00434594, &board_shown, sizeof board_shown}, /* board.c */
    {0x00434598, &board_full_redraw, sizeof board_full_redraw}, /* board.c */
    {0x004345a0, &board_square_rect, sizeof board_square_rect}, /* board.c */
    {0x004345b0, &board_fit_to_window, sizeof board_fit_to_window}, /* board.c */
    {0x004345b4, &board_view_count, sizeof board_view_count}, /* board.c */
    {0x004345b8, &board_view, sizeof board_view}, /* board.c */
    {0x004345c0, &palette_timer, sizeof palette_timer}, /* board.c */
    {0x004345c4, &palette_cycling_on, sizeof palette_cycling_on}, /* board.c */
    {0x004345c8, &board_fit_points, sizeof board_fit_points}, /* board.c */
    {0x00434914, &help_mode, sizeof help_mode}, /* wm_runtime.c */
    {0x00434918, &grey_brush, sizeof grey_brush}, /* wm_runtime.c */
    {0x0043491c, &control_grey_brush, sizeof control_grey_brush}, /* wm_runtime.c */
    {0x00434920, &modeless_list, sizeof modeless_list}, /* wm_runtime.c */
    {0x00434924, &modeless_count, sizeof modeless_count}, /* wm_runtime.c */
    {0x00435640, &play_mode_buttons, sizeof play_mode_buttons}, /* ui.c */
    {0x00435650, &unused_buttons, sizeof unused_buttons}, /* ui.c */
    {0x00435660, &play_mode, sizeof play_mode}, /* ui.c */
    {0x00435664, &select_unused, sizeof select_unused}, /* ui.c */
    {0x00435668, &key_map, sizeof key_map}, /* ui.c */
    {0x00435678, &keymap_keys, sizeof keymap_keys}, /* ui.c */
    {0x00435930, &cube_rolls, sizeof cube_rolls}, /* game.c */
    {0x00435a20, &level_count, sizeof level_count}, /* game.c */
    {0x00435a24, &bonus_level_count, sizeof bonus_level_count}, /* game.c */
    {0x00435a2c, &use_roll_table, sizeof use_roll_table}, /* game.c */
    {0x00435a30, &record_scores, sizeof record_scores}, /* game.c */
    {0x00435a34, &new_score_index, sizeof new_score_index}, /* game.c */
    {0x00435a38, &scores_saved, sizeof scores_saved}, /* game.c */
    {0x00435a3c, &last_target_colour, sizeof last_target_colour}, /* game.c */
    {0x00435eac, &gdrv_use_wing, sizeof gdrv_use_wing}, /* gdrv.c */
    {0x00435f84, &mouse_sensitivity, sizeof mouse_sensitivity}, /* window.c */
    {0x00435fa0, &toolbar_msg, sizeof toolbar_msg}, /* main.c */
    {0x00435fa4, &help_msg, sizeof help_msg}, /* main.c */
    {0x00435fa8, &help_enabled, sizeof help_enabled}, /* main.c */
    {0x00435fac, &grey_controls, sizeof grey_controls}, /* main.c */
    {0x00435fc4, &modeless_proc, sizeof modeless_proc}, /* main.c */
    {0x00435fd0, &app_active, sizeof app_active}, /* main.c */
    {0, NULL, 0}
};
