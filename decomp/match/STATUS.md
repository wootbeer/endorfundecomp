Verified matches
================

Written by `decomp/tools/match.py --status` (do not edit). Each function below was compiled from
the C in `src/game` by Visual C++ 2.0 (CL 9.00) with `/Ox` and compared by the tool with
ENDORF95.EXE: every byte the same, and every relocated field pointing at the same function,
global or import, except fields whose target the tool cannot know (statics, string literals,
the C library), which are counted. See docs/MATCHING.md.

**512 of 590 functions match.**

| File | Matching | Functions |
|---|---|---|
| board.c | 66 | 74 |
| dib.c | 11 | 18 |
| files.c | 53 | 55 |
| game.c | 103 | 110 |
| gdrv.c | 17 | 22 |
| ilbm.c | 11 | 16 |
| main.c | 22 | 24 |
| math3d.c | 22 | 24 |
| matrix.c | 0 | 2 |
| memory.c | 3 | 3 |
| palutil.c | 3 | 3 |
| polygon.c | 3 | 9 |
| sound.c | 15 | 17 |
| strings.c | 1 | 1 |
| stubs.c | 20 | 20 |
| textsize.c | 1 | 1 |
| ui.c | 67 | 77 |
| view3d.c | 4 | 4 |
| window.c | 14 | 20 |
| wm_runtime.c | 76 | 90 |

