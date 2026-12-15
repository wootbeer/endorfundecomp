/* board.c: the 3D board and the cube (0x00404b90-0x004074a0, one object).
 *
 * The board is 11 x 11 squares in the XY plane, each square a top quad and an inner quad (the
 * "solid board squares" option draws the full square), projected through the current board
 * view (rotation, field of view, distance: ENDORFUN.BVW) and filled into the background bitmap
 * (title.lbm, 640 x 480) with polygon.c. The cube is 8 points and 6 faces, rolled by rotating
 * its points a quarter turn in steps, its faces textured from texture.lbm. The palette's
 * colour-cycling ranges (the ILBM CRNG chunks) are animated here too.
 *
 * Functions this file calls that are not named yet are left as sub_XXXXXX (their address);
 * likewise g_XXXXXX for globals of other files.
 */
#include "endorfun.h"

/* --- data ---------------------------------------------------------------------------------- */

/* 0x0042d104 */ int cube_step_timer;                 /* ms left to the next roll step */
/* 0x0042d108 */ int board_offset_y;                  /* screen offset of the projected board */
/* 0x0042d110 */ GBitmap cube_bitmap;                 /* 150 x 150 work bitmap */
/* 0x0042d140 */ char board_bg_name[32];              /* the level's background (.LBM) */
/* 0x0042d154 */ int cube_moved;                      /* the cube has to be redrawn */
/* 0x0042dc8c */ int cube_col;                        /* out of address order: see board_tick */
/* 0x0042d160 */ GBitmap texture_bitmap;              /* texture.lbm */
/* 0x0042d188 */ int roll_time_x;                     /* timing measured by cube_measure_speed */
/* 0x0042d190 */ BoardView board_views[30];
/* 0x0042d3f0 */ Texture *multiplier_textures[16];  /* x2..x9, two frames each (rows 0, 1) */
/* 0x0042d430 */ Texture *life_force_textures[6];   /* a colour each, at row 0x140 */
/* 0x0042d448 */ int board_redraw_square;             /* the one square to redraw, or -1 */
/* 0x0042d450 */ PALETTEENTRY board_palette[256];     /* the palette as it is animated */
/* 0x0042d850 */ Vec3 board_eye;
/* 0x0042d860 */ PALETTEENTRY board_base_palette[256];/* the palette from the last ILBM loaded */
/* 0x0042dc60 */ int board_centre_row;              /* 5: the board's middle row */
/* 0x0042dc64 */ int board_need_full_redraw;
/* 0x0042dc68 */ int cube_next_colours;               /* colour set after the roll */
/* 0x0042dc6c */ float cube_angle;                    /* the roll's angle so far (radians) */
/* 0x0042dcfc */ int cube_row;                        /* out of address order: see board_tick */
/* 0x0042dc74 */ int palette_cycling;                 /* colour cycling is on */
/* 0x0042dc78 */ int cube_roll_y;                     /* rolling along y (1) or x (0) */
/* 0x0042dc7c */ int cube_colours;                    /* the cube's colour set (cube_colour_sets) */
/* 0x0042dc80 */ Vec3 cube_unused_vec;                /* (0, 100, 30): set, never read */
/* 0x0042d158 */ int cube_col_to;                   /* column the cube rolls to */
/* 0x0042dc90 */ float cube_angle_step;               /* radians a step (+ or -) */
/* 0x0042dca0 */ GBitmap background_bitmap;           /* title.lbm, then the level's background */
/* 0x0042dcc8 */ int board_square_dirty;
/* 0x0042dccc */ int palette_dirty;
/* 0x0042dcd0 */ BYTE *board_bits;                    /* = background_bitmap.bits */
/* 0x0042dce0 */ char board_texture_name[32];         /* "texture.lbm" or the level's */
/* 0x0042dcf0 */ int board_dirty;
/* 0x0042dcf4 */ int cube_steps_left;                 /* steps of the roll still to do */
/* 0x0042dcf8 */ int board_origin_x;                  /* where the 640x480 picture is in the window */
/* 0x0042dc70 */ int cube_row_to;
/* 0x0042dd00 */ char board_palette_name[32];
/* 0x0042dd10 */ RECT cube_old_rect;
/* 0x0042dd20 */ BoardSquare board_squares[121];
/* 0x0042ce80 */ ColourCycles board_cycles;           /* from the ILBM's CRNG chunks */
/* 0x00430c64 */ int display_16_colours;
/* 0x00430c68 */ int colour_animation;                /* the display can animate the palette */
/* 0x00430c70 */ RECT cube_rect;
/* 0x00430c80 */ int board_centre_col;
/* 0x00430c90 */ Vec3 board_target;
/* 0x00430c9c */ int board_offset_x;
/* 0x00430ca0 */ int screen_w;
/* 0x00430cb0 */ Texture *timer_textures[18];        /* 10..50 seconds, two frames each */
/* 0x00430cf8 */ int board_origin_y;
/* 0x00430cfc */ int screen_h;
/* 0x00430d08 */ Texture *global_textures[2];        /* two frames */
/* 0x00430d10 */ int roll_time_y;
/* 0x00430d50 */ Vec3 cube_face3d[4];
/* 0x00430d80 */ POINT3_I cube_face2d[4];
/* 0x00430db0 */ Texture *cube_textures[6];
/* 0x00430dd0 */ RECT cube_screen_rect;
/* 0x00430de0 */ RECT board_window_rect;
/* 0x00434000 */ CubeFace cube_faces[6] EXE_DATA(0x00434000);
/* 0x00434078 */ CubePoints cube EXE_DATA(0x00434078);
/* 0x00434198 */ int square_colours[6] EXE_DATA(0x00434198);                 /* the colour of each kind of square */
/* 0x004341b0 */ int cube_textured EXE_DATA(0x004341b0);                   /* Options > Display > Textured Cube */
/* 0x004341b8 */ CubeColourSet cube_colour_sets[24] EXE_DATA(0x004341b8);
/* 0x00434578 */ int roll_steps EXE_DATA(0x00434578);                      /* steps a roll takes */
/* 0x0043457c */ float roll_step_angle EXE_DATA(0x0043457c);               /* (pi/2) / roll_steps */
/* 0x00434580 */ int roll_frames_x EXE_DATA(0x00434580);
/* 0x00434584 */ int roll_frames_y EXE_DATA(0x00434584);
/* 0x00434588 */ int roll_ms EXE_DATA(0x00434588);                         /* time for the cube to roll a square */
/* 0x0043458c */ int roll_step_ms EXE_DATA(0x0043458c);
/* 0x00434590 */ int roll_measure_wanted EXE_DATA(0x00434590);
/* 0x00434594 */ int board_shown EXE_DATA(0x00434594);
/* 0x00434598 */ int board_full_redraw EXE_DATA(0x00434598);
/* 0x004345a0 */ RECT board_square_rect EXE_DATA(0x004345a0);
/* 0x004345b0 */ int board_fit_to_window EXE_DATA(0x004345b0);
/* 0x004345b4 */ int board_view_count EXE_DATA(0x004345b4);
/* 0x004345b8 */ int board_view EXE_DATA(0x004345b8);
/* 0x004345c0 */ int palette_timer EXE_DATA(0x004345c0);
/* 0x004345c4 */ int palette_cycling_on EXE_DATA(0x004345c4);
/* 0x004345c8 */ BoardFitPoint board_fit_points[12] EXE_DATA(0x004345c8);

/* 0x00404b90: take an ILBM's palette (6 bits a component), keep it as the base, and make it
 * the display's (the second argument is not used). On a 16-colour display, entries 204 on get the 6 primary colours and, from
 * 210, 6 entries for each of them (the colour, its light and grey shades). */
int board_set_palette(const BYTE *rgb, int unused)
{
    RGBQUAD q[256];
    int i, k = 256;
    RGBQUAD *e, *f;

    for (i = 0; i < 256; i++) {
        q[i].rgbRed = board_base_palette[i].peRed = (BYTE)(rgb[3 * i] << 2);
        q[i].rgbGreen = board_base_palette[i].peGreen = (BYTE)(rgb[3 * i + 1] << 2);
        q[i].rgbBlue = board_base_palette[i].peBlue = (BYTE)(rgb[3 * i + 2] << 2);
        board_base_palette[i].peFlags = PC_RESERVED;
    }
    if (display_16_colours) {
        e = &q[204];
        f = &q[210];
        for (k = 1; k < 7; k++, e++, f += 6) {
            e->rgbRed = (k & 1) ? 0xff : 0;
            e->rgbGreen = (k & 2) ? 0xff : 0;
            e->rgbBlue = (k & 4) ? 0xff : 0;
            f[0] = *e;
            f[1] = *e;
            f[2].rgbRed = (k & 1) ? 0xff : 0x80;
            f[2].rgbGreen = (k & 2) ? 0xff : 0x80;
            f[2].rgbBlue = (k & 4) ? 0xff : 0x80;
            f[3].rgbBlue = f[3].rgbGreen = f[3].rgbRed = 0x40;
            f[4].rgbBlue = f[4].rgbGreen = f[4].rgbRed = 0x80;
            f[5] = f[0];
        }
    }
    gdrv_display_palette(q);
    memcpy(board_palette, board_base_palette, sizeof(board_palette));
    return k;
}

MATCH_PAD(board_cycle_colours, 7)
/* 0x00404cd0: advance the colour cycles and animate the palette entries that moved */
void board_cycle_colours(ColourCycles *cyc, PALETTEENTRY *pal_unused)
{
    int lo_min, hi_max, i, lo, hi;
    ColourCycle *c;
    PALETTEENTRY tmp;

    (void)pal_unused;
    if (!colour_animation || !palette_cycling_on)
        return;
    if (palette_dirty)
        board_reset_palette();
    lo_min = 256;
    hi_max = -1;
    i = 0;
#ifndef MATCHING
    lo = hi = 0;        /* the EXE leaves them unset until a range moves */
#endif
    for (c = &cyc->cycle[cyc->count - 1]; i < cyc->count; i++, c--) {   /* the last range first */
        c->acc = c->rate + c->acc;
        if (c->acc < 0x1332)
            continue;
        c->acc -= 0x1332;
        if (c->low > c->high) {                       /* backwards */
            lo = c->high;
            hi = c->low;
            tmp = board_palette[lo];
            memmove(&board_palette[lo], &board_palette[lo + 1], (hi - lo) * 4);
            board_palette[hi] = tmp;
        } else if (c->low < c->high) {
            lo = c->low;
            hi = c->high;
            tmp = board_palette[hi];
            memmove(&board_palette[lo + 1], &board_palette[lo], (hi - lo) * 4);
            board_palette[lo] = tmp;
        }
        /* note: equal ends reuse the last range's lo and hi (unset before the first) */
        if (lo < lo_min)
            lo_min = lo;
        if (hi > hi_max)
            hi_max = hi;
    }
    if (hi_max > lo_min) {
        if (lo_min < 10)
            lo_min = 10;
        if (hi_max > 245)
            hi_max = 245;
        pal_animate(lo_min, hi_max - lo_min + 1, &board_palette[lo_min]);
    }
}

/* 0x00404e70: black out the animated part of the palette (10..245) */
void board_black_palette(void)
{
    if (!colour_animation)
        return;
    memset(board_palette, 0, sizeof(board_palette));
    pal_animate(10, 491, &board_palette[10]); /* 491 as in the EXE: only the PC_RESERVED entries change */
    palette_dirty = 1;
}

MATCH_PAD(board_reset_palette, 8)
/* 0x00404eb0: put the base palette back and restart the colour cycles */
void board_reset_palette(void)
{
    RGBQUAD q[256];
    int i;

    if (!colour_animation)
        return;
    for (i = 0; i < 256; i++) {
        q[i].rgbRed = board_base_palette[i].peRed;
        q[i].rgbGreen = board_base_palette[i].peGreen;
        q[i].rgbBlue = board_base_palette[i].peBlue;
    }
    gdrv_display_palette(q);
    memcpy(board_palette, board_base_palette, sizeof(board_palette));
    for (i = 0; i < board_cycles.count; i++) {
        board_cycles.cycle[i].active = 0;
        board_cycles.cycle[i].acc = 0;
    }
    gdrv_bitmap_palette_changed(&background_bitmap);
    palette_dirty = 0;
}

/* 0x00404f60: count down the palette timer, cycling the colours every 55 ms */
void board_palette_tick(int ms)
{
    palette_timer -= ms;
    if (palette_cycling && palette_timer <= 0) {
        board_cycle_colours(&board_cycles, board_base_palette);
        palette_timer = 55;
    }
}

/* 0x00404fa0: set up the view transform from the current board view */
void board_setup_view(void)
{
    BoardView *v = &board_views[board_view];

    board_eye.x = 0;
    board_eye.y = -0.01f;
    board_eye.z = v->distance;
    /* the parentheses keep CL from folding the two constants into one */
    view_look_at(&board_eye, &board_target, 1, 0,
                 (float)((v->fov * 3.14159265359) * (1.0 / 180.0)), screen_w, screen_h);
    view_rotate(v->rot_x, v->rot_y, v->rot_z);
}