| Address | Function | Bytes | Unchecked fields |
|---|---|---|---|
| 0x004026c0 | `poly_init` | 79 |  |
| 0x00402710 | `poly_set_clip` | 44 |  |
| 0x00402e00 | `poly_fill_triangle` | 96 |  |
| 0x00403450 | `pal_animate` | 28 |  |
| 0x00403470 | `pal_is_palette_device` | 69 |  |
| 0x004034c0 | `pal_is_16_colours` | 83 |  |
| 0x00403560 | `OpenDIB` | 291 |  |
| 0x00403760 | `CreateDibPalette` | 193 |  |
| 0x00403830 | `ReadDibBitmapInfo` | 554 |  |
| 0x00403d20 | `BitmapFromDib` | 205 |  |
| 0x00403df0 | `DibSetUsage` | 211 |  |
| 0x00403ed0 | `StretchDibBlt` | 144 |  |
| 0x00403f60 | `CopyDib` | 76 |  |
| 0x00403fb0 | `CreateDib` | 354 |  |
| 0x00404120 | `DibToDib` | 140 |  |
| 0x00404280 | `DibMapRle4` | 1 |  |
| 0x00404680 | `CopyPalette` | 147 |  |
| 0x00404cd0 | `board_cycle_colours` | 415 | 2 |
| 0x00404e70 | `board_black_palette` | 56 |  |
| 0x00404eb0 | `board_reset_palette` | 166 |  |
| 0x00404f60 | `board_palette_tick` | 58 |  |
| 0x00404fa0 | `board_setup_view` | 127 | 2 |
| 0x00405020 | `board_face_hidden` | 113 | 1 |
| 0x004058b0 | `cube_reset_points` | 139 |  |
| 0x00405940 | `board_init` | 664 | 10 |
| 0x00405be0 | `board_show` | 112 |  |
| 0x00405c50 | `board_free` | 356 | 7 |
| 0x00405dc0 | `board_tick` | 368 | 6 |
| 0x00405fc0 | `cube_save_area` | 134 |  |
| 0x00406050 | `board_restore_cube_area` | 58 |  |
| 0x00406090 | `board_blit_changes` | 335 |  |
| 0x004061e0 | `board_clear_window` | 59 |  |
| 0x00406220 | `board_project` | 33 |  |
| 0x00406250 | `cube_face_points3d` | 65 |  |
| 0x004062a0 | `cube_face_points2d` | 65 |  |
| 0x004062f0 | `cube_set_colours` | 45 | 1 |
| 0x004065d0 | `board_window_resized` | 147 |  |
| 0x00406670 | `board_square_changed` | 64 |  |
| 0x004066b0 | `cube_place` | 68 | 1 |
| 0x00406700 | `board_start` | 41 |  |
| 0x004068f0 | `cube_rolling` | 6 |  |
| 0x00406900 | `cube_colour_set_top` | 15 |  |
| 0x00406910 | `palette_cycling_start` | 21 |  |
| 0x00406930 | `palette_cycling_stop` | 15 |  |
| 0x00406940 | `board_load_level_art` | 707 | 6 |
| 0x00406cc0 | `cube_measure_speed` | 340 |  |
| 0x00406e20 | `cube_measure_later` | 11 |  |
| 0x00406e30 | `cube_get_roll_ms` | 6 |  |
| 0x00406e40 | `cube_set_roll_ms` | 64 | 1 |
| 0x00406e80 | `cube_get_frames` | 27 |  |
| 0x00406ea0 | `cube_set_frames` | 25 |  |
| 0x00406ec0 | `board_get_view_count` | 6 |  |
| 0x00406ed0 | `board_get_view` | 6 |  |
| 0x00406ee0 | `board_get_rot_x` | 26 | 2 |
| 0x00406f00 | `board_get_rot_y` | 26 | 2 |
| 0x00406f20 | `board_get_rot_z` | 26 | 2 |
| 0x00406f40 | `board_get_fov` | 26 | 2 |
| 0x00406f60 | `board_get_distance` | 26 | 2 |
| 0x00406f80 | `board_set_view_count` | 20 |  |
| 0x00406fa0 | `board_select_view` | 33 |  |
| 0x00406fd0 | `board_set_view` | 10 |  |
| 0x00406fe0 | `board_set_rot_x` | 32 | 1 |
| 0x00407000 | `board_set_rot_y` | 32 | 1 |
| 0x00407020 | `board_set_rot_z` | 32 | 1 |
| 0x00407040 | `board_set_fov` | 32 | 1 |
| 0x00407060 | `board_set_distance` | 32 | 1 |
| 0x00407080 | `board_get_fit` | 6 |  |
| 0x00407090 | `board_toggle_fit` | 18 |  |
| 0x004070b0 | `board_view_size` | 6 |  |
| 0x004070c0 | `board_get_views` | 6 |  |
| 0x00407130 | `board_clear` | 10 |  |
| 0x00407140 | `board_show_picture` | 127 | 2 |
| 0x004071c0 | `board_show_again` | 18 |  |
| 0x004071e0 | `board_show_win_picture` | 15 |  |
| 0x004071f0 | `board_show_lose_picture` | 19 |  |
| 0x00407210 | `board_make_texture` | 170 | 2 |
| 0x004072c0 | `board_get_origin_y` | 6 |  |
| 0x004072d0 | `palette_cycling_enabled` | 6 |  |
| 0x004072e0 | `palette_cycling_enable` | 19 |  |
| 0x00407300 | `cube_get_textured` | 6 |  |
| 0x00407310 | `cube_set_textured` | 48 |  |
| 0x00407340 | `board_colour_animation` | 6 |  |
| 0x00407350 | `board_make_textures` | 329 | 3 |
| 0x00407ff0 | `view_rotate` | 264 |  |
| 0x00408100 | `view_look_at` | 1109 | 8 |
| 0x00408560 | `view_project_f` | 96 |  |
| 0x004085c0 | `view_project` | 102 | 2 |
| 0x004087c0 | `m3_nothing` | 1 |  |
| 0x004088a0 | `m3_copy` | 41 |  |
| 0x004088d0 | `m3_zero` | 29 |  |
| 0x004088f0 | `m3_rotation_x` | 57 |  |
| 0x00408930 | `m3_rotation_y` | 52 |  |
| 0x00408970 | `m3_rotation_z` | 52 |  |
| 0x004089b0 | `m3_translation` | 56 |  |
| 0x004089f0 | `m3_scaling` | 43 |  |
| 0x00408a20 | `m3_set_rotation_x` | 31 |  |
| 0x00408a40 | `m3_set_rotation_y` | 32 |  |
| 0x00408a60 | `m3_set_rotation_z` | 32 |  |
| 0x00408a80 | `m3_set_translation` | 26 |  |
| 0x00408aa0 | `v3_add` | 37 |  |
| 0x00408ad0 | `v3_scale` | 37 |  |
| 0x00408b00 | `v3_sub` | 37 |  |
| 0x00408b30 | `v3_dot` | 29 |  |
| 0x00408b90 | `v3_length` | 64 | 2 |
| 0x00408bd0 | `v3_set_length` | 112 | 1 |
| 0x00408c40 | `v3_normalise` | 102 | 1 |
| 0x00408cb0 | `v3_project` | 57 | 1 |
| 0x00408cf0 | `v3_to_spherical` | 189 | 5 |
| 0x00408db0 | `v3_from_spherical` | 79 |  |
| 0x00408f90 | `text_size` | 111 |  |
| 0x00409290 | `ilbm_init` | 58 |  |
| 0x004092d0 | `ilbm_free` | 29 |  |
| 0x004092f0 | `ilbm_even` | 32 |  |
| 0x00409310 | `ilbm_get_long` | 122 |  |
| 0x00409390 | `ilbm_get_word` | 58 |  |
| 0x004093d0 | `ilbm_refill` | 118 | 1 |
| 0x00409450 | `ilbm_skip_id` | 8 |  |
| 0x004098b0 | `ilbm_read_crng` | 181 |  |
| 0x00409970 | `ilbm_load` | 692 | 12 |
| 0x00409c30 | `ilbm_load_body` | 409 | 10 |
| 0x00409dd0 | `ilbm_load_palette` | 409 | 12 |
| 0x0040a2b0 | `wm_message_box` | 197 | 4 |
| 0x0040a380 | `wm_draw_bitmap` | 297 |  |
| 0x0040a4b0 | `wm_draw_item_icon` | 89 |  |
| 0x0040a510 | `wm_draw_item_bitmap` | 74 |  |
| 0x0040a560 | `wm_paint_icon` | 197 |  |
| 0x0040a630 | `wm_paint_bitmap` | 262 |  |
| 0x0040a910 | `wm_draw_bitmap_button` | 194 |  |
| 0x0040a9e0 | `wm_draw_icon_button` | 180 |  |
| 0x0040aaa0 | `wm_draw_3d_button` | 98 | 5 |
| 0x0040ab10 | `wm_draw_3d_frame` | 950 |  |
| 0x0040aed0 | `wm_move_to` | 24 |  |
| 0x0040aef0 | `wm_get_scroll` | 43 | 2 |
| 0x0040af20 | `wm_set_scroll` | 120 | 6 |
| 0x0040afa0 | `wm_clear_scroll` | 76 | 4 |
| 0x0040aff0 | `wm_children_extent` | 121 |  |
| 0x0040b070 | `wm_scroll_range` | 108 |  |
| 0x0040b480 | `wm_show_modeless` | 64 |  |
| 0x0040bbd0 | `wm_toolbar_margins` | 248 |  |
| 0x0040c010 | `wm_mdi_command` | 86 |  |
| 0x0040c370 | `wm_set_control_font` | 176 | 1 |
| 0x0040c490 | `wm_select_brush` | 134 | 1 |
| 0x0040c520 | `wm_set_brush` | 52 | 1 |
| 0x0040c560 | `wm_set_pattern_brush` | 91 | 1 |
| 0x0040c5c0 | `wm_free_brush` | 59 | 2 |
| 0x0040c600 | `wm_stock_brush` | 29 |  |
| 0x0040c620 | `wm_control_brush` | 32 | 1 |
| 0x0040c640 | `wm_class_brush` | 58 |  |
| 0x0040c680 | `wm_help_key` | 85 |  |
| 0x0040c6e0 | `wm_help_filter` | 189 | 1 |
| 0x0040c7a0 | `wm_help` | 81 |  |
| 0x0040cd50 | `wm_def_proc` | 124 |  |
| 0x0040cdd0 | `wm_add_modeless` | 129 |  |
| 0x0040d010 | `bld_message_box` | 29 |  |
| 0x0040d030 | `bld_draw_bitmap` | 49 |  |
| 0x0040d070 | `bld_draw_item_icon` | 19 |  |
| 0x0040d090 | `bld_draw_item_bitmap` | 24 |  |
| 0x0040d0b0 | `bld_paint_icon` | 29 |  |
| 0x0040d0d0 | `bld_paint_bitmap` | 41 |  |
| 0x0040d100 | `bld_draw_button` | 29 |  |
| 0x0040d120 | `bld_draw_bitmap_button` | 41 |  |
| 0x0040d150 | `bld_draw_icon_button` | 34 |  |
| 0x0040d180 | `bld_draw_3d_button` | 19 |  |
| 0x0040d1a0 | `bld_load_bitmap` | 17 |  |
| 0x0040d1c0 | `bld_get_scroll` | 24 |  |
| 0x0040d1e0 | `bld_set_scroll` | 24 |  |
| 0x0040d200 | `bld_clear_scroll` | 16 |  |
| 0x0040d210 | `bld_children_extent` | 24 |  |
| 0x0040d230 | `bld_scroll_range` | 44 |  |
| 0x0040d260 | `bld_scroll` | 64 |  |
| 0x0040d2a0 | `bld_show_modeless` | 19 |  |
| 0x0040d2c0 | `bld_move_on_screen` | 41 |  |
| 0x0040d2f0 | `bld_fit_client` | 19 |  |
| 0x0040d310 | `bld_focus_client` | 16 |  |
| 0x0040d320 | `bld_focus_toolbars` | 16 |  |
| 0x0040d330 | `bld_create_dialog` | 41 |  |
| 0x0040d360 | `bld_toolbar_margins` | 34 |  |
| 0x0040d390 | `bld_layout_toolbars` | 41 |  |
| 0x0040d3c0 | `bld_mdi_command` | 19 |  |
| 0x0040d3e0 | `bld_fit_children` | 24 |  |
| 0x0040d400 | `bld_set_control_font` | 89 |  |
| 0x0040d460 | `bld_free_control_font` | 19 |  |
| 0x0040d480 | `bld_select_brush` | 19 |  |
| 0x0040d4a0 | `bld_set_brush` | 19 |  |
| 0x0040d4c0 | `bld_set_pattern_brush` | 19 |  |
| 0x0040d4e0 | `bld_free_brush` | 16 |  |
| 0x0040d4f0 | `bld_dialog_brush` | 27 |  |
| 0x0040d510 | `bld_control_brush` | 48 |  |
| 0x0040d540 | `bld_class_brush` | 16 |  |
| 0x0040d550 | `bld_help_key` | 16 |  |
| 0x0040d560 | `bld_help_filter` | 16 |  |
| 0x0040d570 | `bld_help` | 24 |  |
| 0x0040d590 | `bld_runtime_proc` | 44 |  |
| 0x0040d5c0 | `bld_def_proc` | 29 |  |
| 0x0040d5e0 | `bld_add_modeless` | 19 |  |
| 0x0040d600 | `bld_remove_modeless` | 16 |  |
| 0x0040d610 | `bld_modeless_message` | 16 |  |
| 0x0040e300 | `load_string` | 74 |  |
| 0x0040e370 | `sound_init` | 232 | 5 |
| 0x0040e460 | `sound_shutdown` | 93 |  |
| 0x0040e4c0 | `sound_load_effects` | 63 |  |
| 0x0040e560 | `cd_play_from` | 497 |  |
| 0x0040e760 | `cd_play` | 16 |  |
| 0x0040e770 | `cd_seconds_left` | 179 |  |
| 0x0040e830 | `cd_stop` | 192 |  |
| 0x0040e8f0 | `cd_resume` | 19 |  |
| 0x0040e910 | `cd_stop_now` | 31 |  |
| 0x0040e930 | `cd_is_present` | 6 |  |
| 0x0040e940 | `sound_get_mode` | 6 |  |
| 0x0040e9d0 | `sound_play_loop` | 297 |  |
| 0x0040eb00 | `sound_stop` | 11 |  |
| 0x0040eb10 | `sound_effect` | 332 | 1 |
| 0x0040ec60 | `wav_load` | 128 |  |
| 0x0040ef40 | `files_init` | 136 | 3 |
| 0x0040efd0 | `path_join` | 267 | 1 |
| 0x0040f0e0 | `files_choose_level_set` | 433 | 5 |
| 0x0040f2a0 | `files_true` | 6 |  |
| 0x0040f2b0 | `files_error` | 51 |  |
| 0x0040f530 | `files_read_level_title` | 240 | 5 |
| 0x0040f620 | `level_set_relative_path` | 40 |  |
| 0x0040f650 | `level_set_set_path` | 43 |  |
| 0x0040f680 | `level_set_get_title` | 6 |  |
| 0x0040f690 | `level_set_set_title` | 43 |  |
| 0x0040f6c0 | `level_set_get_description` | 6 |  |
| 0x0040f6d0 | `level_set_set_description` | 43 |  |
| 0x0040f700 | `level_set_get_win_picture` | 6 |  |
| 0x0040f710 | `level_set_get_lose_picture` | 6 |  |
| 0x0040f720 | `level_set_get_win_loop` | 6 |  |
| 0x0040f730 | `level_set_get_lose_loop` | 6 |  |
| 0x0040f740 | `level_set_get_texture` | 6 |  |
| 0x0040f750 | `level_set_set_win_picture` | 43 |  |
| 0x0040f780 | `level_set_set_lose_picture` | 43 |  |
| 0x0040f7b0 | `level_set_set_win_loop` | 43 |  |
| 0x0040f7e0 | `level_set_set_lose_loop` | 43 |  |
| 0x0040f810 | `level_set_set_texture` | 43 |  |
| 0x0040f840 | `level_set_get_experience` | 8 |  |
| 0x0040f850 | `level_set_get_difficulty` | 8 |  |
| 0x0040f860 | `level_set_set_experience` | 10 |  |
| 0x0040f870 | `level_set_set_difficulty` | 10 |  |
| 0x0040f880 | `level_set_reload` | 16 |  |
| 0x0040f890 | `files_ini_path` | 101 | 2 |
| 0x0040f900 | `files_save_options` | 660 | 41 |
| 0x0040fba0 | `files_load_options` | 834 | 39 |
| 0x0040fef0 | `files_save_game` | 248 | 5 |
| 0x0040fff0 | `files_load_game` | 210 | 4 |
| 0x004100d0 | `files_ask_open_name` | 416 | 4 |
| 0x00410270 | `files_ask_save_name` | 416 | 4 |
| 0x00410410 | `files_save_as` | 31 |  |
| 0x00410430 | `games_init` | 585 | 11 |
| 0x00410680 | `games_add` | 224 |  |
| 0x00410760 | `games_free` | 61 | 2 |
| 0x004107a0 | `games_fill_listbox` | 271 |  |
| 0x00410970 | `games_remember` | 16 |  |
| 0x00410980 | `games_restore` | 176 | 1 |
| 0x00410a30 | `games_select` | 186 | 1 |
| 0x00410af0 | `games_description` | 81 | 1 |
| 0x00410b50 | `scores_path` | 146 | 3 |
| 0x00410bf0 | `scores_save` | 268 | 5 |
| 0x00410d00 | `scores_load` | 265 | 4 |
| 0x00410e10 | `files_load_window_rect` | 144 | 12 |
| 0x00410ea0 | `files_save_window_rect` | 245 | 17 |
| 0x00410fa0 | `messages_load` | 475 | 8 |
| 0x00411180 | `messages_free` | 33 |  |
| 0x004111b0 | `messages_lose` | 100 | 2 |
| 0x00411220 | `messages_win` | 100 | 2 |
| 0x00411290 | `files_random_win_picture` | 184 | 7 |
| 0x00411c60 | `score_register_class` | 127 | 1 |
| 0x00411ce0 | `score_init` | 6 |  |
| 0x00411cf0 | `score_create` | 208 | 3 |
| 0x00411dc0 | `score_bld_proc` | 281 |  |
| 0x00411ee0 | `overcoat_register_class` | 127 | 1 |
| 0x00411f60 | `overcoat_init` | 6 |  |
| 0x00411f70 | `overcoat_create` | 214 | 3 |
| 0x00412050 | `overcoat_bld_proc` | 191 |  |
| 0x00412110 | `high_scores_dialog` | 82 | 2 |
| 0x00412b70 | `select_game_dialog` | 82 | 2 |
| 0x004130c0 | `mouse_sensitivity_dialog` | 82 | 2 |
| 0x004132e0 | `about_dialog` | 82 | 2 |
| 0x00413340 | `about_bld_proc` | 2232 | 5 |
| 0x00413c00 | `status_dialog` | 156 | 3 |
| 0x00413ca0 | `status_bld_proc` | 844 |  |
| 0x00413ff0 | `keymap_dialog` | 82 | 2 |
| 0x00414050 | `keymap_bld_proc` | 656 |  |
| 0x004142e0 | `ui_send_destroy` | 25 |  |
| 0x00414300 | `status_create` | 77 | 2 |
| 0x00414350 | `status_proc` | 704 |  |
| 0x00414610 | `score_register` | 16 |  |
| 0x00414620 | `score_init_2` | 5 |  |
| 0x00414630 | `score_show` | 109 |  |
| 0x004146a0 | `ui_toggle_option` | 185 |  |
| 0x00414760 | `score_proc` | 84 |  |
| 0x004147c0 | `score_paint` | 50 |  |
| 0x00414800 | `status_show_level` | 322 | 3 |
| 0x00414950 | `score_on_create` | 121 |  |
| 0x004149d0 | `scores_show` | 26 |  |
| 0x004149f0 | `scores_show_high` | 26 |  |
| 0x00414a10 | `scores_show_times` | 26 |  |
| 0x00414a30 | `scores_fill` | 499 | 9 |
| 0x00414c30 | `scores_proc` | 1241 |  |
| 0x00415110 | `ui_save_game` | 11 |  |
| 0x00415120 | `ui_load_game` | 11 |  |
| 0x00415130 | `overcoat_register` | 16 |  |
| 0x00415140 | `overcoat_init_2` | 5 |  |
| 0x00415150 | `overcoat_show` | 92 |  |
| 0x004152d0 | `overcoat_hide` | 72 |  |
| 0x00415320 | `overcoat_get` | 6 |  |
| 0x00415330 | `overcoat_clear` | 80 |  |
| 0x00415380 | `quick_buttons_shown` | 11 |  |
| 0x004156f0 | `quick_buttons_hide` | 49 |  |
| 0x00415730 | `play_mode_get` | 6 |  |
| 0x00415740 | `play_mode_set` | 10 |  |
| 0x00415750 | `select_fill` | 129 |  |
| 0x004157e0 | `ui_new_game` | 21 |  |
| 0x00415800 | `select_game_proc` | 1379 | 1 |
| 0x00415d70 | `score_hide` | 37 |  |
| 0x00415da0 | `status_show_time` | 322 | 5 |
| 0x00415f70 | `ui_mouse_sensitivity` | 16 |  |
| 0x00415f80 | `mouse_sensitivity_proc` | 528 |  |
| 0x00416230 | `ui_toggle_colour_animation` | 90 |  |
| 0x00416290 | `ui_toggle_textured_cube` | 90 |  |
| 0x004162f0 | `ui_ask_save` | 54 | 1 |
| 0x00416330 | `ui_game_not_available` | 32 |  |
| 0x00416350 | `ui_replay` | 16 |  |
| 0x00416360 | `ui_resume` | 11 |  |
| 0x00416370 | `ui_help` | 25 |  |
| 0x00416390 | `ui_about` | 16 |  |
| 0x004163a0 | `about_proc` | 217 |  |
| 0x00416480 | `quick_buttons_get` | 6 |  |
| 0x00416490 | `quick_buttons_set` | 10 |  |
| 0x00416560 | `keymap_set` | 72 |  |
| 0x004165b0 | `keymap_get` | 42 |  |
| 0x00416650 | `ui_keymap` | 16 |  |
| 0x00416660 | `key_name` | 73 |  |
| 0x00418300 | `game_init` | 144 |  |
| 0x00418390 | `game_shutdown` | 54 |  |
| 0x004183d0 | `game_title` | 42 | 1 |
| 0x00418400 | `game_get_music_mode` | 8 |  |
| 0x00418410 | `game_set_music_mode` | 11 |  |
| 0x00418420 | `game_move` | 280 |  |
| 0x00418540 | `rand_range` | 36 | 1 |
| 0x00418630 | `timed_remove` | 52 |  |
| 0x00418670 | `clear_around` | 121 |  |
| 0x00418870 | `life_force_place` | 233 | 2 |
| 0x00418960 | `life_force_choose_next` | 324 | 1 |
| 0x00418ab0 | `add_simple_block` | 99 | 1 |
| 0x00418b20 | `add_multiplier_block` | 149 | 2 |
| 0x00418bc0 | `add_global_block` | 115 | 1 |
| 0x00418c40 | `add_timer_block` | 134 | 2 |
| 0x00418cd0 | `can_move` | 364 |  |
| 0x00418e40 | `square_accepts` | 52 |  |
| 0x00418e80 | `square_land` | 436 |  |
| 0x00419040 | `scale_time` | 105 |  |
| 0x004190b0 | `next_level_continues` | 67 |  |
| 0x004198a0 | `game_pause` | 153 |  |
| 0x00419940 | `game_resume` | 130 |  |
| 0x004199d0 | `game_save_alert` | 54 |  |
| 0x00419a10 | `game_save` | 105 |  |
| 0x00419a80 | `game_load` | 338 |  |
| 0x00419be0 | `game_get_unsaved` | 6 |  |
| 0x00419bf0 | `game_get_was_saved` | 6 |  |
| 0x00419c00 | `game_set_started` | 11 |  |
| 0x00419c10 | `game_get_started` | 6 |  |
| 0x00419c20 | `game_stop` | 37 |  |
| 0x00419c50 | `game_won` | 106 | 1 |
| 0x00419db0 | `game_get_score` | 6 |  |
| 0x00419dc0 | `game_set_score` | 32 |  |
| 0x00419de0 | `game_levels_played` | 8 |  |
| 0x00419df0 | `game_life_force_left` | 8 |  |
| 0x00419e00 | `game_playing` | 19 |  |
| 0x00419e20 | `game_paused` | 19 |  |
| 0x00419e40 | `game_running` | 29 |  |
| 0x00419e60 | `game_in_bonus` | 8 |  |
| 0x00419e70 | `game_get_lost` | 8 |  |
| 0x00419e80 | `game_get_seconds` | 8 |  |
| 0x00419e90 | `game_get_time_left` | 8 |  |
| 0x00419ea0 | `game_in_bonus_2` | 8 |  |
| 0x00419eb0 | `game_bonus_reached` | 81 |  |
| 0x00419f10 | `game_bonus_possible` | 48 |  |
| 0x00419f40 | `game_square_colour` | 16 |  |
| 0x00419f50 | `game_square_frame` | 70 |  |
| 0x00419fa0 | `game_life_force_pos` | 8 |  |
| 0x00419fb0 | `game_cube_pos` | 8 |  |
| 0x00419fc0 | `game_cube_top` | 8 |  |
| 0x00419fd0 | `game_set_ui_a` | 11 |  |
| 0x00419fe0 | `game_get_ui_a` | 8 |  |
| 0x00419ff0 | `game_set_ui_b` | 11 |  |
| 0x0041a000 | `game_get_ui_b` | 8 |  |
| 0x0041a010 | `game_square_kind` | 16 |  |
| 0x0041a020 | `game_second` | 130 |  |
| 0x0041a0b0 | `game_set_ui_c` | 11 |  |
| 0x0041a0c0 | `game_get_ui_c` | 8 |  |
| 0x0041a0d0 | `game_cube_set` | 8 |  |
| 0x0041a0e0 | `add_new_square` | 144 |  |
| 0x0041a170 | `add_multiplier` | 169 |  |
| 0x0041a220 | `add_global` | 169 |  |
| 0x0041a2d0 | `add_timer` | 169 |  |
| 0x0041a380 | `title_timer_start` | 21 |  |
| 0x0041a3a0 | `game_wait` | 36 |  |
| 0x0041a3d0 | `timing_start` | 26 | 1 |
| 0x0041a3f0 | `timing_stop` | 11 | 1 |
| 0x0041a630 | `game_state_size` | 6 |  |
| 0x0041a640 | `game_state` | 6 |  |
| 0x0041a650 | `level_size` | 6 |  |
| 0x0041a660 | `levels_buffer` | 6 |  |
| 0x0041a670 | `set_level_count` | 10 |  |
| 0x0041a680 | `bonus_levels_buffer` | 6 |  |
| 0x0041a690 | `set_bonus_level_count` | 10 |  |
| 0x0041a6a0 | `level_first` | 24 |  |
| 0x0041a6c0 | `level_background` | 9 |  |
| 0x0041a6d0 | `level_palette` | 9 |  |
| 0x0041a6e0 | `level_texture` | 9 |  |
| 0x0041a6f0 | `level_wall` | 47 |  |
| 0x0041a770 | `scores_count` | 8 |  |
| 0x0041a780 | `scores_new_index` | 6 |  |
| 0x0041a790 | `scores_name` | 18 |  |
| 0x0041a7b0 | `scores_value` | 18 |  |
| 0x0041a7d0 | `scores_levels` | 19 |  |
| 0x0041a7f0 | `scores_get_record` | 6 |  |
| 0x0041a800 | `scores_toggle_record` | 18 |  |
| 0x0041a820 | `scores_set_name` | 58 |  |
| 0x0041a860 | `scores_clear` | 19 |  |
| 0x0041a880 | `scores_add` | 357 |  |
| 0x0041a9f0 | `scores_size` | 6 |  |
| 0x0041aa00 | `scores_buffer` | 6 |  |
| 0x0041aa10 | `scores_get_saved` | 6 |  |
| 0x0041aa20 | `scores_set_saved` | 11 |  |
| 0x0041aa30 | `game_get_show_status` | 6 |  |
| 0x0041aa40 | `game_set_show_status` | 10 |  |
| 0x0041aa50 | `game_get_save_alert` | 6 |  |
| 0x0041aa60 | `game_set_save_alert` | 10 |  |
| 0x0041aa70 | `level_message` | 44 |  |
| 0x0041aaa0 | `level_solid` | 21 |  |
| 0x0041aac0 | `game_level_count` | 8 |  |
| 0x0041aad0 | `levels_from_v5` | 234 | 1 |
| 0x0041abc0 | `levels_from_v6` | 386 | 4 |
| 0x0041ad50 | `levels_from_v7` | 184 |  |
| 0x0041b850 | `mem_alloc` | 49 | 2 |
| 0x0041b890 | `mem_free` | 31 | 2 |
| 0x0041b8b0 | `mem_realloc` | 42 | 2 |
| 0x0041b910 | `gdrv_init` | 47 |  |
| 0x0041b940 | `gdrv_set_hwnd` | 16 |  |
| 0x0041b950 | `gdrv_get_hwnd` | 6 |  |
| 0x0041baa0 | `gdrv_get_focus` | 1 |  |
| 0x0041bab0 | `gdrv_kill_focus` | 1 |  |
| 0x0041bac0 | `gdrv_uninit` | 19 |  |
| 0x0041bae0 | `gdrv_create_bitmap_dib` | 153 |  |
| 0x0041bb80 | `gdrv_create_bitmap` | 24 |  |
| 0x0041bba0 | `gdrv_create_raw_bitmap` | 88 |  |
| 0x0041bc00 | `gdrv_bitmap_palette_changed` | 37 |  |
| 0x0041bc30 | `gdrv_destroy_bitmap` | 91 |  |
| 0x0041bc90 | `gdrv_start_blit_sequence` | 57 |  |
| 0x0041bcd0 | `gdrv_blit_sequence` | 79 |  |
| 0x0041bd20 | `gdrv_end_blit_sequence` | 20 |  |
| 0x0041bd40 | `gdrv_blit_dc` | 102 |  |
| 0x0041bdb0 | `gdrv_blit` | 129 |  |
| 0x0041be40 | `gdrv_blat` | 112 |  |
| 0x0041c270 | `editor_exit_b` | 1 |  |
| 0x0041c280 | `editor_exit_a` | 1 |  |
| 0x0041c290 | `editor_register_b` | 1 |  |
| 0x0041c2a0 | `editor_register_a` | 1 |  |
| 0x0041c2b0 | `editor_view_close` | 1 |  |
| 0x0041c2c0 | `editor_view_restore` | 1 |  |
| 0x0041c2d0 | `editor_view_save` | 1 |  |
| 0x0041c2e0 | `editor_edit_levels` | 1 |  |
| 0x0041c2f0 | `editor_edit_settings` | 1 |  |
| 0x0041c300 | `editor_setup_board_views` | 1 |  |
| 0x0041c310 | `editor_close` | 1 |  |
| 0x0041c320 | `editor_save` | 1 |  |
| 0x0041c330 | `editor_reset_board` | 1 |  |
| 0x0041c340 | `editor_set_life_force_position` | 1 |  |
| 0x0041c350 | `editor_set_light_body_start` | 1 |  |
| 0x0041c360 | `editor_unused_1` | 1 |  |
| 0x0041c370 | `editor_unused_2` | 1 |  |
| 0x0041c380 | `editor_unused_3` | 1 |  |
| 0x0041c390 | `editor_paste_level` | 1 |  |
| 0x0041c3a0 | `editor_copy_level` | 1 |  |
| 0x0041c400 | `window_paint` | 233 | 2 |
| 0x0041c4f0 | `window_clear` | 77 |  |
| 0x0041c630 | `window_show_status` | 15 |  |
| 0x0041c710 | `window_size` | 25 |  |
| 0x0041c730 | `window_check_menu` | 235 |  |
| 0x0041c820 | `window_key_down` | 374 |  |
| 0x0041c9d0 | `window_focus` | 13 |  |
| 0x0041c9e0 | `window_get_hwnd` | 6 |  |
| 0x0041c9f0 | `window_invalidate` | 17 |  |
| 0x0041cae0 | `window_toggle_playing` | 25 |  |
| 0x0041cb00 | `window_nothing` | 3 |  |
| 0x0041cb10 | `window_stop_playing` | 80 |  |
| 0x0041cd50 | `window_get_mouse_sensitivity` | 6 |  |
| 0x0041cd60 | `window_set_mouse_sensitivity` | 10 |  |
| 0x0041cfd0 | `bld_init_app` | 38 | 2 |
| 0x0041d000 | `bld_register_classes` | 58 |  |
| 0x0041d040 | `bld_create_main_window` | 5 |  |
| 0x0041d050 | `bld_load_accelerators` | 25 |  |
| 0x0041d070 | `bld_exit_app` | 31 |  |
| 0x0041d090 | `bld_translate` | 88 |  |
| 0x0041d0f0 | `bld_register_main_class` | 128 | 2 |
| 0x0041d170 | `bld_exit_hook` | 6 |  |
| 0x0041d180 | `bld_create_window` | 53 | 2 |
| 0x0041d1c0 | `bld_default_proc` | 432 |  |
| 0x0041d370 | `bld_command` | 1292 |  |
| 0x0041d880 | `bld_post_help` | 24 |  |
| 0x0041d8a0 | `bld_user_proc` | 41 |  |
| 0x0041d8d0 | `bld_dialog_user_proc` | 102 |  |
| 0x0041d940 | `bld_help_path` | 193 | 2 |
| 0x0041da10 | `bld_set_menu` | 364 | 4 |
| 0x0041db80 | `bld_load_menu` | 170 |  |
| 0x0041dc30 | `bld_default_font` | 73 | 1 |
| 0x0041dc80 | `zero_memory` | 36 |  |
| 0x0041e0c0 | `bld_register_main_class_thunk` | 16 |  |
| 0x0041e0d0 | `bld_exit_hook_thunk` | 5 |  |
| 0x0041e0e0 | `bld_create_window_thunk` | 5 |  |