MATCH_PAD(board_face_hidden, 3)
/* 0x00405020: the three points' triple product is negative: the face is turned away */
int board_face_hidden(const Vec3 *p)
{
    float x0 = p[0].x, x1 = p[1].x, y0 = p[0].y, y1 = p[1].y, z0 = p[0].z, z1 = p[1].z;
    float d = (z1 * x0 - z0 * x1) * p[2].y
             + (z0 * y1 - z1 * y0) * p[2].x
             + (y0 * x1 - y1 * x0) * p[2].z;
    return d < 0.0f;
}

/* 0x004050a0: draw the board: every square on a full redraw, else the one square that
 * changed; then the cube, if it moved */
void board_draw(void)
{
    POINT3_I pts[4];
    Vec3 v[4];
    RECT r;
    Matrix rm;
    int i, solid, kind, k, colour, t;
    BoardSquare *sq;
    Vec3 off;

    solid = level_solid();
    if (board_full_redraw) {
        for (i = 0, sq = board_squares; i < 121; i++, sq++) {
            kind = game_square_kind(i);
            if (kind == 7)
                continue;
            if (!solid) {
                for (k = 0; k < 4; k++) {
                    m3_transform(&view_matrix, &sq->top[k], &v[k]);
                    board_project(&v[k], &pts[k]);
                    pts[k].x += board_offset_x;
                    pts[k].y += board_offset_y;
                }
                poly_fill(4, pts, (BYTE)sq->colour);
            }
            for (k = 0; k < 4; k++) {
                m3_transform(&view_matrix, &sq->inner[k], &v[k]);
                board_project(&v[k], &pts[k]);
                pts[k].x += board_offset_x;
                pts[k].y += board_offset_y;
            }
            colour = square_colours[game_square_colour(i)];
            t = game_square_frame(kind, i);
            switch (kind) {
            case 0:
            case 1:
            case 2:
                if (kind == 2)
                    poly_fill(4, pts, (BYTE)colour);
                else if (solid)
                    poly_fill(4, pts, (BYTE)sq->colour);
                else
                    poly_copy(4, pts, texture_bitmap.bits);
                break;
            case 3:
                multiplier_textures[t]->zero_color = (BYTE)colour;
                poly_texture(pts, multiplier_textures[t]);
                break;
            case 4:
                global_textures[t]->zero_color = (BYTE)colour;
                poly_texture(pts, global_textures[t]);
                break;
            case 5:
                timer_textures[t]->zero_color = (BYTE)colour;
                poly_texture(pts, timer_textures[t]);
                break;
            case 6:
                poly_texture(pts, life_force_textures[game_square_colour(i)]);
                break;
            }
        }
        board_square_dirty = 0;
        board_need_full_redraw = 1;
        cube_moved = 1;
    } else if (cube_moved) {
        board_restore_cube_area();
    }
    if (board_square_dirty) {
        kind = game_square_kind(board_redraw_square);
        sq = &board_squares[board_redraw_square];
        board_square_rect.right = 0;
        board_square_rect.left = screen_w;
        board_square_rect.bottom = 0;
        board_square_rect.top = screen_h;
        for (k = 0; k < 4; k++) {
            m3_transform(&view_matrix, &sq->top[k], &v[k]);
            board_project(&v[k], &pts[k]);
            pts[k].x += board_offset_x;
            pts[k].y += board_offset_y;
            if (board_square_rect.left > pts[k].x)
                board_square_rect.left = pts[k].x;
            else if (board_square_rect.right < pts[k].x)
                board_square_rect.right = pts[k].x;
            if (board_square_rect.top > pts[k].y)
                board_square_rect.top = pts[k].y;
            else if (board_square_rect.bottom < pts[k].y)
                board_square_rect.bottom = pts[k].y;
        }
        /* flip to window rows */
        k = screen_h - board_square_rect.top - 1;
        board_square_rect.top = screen_h - board_square_rect.bottom - 1;
        board_square_rect.bottom = k;
        if (!cube_moved && IntersectRect(&r, &cube_screen_rect, &board_square_rect)) {
            board_restore_cube_area();
            cube_moved = 1;
        }
        if (kind == 7) {
            poly_copy(4, pts, texture_bitmap.bits);
        } else {
            if (!solid)
                poly_fill(4, pts, (BYTE)sq->colour);
            for (k = 0; k < 4; k++) {
                m3_transform(&view_matrix, &sq->inner[k], &v[k]);
                board_project(&v[k], &pts[k]);
                pts[k].x += board_offset_x;
                pts[k].y += board_offset_y;
            }
            colour = square_colours[game_square_colour(board_redraw_square)];
            t = game_square_frame(kind, board_redraw_square);
            switch (kind) {
            case 0:
            case 1:
            case 2:
                if (kind == 2)
                    poly_fill(4, pts, (BYTE)colour);
                else if (solid)
                    poly_fill(4, pts, (BYTE)sq->colour);
                else
                    poly_copy(4, pts, texture_bitmap.bits);
                break;
            case 3:
                multiplier_textures[t]->zero_color = (BYTE)colour;
                poly_texture(pts, multiplier_textures[t]);
                break;
            case 4:
                global_textures[t]->zero_color = (BYTE)colour;
                poly_texture(pts, global_textures[t]);
                break;
            case 5:
                timer_textures[t]->zero_color = (BYTE)colour;
                poly_texture(pts, timer_textures[t]);
                break;
            case 6:
                poly_texture(pts, life_force_textures[game_square_colour(board_redraw_square)]);
                break;
            }
        }
        board_square_dirty = 0;
    } else {
        board_square_rect.left = -1;
    }
    if (!cube_moved)
        return;
    /* the cube: rotate its points by the roll so far, then draw its visible faces */
    cube_reset_points(10.0f);
    if (*(DWORD *)&cube_angle & 0x7fffffff) {
        if (cube_roll_y)
            m3_rotation_x(&rm, cube_angle);
        else
            m3_rotation_y(&rm, cube_angle);
        for (k = 0; k < 8; k++)
            m3_transform(&rm, &cube.points[k], &cube.points[k]);
    }
    off.x = (float)((cube_col - board_centre_col) * 10.0);
    off.y = (float)((board_centre_row - cube_row) * 10.0);
    off.z = 0;
    for (k = 0; k < 8; k++) {
        v3_add(&off, &cube.points[k], &cube.points[k]);
        m3_transform(&view_matrix, &cube.points[k], &cube.view[k]);
        board_project(&cube.view[k], &cube.screen[k]);
        cube.screen[k].x += board_offset_x;
        cube.screen[k].y += board_offset_y;
    }
    cube_update_rect();
    cube_save_area();
    for (i = 0; i < 6; i++) {
        cube_face_points3d(i);
        if (board_face_hidden(cube_face3d))
            continue;
        cube_face_points2d(i);
        if (!cube_textured)
            poly_fill(4, cube_face2d, square_colours[cube_faces[i].colour]);
        else
            poly_texture(cube_face2d, cube_textures[cube_faces[i].colour]);
    }
}

/* 0x00405740: lay out the n x n squares, size apart, centred on 0 */
void board_build(int n, float size)
{
    float start, inner, x, y, y_in, y_inner, x2, y2;
    int i, j;
    int gap, inset;
    BoardSquare *sq = board_squares;

    y = (float)(n / 2) * size;
    start = -y;
    if (level_solid()) {        /* solid squares: a 1-unit gap, no inset */
        gap = 1;
        inset = 0;
    } else {
        gap = 0;
        inset = 1;
    }
    inner = size - inset - gap;
    for (i = 0; i < 11; i++) {
        y2 = y - gap + size;
        y_in = y + inset;
        y_inner = y + inner;
        x = start;
        for (j = 0; j < 11; j++, sq++) {
            x2 = x - gap + size;
            sq->top[0].x = x;  sq->top[0].y = y;       sq->top[0].z = 0;
            sq->top[1].x = x2; sq->top[1].y = y;       sq->top[1].z = 0;
            sq->top[2].x = x2; sq->top[2].y = y2; sq->top[2].z = 0;
            sq->top[3].x = x;  sq->top[3].y = y2; sq->top[3].z = 0;
            sq->inner[0].x = x + inset; sq->inner[0].y = y_in;    sq->inner[0].z = 0;
            sq->inner[1].x = x + inner; sq->inner[1].y = y_in;    sq->inner[1].z = 0;
            sq->inner[2].x = x + inner; sq->inner[2].y = y_inner; sq->inner[2].z = 0;
            sq->inner[3].x = x + inset; sq->inner[3].y = y_inner; sq->inner[3].z = 0;
            sq->colour = 0;
            x += size;
        }
        y -= size;
    }
}

/* 0x004058b0: the cube's 8 corners, size wide */
void cube_reset_points(float size)
{
    cube.points[0].x = 0;    cube.points[0].y = 0;    cube.points[0].z = size;
    cube.points[1].x = size; cube.points[1].y = 0;    cube.points[1].z = size;
    cube.points[2].x = size; cube.points[2].y = size; cube.points[2].z = size;
    cube.points[3].x = 0;    cube.points[3].y = size; cube.points[3].z = size;
    cube.points[4].x = 0;    cube.points[4].y = size; cube.points[4].z = 0;
    cube.points[5].x = 0;    cube.points[5].y = 0;    cube.points[5].z = 0;
    cube.points[6].x = size; cube.points[6].y = 0;    cube.points[6].z = 0;
    cube.points[7].x = size; cube.points[7].y = size; cube.points[7].z = 0;
}

/* 0x00405940: load texture.lbm and title.lbm, build the textures, set up the board. Returns 0
 * on success, 1 after an error box. */
int board_init(int w, int h)
{
    RECT_I clip;
    int err, ret;
    BoardView *v;
    char *msg;

    clip.x = 0;
    clip.y = 0;
    screen_w = w;
    clip.w = w;
    screen_h = h;
    clip.h = h;
    if ((err = ilbm_init()) == 0 &&
        (err = ilbm_load(&texture_bitmap, path_join("\\art", "texture.lbm"), w, h)) == 0) {
        strcpy(board_texture_name, "texture.lbm");
        if (ilbm_load(&background_bitmap, path_join("\\art", "title.lbm"), w, h) != 0) {
            gdrv_destroy_bitmap(&texture_bitmap);
            if (err == 2)
                msg = load_string(68, 0);
            else
                msg = load_string(66, 0);
            MessageBox(main_hwnd, msg, NULL, MB_ICONHAND);
            return 1;
        }
        if (board_make_textures() && gdrv_create_bitmap(&cube_bitmap, 150, 150) == 0) {
            board_bits = background_bitmap.bits;
            poly_init(&clip, 0, background_bitmap.bits, w, h);
            display_16_colours = pal_is_16_colours();
            colour_animation = !display_16_colours && pal_is_palette_device();
            /* view 0: x -0.8, fov 50, distance 200; copied to all 30 */
            board_views[0].rot_x = -0.8f;
            board_views[0].fov = 50.0f;
            board_views[0].distance = 200.0f;
            board_views[0].rot_z = 0;
            board_views[0].rot_y = 0;
            for (v = &board_views[1]; v < &board_views[30]; v++)
                *v = v[-1];
            board_target.x = 0;
            board_target.y = 0;
            board_target.z = 0;
            board_build(11, 10.0f);
            cube_reset_points(10.0f);
            cube_col = 5;
            board_centre_col = 5;
            cube_row = 5;
            board_centre_row = 5;
            cube_unused_vec.x = 0;
            cube_unused_vec.y = 100.0f;
            cube_unused_vec.z = 30.0f;
            ret = 0;
            return ret;
        }
        gdrv_destroy_bitmap(&texture_bitmap);
        gdrv_destroy_bitmap(&background_bitmap);
        MessageBox(main_hwnd, load_string(68, 0), NULL, MB_ICONHAND);
        return 1;
    }
    if (err == 2)
        msg = load_string(68, 0);
    else
        msg = load_string(67, 0);
    MessageBox(main_hwnd, msg, NULL, MB_ICONHAND);
    return 1;
}

/* 0x00405be0: show the board (or the title picture) in the window */
void board_show(void)
{
    if (!board_shown) {
        board_update_window_origin();
        gdrv_blat(&background_bitmap, board_origin_x, board_origin_y);
        return;
    }
    board_load_level_art();
    if (board_full_redraw) {
        board_tick(0);
        return;
    }
    if (board_dirty)
        board_draw();
    board_update_window_origin();
    gdrv_blat(&background_bitmap, board_origin_x, board_origin_y);
}

/* 0x00405c50: free the textures and bitmaps */
void board_free(void)
{
    Texture **t;

#define FREE_TEX(t)                                         \
    if (*(t)) {                                             \
        if ((*(t))->bits) {                                 \
            GlobalUnlock(GlobalHandle((*(t))->bits));       \
            GlobalFree(GlobalHandle((*(t))->bits));         \
        }                                                   \
        free(*(t));                                         \
    }
    for (t = cube_textures; t < cube_textures + 6; t++)
        FREE_TEX(t);
    for (t = life_force_textures; t < life_force_textures + 6; t++)
        FREE_TEX(t);
    for (t = multiplier_textures; t < multiplier_textures + 16; t++)
        FREE_TEX(t);
    for (t = global_textures; t < global_textures + 2; t++)
        FREE_TEX(t);
    for (t = timer_textures; t < timer_textures + 18; t++)
        FREE_TEX(t);
#undef FREE_TEX
    gdrv_destroy_bitmap(&cube_bitmap);
    gdrv_destroy_bitmap(&texture_bitmap);
    gdrv_destroy_bitmap(&background_bitmap);
    ilbm_free();
}

/* 0x00405dc0: the game's tick for the board: step the cube's roll, redraw what changed */
int board_tick(int ms)
{
    int landed = -1;

    cube_step_timer -= ms;
    if (cube_steps_left && cube_step_timer <= 0) {
        if (--cube_steps_left) {
            cube_angle += cube_angle_step;
        } else {
            /* the roll is over: the cube is on its new square. (cube_row and cube_col are
             * declared before cube_row_to and cube_col_to so that CL loads them first.) */
            cube_angle = 0;
            if (cube_roll_y) {
                if (cube_row != cube_row_to) {
                    cube_row = cube_row_to;
                    cube_set_colours(cube_next_colours);
                }
            } else if (cube_col_to != cube_col) {
                cube_col = cube_col_to;
                cube_set_colours(cube_next_colours);
            }
            landed = cube_col + cube_row * 11;
        }
        cube_step_timer += roll_step_ms;
        cube_moved = 1;
        board_dirty = 1;
    }
    if (board_dirty) {
        if (board_full_redraw) {
            board_clear_window();
            if (board_fit_to_window)
                board_fit();
            else
                board_setup_view();
        }
        board_draw();
        if (!board_full_redraw) {
            board_blit_changes();
        } else {
            board_update_window_origin();
            gdrv_blat(&background_bitmap, board_origin_x, board_origin_y);
            board_full_redraw = 0;
        }
        board_dirty = 0;
    }
    cube_moved = 0;
    if (landed != -1)
        cube_landed(landed, cube_colours);
    board_palette_tick(ms);
    return 1;
}

/* 0x00405f30: the cube's screen rectangle (window rows) */
void cube_update_rect(void)
{
    POINT3_I *p;
    int t;

    cube_screen_rect.right = cube.screen[0].x;
    cube_screen_rect.left = cube.screen[0].x;
    cube_screen_rect.bottom = cube.screen[0].y;
    cube_screen_rect.top = cube.screen[0].y;
    for (p = &cube.screen[1]; p < &cube.screen[8]; p++) {
        if (p->x < cube_screen_rect.left)
            cube_screen_rect.left = p->x;
        else if (p->x > cube_screen_rect.right)
            cube_screen_rect.right = p->x;
        if (p->y < cube_screen_rect.top)
            cube_screen_rect.top = p->y;
        else if (p->y > cube_screen_rect.bottom)
            cube_screen_rect.bottom = p->y;
    }
    t = screen_h - cube_screen_rect.top - 1;
    cube_screen_rect.top = screen_h - cube_screen_rect.bottom - 1;
    cube_screen_rect.bottom = t;

}

/* 0x00405fc0: remember where the cube was and save what is under it */
void cube_save_area(void)
{
    cube_old_rect = cube_rect;
    cube_rect = cube_screen_rect;
    gdrv_copy_bitmap(&cube_bitmap, cube_rect.right - cube_rect.left + 1,
                     cube_rect.bottom - cube_rect.top + 1, 0, 0, &background_bitmap,
                     cube_rect.left, cube_rect.top);
}

/* 0x00406050: put back what was under the cube */
void board_restore_cube_area(void)
{
    gdrv_copy_bitmap(&background_bitmap, cube_rect.right - cube_rect.left + 1,
                     cube_rect.bottom - cube_rect.top + 1, cube_rect.left, cube_rect.top,
                     &cube_bitmap, 0, 0);
}

/* 0x00406090: blit the parts of the board that changed to the window */
void board_blit_changes(void)
{
    RECT r;
    int whole = 0;

    UnionRect(&cube_old_rect, &cube_screen_rect, &cube_old_rect);
    if (board_square_rect.left != -1) {
        if (!cube_moved) {
            r.right = 0;
            r.left = 0;
        } else {
            IntersectRect(&r, &board_square_rect, &cube_old_rect);
        }
        if (r.left == 0 && r.right == 0) {
            gdrv_blit(&background_bitmap, board_square_rect.left, board_square_rect.top,
                           board_square_rect.left + board_origin_x, board_square_rect.top + board_origin_y,
                           board_square_rect.right - board_square_rect.left + 1,
                           board_square_rect.bottom - board_square_rect.top + 1);
            whole = board_square_rect.top + board_origin_y < 0;
        } else {
            UnionRect(&cube_old_rect, &board_square_rect, &cube_old_rect);
        }
    }
    if (!cube_moved) {
        if (whole)
            board_update_window_origin();
        return;
    }
    if (whole || cube_old_rect.top + board_origin_y < 0)
        board_update_window_origin();
    gdrv_blit(&background_bitmap, cube_old_rect.left, cube_old_rect.top,
                   cube_old_rect.left + board_origin_x, cube_old_rect.top + board_origin_y,
                   cube_old_rect.right - cube_old_rect.left + 1, cube_old_rect.bottom - cube_old_rect.top + 1);
}

/* 0x004061e0: clear the window and fill the background with texture.lbm */
void board_clear_window(void)
{
    if (!board_need_full_redraw)
        return;
    overcoat_clear();
    window_clear();
    gdrv_copy_bitmap(&background_bitmap, background_bitmap.width, background_bitmap.height, 0, 0,
                     &texture_bitmap, 0, 0);
}

/* 0x00406220: project a view-space point to the screen, rows counted from the top */
void board_project(const Vec3 *v, POINT3_I *p)
{
    view_project(v, p);
    p->y = screen_h - p->y - 1;
}

/* 0x00406250: the 3 first points (view space) of face i */
void cube_face_points3d(int i)
{
    int k;

    for (k = 0; k < 4; k++)
        cube_face3d[k] = cube.view[cube_faces[i].point[k]];
}

/* 0x004062a0: the 4 screen points of face i */
void cube_face_points2d(int i)
{
    int k;

    for (k = 0; k < 4; k++)
        cube_face2d[k] = cube.screen[cube_faces[i].point[k]];
}

/* 0x004062f0: give the cube colour set n */
void cube_set_colours(int n)
{
    int k;

    for (k = 0; k < 6; k++)
        cube_faces[k].colour = cube_colour_sets[n].face[k];
    cube_colours = n;
}

/* 0x00406320: "Fit Board to Window": shrink or grow the current view's distance until the
 * board and the cube at its 12 test positions fit the window, then centre it */
void board_fit(void)
{
    int win_w, win_h, again, grew = 0, rotated;
    RECT r;         /* the board's extent on the screen */
    unsigned i;
    BoardFitPoint *fp;
    Vec3 *p;        /* walks cube.points; cube.view is p + 8, cube.screen p + 16 */
    Vec3 off;
    Matrix rm;

    r.left = 0;
    again = 1;

    win_w = board_window_rect.right - board_window_rect.left;
    win_h = board_window_rect.bottom - board_window_rect.top;
    if (screen_w < win_w)
        win_w = screen_w;
    if (win_h > screen_h)
        win_h = screen_h;
    win_h -= 12;
    do {
        board_setup_view();
        for (i = 0, fp = board_fit_points; i < 12; i++, fp++) {
            cube_reset_points(10.0f);
            off.x = (float)((fp->col - board_centre_col) * 10.0);
            off.y = (float)((board_centre_row - fp->row) * 10.0);
#ifndef MATCHING
            off.z = 0;      /* never set in the original (stack garbage) */
#endif
            if (*(DWORD *)&fp->angle_x & 0x7fffffff) {
                rotated = 1;
                m3_rotation_x(&rm, fp->angle_x);
            } else if (*(DWORD *)&fp->angle_y & 0x7fffffff) {
                rotated = 1;
                m3_rotation_y(&rm, fp->angle_y);
            } else {
                rotated = 0;
            }
            for (p = cube.points; p < cube.points + 8; p++) {
                if (rotated)
                    m3_transform(&rm, p, p);
                v3_add(&off, p, p);
                m3_transform(&view_matrix, p, p + 8);
                board_project(p + 8, (POINT3_I *)(p + 16));
                if (i == 0 && p == cube.points) {
                    r.left = r.right = cube.screen[0].x;
                    r.top = r.bottom = cube.screen[0].y;
                } else {
                    if (((POINT3_I *)(p + 16))->x < r.left)
                        r.left = ((POINT3_I *)(p + 16))->x;
                    else if (((POINT3_I *)(p + 16))->x > r.right)
                        r.right = ((POINT3_I *)(p + 16))->x;
                    if (((POINT3_I *)(p + 16))->y < r.top)
                        r.top = ((POINT3_I *)(p + 16))->y;
                    else if (((POINT3_I *)(p + 16))->y > r.bottom)
                        r.bottom = ((POINT3_I *)(p + 16))->y;
                }
            }
        }
        if (r.right - r.left < win_w && r.bottom - r.top < win_h) {
            if (grew != 1)
                board_views[board_view].distance -= 10.0;    /* too far: come closer */
            else
                again = 0;      /* it fits after growing: done */
        } else {
            board_views[board_view].distance += 1.0;
            grew = 1;
        }
    } while (again);
    board_offset_x = (screen_w - r.right + r.left - 1) / 2 - r.left;
    board_offset_y = (r.bottom - r.top - screen_h + 1) / 2 - r.bottom + screen_h - 7;
    if (board_shown) {
        board_full_redraw = 1;
        board_dirty = 1;
    }
}

/* 0x004065d0: the window was resized: centre the picture in it, refit the board */
void board_window_resized(RECT *r, int status_h)
{
    if (r->right - r->left + board_window_rect.left == board_window_rect.right &&
        r->bottom - r->top + board_window_rect.top == board_window_rect.bottom)
        return;
    board_window_rect = *r;
    board_origin_x = (board_window_rect.right - board_window_rect.left - screen_w) / 2;
    board_origin_y = (board_window_rect.bottom - board_window_rect.top - screen_h) / 2 - status_h / 2;
    board_fit();
}

/* 0x00406670: square i changed: redraw it */
void board_square_changed(int i)
{
    if (board_full_redraw || !board_shown)
        return;
    board_square_dirty = 1;
    board_redraw_square = i;
    if (!board_dirty) {
        board_dirty = 1;
        board_tick(0);
    }
}

/* 0x004066b0: put the cube on square i with colour set colours */
void cube_place(int i, int colours)
{
    board_dirty = 1;
    cube_row = i / 11;
    cube_col = i % 11;
    cube_set_colours(colours);
    cube_steps_left = 0;
    cube_angle = 0;
}

/* 0x00406700: show the board */
void board_start(void)
{
    board_build(11, 10.0f);
    board_load_level_art();
    board_dirty = 1;
    board_full_redraw = 1;
    board_shown = 1;
}

/* 0x00406730: start rolling the cube: 0 left, 1 right, 2 up, 3 down */
void cube_roll(int dir)
{
    switch (dir) {
    case 0:
        cube_angle_step = -roll_step_angle;
        cube_steps_left = roll_steps;
        cube_col_to = cube_col - 1;
        cube_roll_y = 0;
        cube_next_colours = cube_colour_sets[cube_colours].next[0];
        break;
    case 1:
        if (cube_steps_left || cube_col == 10)
            return;
        cube_col++;
        cube_steps_left = roll_steps;
        cube_angle_step = roll_step_angle;
        cube_roll_y = 0;
        cube_col_to = cube_col;
        cube_angle = -(cube_steps_left * roll_step_angle);
        cube_set_colours(cube_colour_sets[cube_colours].next[1]);
        break;
    case 2:
        if (cube_steps_left || cube_row == 0)
            return;
        cube_angle_step = -roll_step_angle;
        cube_row--;
        cube_steps_left = roll_steps;
        cube_row_to = cube_row;
        cube_roll_y = 1;
        cube_angle = (float)cube_steps_left * roll_step_angle;
        cube_set_colours(cube_colour_sets[cube_colours].next[2]);
        break;
    case 3:
        if (cube_steps_left || cube_row == 10)
            return;
        cube_steps_left = roll_steps;
        cube_angle_step = roll_step_angle;
        cube_row_to = cube_row + 1;
        cube_roll_y = 1;
        cube_next_colours = cube_colour_sets[cube_colours].next[3];
        break;
    default:
        return;
    }
    cube_step_timer = 0;
}

/* 0x004068f0 */
int cube_rolling(void)
{
    return cube_steps_left;
}

/* 0x00406900 */
int cube_colour_set_top(int n)
{
    return cube_colour_sets[n].face[2]; /* the top face */
}

/* 0x00406910 */
void palette_cycling_start(void)
{
    palette_cycling = 1;
    palette_timer = 55;
}

/* 0x00406930 */
void palette_cycling_stop(void)
{
    palette_cycling = 0;
    board_reset_palette();
}

/* 0x00406940: load the level's texture, background and palette pictures if they changed */
void board_load_level_art(void)
{
    int bg_changed;
    int pal_changed;
    int loaded = 0;
    int tex_changed;

    tex_changed = strcmp(board_texture_name, level_set_get_texture());
    bg_changed = strcmp(board_bg_name, level_background());
    pal_changed = strcmp(board_palette_name, level_palette());
    if (tex_changed || bg_changed || pal_changed) {
        overcoat_clear();
        window_clear();
        if (game_running()) {
            if (game_levels_played() || game_in_bonus())
                window_draw_text(load_string(82, 0));     /* "Transcending..." */
            else
                window_draw_text(load_string(83, 0));     /* "Ascending..." */
        }
    }
    if (tex_changed) {
        gdrv_copy_bitmap(&background_bitmap, background_bitmap.width, background_bitmap.height,
                         0, 0, &texture_bitmap, 0, 0);
        if (ilbm_load_body(&texture_bitmap, path_join("\\art", level_set_get_texture())) == 0) {
            strcpy(board_texture_name, level_set_get_texture());
            loaded = 1;
            board_make_textures();
            board_full_redraw = 1;
        }
    }
    if (bg_changed) {
        strcpy(board_bg_name, level_background());
        gdrv_copy_bitmap(&background_bitmap, background_bitmap.width, background_bitmap.height,
                         0, 0, &texture_bitmap, 0, 0);
        if (ilbm_load_body(&background_bitmap, path_join("\\art", board_bg_name)) != 0)
            gdrv_fill_bitmap(&background_bitmap, screen_w, screen_h, 0, 0, 9);
        gdrv_copy_bitmap(&texture_bitmap, texture_bitmap.width, texture_bitmap.height, 0, 0,
                         &background_bitmap, 0, 0);
        board_need_full_redraw = 0;
        board_full_redraw = 1;
    } else if (loaded) {
        gdrv_copy_bitmap(&texture_bitmap, texture_bitmap.width, texture_bitmap.height, 0, 0,
                         &background_bitmap, 0, 0);
    }
    if (pal_changed) {
        strcpy(board_palette_name, level_palette());
        ilbm_load_palette(&background_bitmap, path_join("\\art", board_palette_name));
    }
}

/* 0x00406c10: work out the roll's steps from the time a roll should take and the measured
 * drawing speed (frames drawn in 250 ms) */
void cube_compute_steps(void)
{
    int t, frames, ms, n;

    if (!board_shown)
        return;
    if (cube_textured) {
        ms = roll_time_y;
        frames = roll_frames_y;
    } else {
        ms = roll_time_x;
        frames = roll_frames_x;
    }
    t = roll_ms * 7 / 10;
    if (t < ms) {
        n = ms / frames;
        for (ms = n * frames; t < ms; ms -= n)
            frames--;
        roll_steps = frames;
        if (frames < 3)
            frames = 3;
    }
    roll_steps = frames;
    roll_step_angle = (float)(1.5707963267950003 / roll_steps);
    roll_step_ms = roll_ms / frames;
}

/* 0x00406cc0: time how many frames the cube draws in 250 ms, flat and textured */
void cube_measure_speed(void)
{
    int saved, n;
    DWORD t0;

    if (!roll_measure_wanted || !board_shown)
        return;
    if (board_full_redraw)
        board_tick(0);
    saved = cube_textured;
    cube_textured = 0;
    roll_time_x = t0 = timeGetTime();
    n = 0;
    if (timeGetTime() - t0 < 250)
        while (n < 10) {
            cube_moved = 1;
            board_dirty = 1;
            board_tick(0);
            n++;
            if (timeGetTime() - roll_time_x >= 250)
                break;
        }
    roll_time_x = timeGetTime() - roll_time_x;
    roll_frames_x = n;
    cube_compute_steps();
    if (roll_steps > 2) {
        cube_textured = 1;
        roll_time_y = t0 = timeGetTime();
        n = 0;
        if (timeGetTime() - t0 < 250)
            while (n < 10) {
                cube_moved = 1;
                board_dirty = 1;
                board_tick(0);
                n++;
                if (timeGetTime() - roll_time_y >= 250)
                    break;
            }
        roll_time_y = timeGetTime() - roll_time_y;
        roll_frames_y = n;
    } else {
        roll_time_y = roll_time_x;
        roll_frames_y = roll_frames_x;
    }
    cube_textured = saved;
    cube_compute_steps();
    cube_moved = 1;
    board_dirty = 1;
    board_tick(0);
    roll_measure_wanted = 0;
}

/* 0x00406e20 */
void cube_measure_later(void)
{
    roll_measure_wanted = 1;
}

/* 0x00406e30 */
int cube_get_roll_ms(void)
{
    return roll_ms;
}

/* 0x00406e40: the time a roll takes, 50 to 1000 ms (200 if out of range) */
void cube_set_roll_ms(int ms)
{
    if (ms < 50 || ms > 1000)
        ms = 200;
    roll_ms = ms;
    roll_steps = 10;
    roll_step_angle = 0.15707963705062866f;
    roll_step_ms = ms / 10;
    cube_compute_steps();
}

/* 0x00406e80 */
void cube_get_frames(short *x, short *y)
{
    *x = (short)roll_frames_x;
    *y = (short)roll_frames_y;
}

/* 0x00406ea0 */
void cube_set_frames(short x, short y)
{
    roll_frames_x = x;
    roll_frames_y = y;
    cube_compute_steps();
}

/* 0x00406ec0 */
int board_get_view_count(void)
{
    return board_view_count;
}

/* 0x00406ed0 */
int board_get_view(void)
{
    return board_view;
}

/* 0x00406ee0 .. 0x00406f60: the current view's values, times 10 (the dialog shows tenths) */
int board_get_rot_x(void) { return (int)(board_views[board_view].rot_x * 10.001); }      /* 0x00406ee0 */
int board_get_rot_y(void) { return (int)(board_views[board_view].rot_y * 10.001); }      /* 0x00406f00 */
int board_get_rot_z(void) { return (int)(board_views[board_view].rot_z * 10.001); }      /* 0x00406f20 */
int board_get_fov(void) { return (int)(board_views[board_view].fov * 10.001); }          /* 0x00406f40 */
int board_get_distance(void) { return (int)(board_views[board_view].distance * 10.001); }/* 0x00406f60 */

/* 0x00406f80 */
void board_set_view_count(int n)
{
    if (n >= 30)
        n = 30;
    board_view_count = n;
}

MATCH_PAD(board_select_view, 7)
/* 0x00406fa0 */
void board_select_view(int n)
{
    board_view = n;
    if (board_view_count <= n)
        board_view_count = n + 1;
    board_start();
    board_show();
}

/* 0x00406fd0 */
void board_set_view(int n)
{
    board_view = n;
}

/* 0x00406fe0 .. 0x00407060 */
void board_set_rot_x(int v) { board_views[board_view].rot_x = v * 0.1f; }       /* 0x00406fe0 */
void board_set_rot_y(int v) { board_views[board_view].rot_y = v * 0.1f; }       /* 0x00407000 */
void board_set_rot_z(int v) { board_views[board_view].rot_z = v * 0.1f; }       /* 0x00407020 */
void board_set_fov(int v) { board_views[board_view].fov = v * 0.1f; }           /* 0x00407040 */
void board_set_distance(int v) { board_views[board_view].distance = v * 0.1f; } /* 0x00407060 */

/* 0x00407080 */
int board_get_fit(void)
{
    return board_fit_to_window;
}

/* 0x00407090 */
void board_toggle_fit(void)
{
    board_fit_to_window = 1 - board_fit_to_window;
}

/* 0x004070b0 */
int board_view_size(void)
{
    return sizeof(BoardView);
}

/* 0x004070c0 */
BoardView *board_get_views(void)
{
    return board_views;
}

/* 0x004070d0: where the picture's top is: under the status bar */
void board_update_window_origin(void)
{
    HWND w;
    HWND old;
    RECT r;

    w = overcoat_get();
    if (!w)
        return;
    old = gdrv_set_hwnd(w);
    GetClientRect(w, &r);
    gdrv_blat(&background_bitmap, board_origin_x, board_origin_y + r.bottom - r.top);
    gdrv_set_hwnd(old);
}

/* 0x00407130 */
void board_clear(void)
{
    overcoat_clear();
    window_clear();
}

/* 0x00407140: show a full-screen picture (the win and lose screens) */
void board_show_picture(const char *name)
{
    board_shown = 0;
    board_full_redraw = 0;
    board_dirty = 0;
    ilbm_load_body(&background_bitmap, path_join("\\art", name));
    ilbm_load_palette(&background_bitmap, path_join("\\art", name));
    board_update_window_origin();
    gdrv_blat(&background_bitmap, board_origin_x, board_origin_y);
    palette_cycling_start();
    board_palette_name[0] = 0;
}

/* 0x004071c0 */
void board_show_again(void)
{
    board_show();
    palette_cycling_start();
    board_palette_name[0] = 0;
}

/* 0x004071e0: the win screen: a random win picture (art\win\*.lbm) */
void board_show_win_picture(void)
{
    board_show_picture(files_random_win_picture());
}

/* 0x004071f0: the lose screen: the level set's lose picture */
void board_show_lose_picture(void)
{
    board_show_picture(level_set_get_lose_picture());
    window_show_status();
}

/* 0x00407210: a 64 x 64 texture from bmp at (x, y) (y counted from the top), into tex or a new
 * one */
Texture *board_make_texture(GBitmap *bmp, int x, int y, Texture *tex)
{
    int i;
    int k;
    BYTE *src;
    BYTE *dst;
    int skip;

    if (!tex) {
        tex = (Texture *)malloc(25);
        if (!tex)
            return NULL;
        tex->x = 64;
        tex->y = 64;
        tex->bits_per_pixel = 8;
        tex->mode = 0;
        tex->bits = (BYTE *)GlobalLock(GlobalAlloc(GMEM_MOVEABLE, 64 * 64));
        if (!tex->bits) {
            free(tex);
            return NULL;
        }
    }
    skip = bmp->stride;
    src = bmp->bits + (bmp->height - y - 1) * skip + x;
    skip += 64;
    dst = tex->bits;
    for (i = 64; i; i--) {
        for (k = 64; k; k--)
            *dst++ = *src++;
        src -= skip;
    }
    return tex;
}

/* 0x004072c0 */
int board_get_origin_y(void)
{
    return board_origin_y;
}

/* 0x004072d0 */
int palette_cycling_enabled(void)
{
    return palette_cycling_on;
}

/* 0x004072e0 */
void palette_cycling_enable(int on)
{
    palette_cycling_on = on;
    if (!on)
        board_reset_palette();
}

/* 0x00407300 */
int cube_get_textured(void)
{
    return cube_textured;
}

/* 0x00407310 */
void cube_set_textured(int on)
{
    cube_textured = on;
    if (board_shown) {
        cube_moved = 1;
        board_dirty = 1;
        board_tick(0);
    }
    cube_compute_steps();
}

/* 0x00407340 */
int board_colour_animation(void)
{
    return colour_animation;
}

MATCH_PAD(board_make_textures, 17)
/* 0x00407350: cut the textures out of texture.lbm */
int board_make_textures(void)
{
    int ok = 1, i, x, y;

    for (i = 0; i < 6 && ok; i++) {
        cube_textures[i] =
            board_make_texture(&texture_bitmap, 0x80 + i * 0x40, 0x80, cube_textures[i]);
        if (!cube_textures[i])
            ok = 0;
    }
    for (i = 0; i < 6 && ok; i++) {
        life_force_textures[i] =
            board_make_texture(&texture_bitmap, i * 0x40, 0x140, life_force_textures[i]);
        if (!life_force_textures[i])
            ok = 0;
    }
    for (i = 0, y = 0, x = 0; i < 16 && ok; x += 0x40, i++) {
        if (i == 10)
            y += 0x40;
        multiplier_textures[i] = board_make_texture(&texture_bitmap, x, y, multiplier_textures[i]);
        if (multiplier_textures[i])
            multiplier_textures[i]->mode = 2;
    }
    for (i = 0; i < 2; i++) {
        global_textures[i] =
            board_make_texture(&texture_bitmap, i * 0x40, 0x80, global_textures[i]);
        if (global_textures[i])
            global_textures[i]->mode = 2;
    }
    y = 0xc0;
    for (i = 0, x = 0; i < 18; x += 0x40, i++) {
        if (i == 10)
            y += 0x40;
        timer_textures[i] = board_make_texture(&texture_bitmap, x, y, timer_textures[i]);
        if (timer_textures[i])
            timer_textures[i]->mode = 2;
        else
            ok = 0;
    }
    return ok;
}
