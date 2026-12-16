/*
 * game.c: the game's rules (0x00418300 - 0x0041ae07)
 *
 * The board (the manual's Unified Field) is 11 x 11 squares. The cube (the Light Body) rolls
 * from square to square; the colour on its top after a roll must match a block for the cube to
 * go onto it, and landing on a block of the same colour scores it. New Simple Blocks come at
 * random, faster and faster, with Multiplier, Global and Timer Blocks (the Bonus Blocks) now and
 * then; landing on the level's last Life Force goes on to the next level, and the game is lost
 * when the time runs out or the cube can't move. The Bonus Level (Abundance) or Challenge
 * Level (Quickening) is different: the Life Force moves about the board and the walls close
 * in. The Game Experience (EXP_) is the level set's.
 *
 * Everything a saved game needs is in one structure, `game` (GameState), written to the file
 * as it is.
 */
#include "endorfun.h"

/* .bss */
/* 0x0042bcb0 */ int game_was_saved;           /* saved or loaded since the game started */
/* 0x0042bcb4 */ DWORD game_last_tick;
/* 0x0042bcb8 */ int square_frame_base;        /* never set: always 0 */
/* 0x0042bcbc */ int game_started_once;
/* 0x0042bcc0 */ int input_repeat_ms;
/* 0x0042bcc4 */ int show_game_status;         /* Options: Show Game Status */
/* 0x0042bcc8 */ int save_game_alert;          /* Options: Save Game Alert */
/* 0x0042bccc */ int game_timing;              /* the clock runs (else only the palette) */
/* 0x0042bcd0 */ Level *current_level;
/* 0x0042bcd4 */ int game_over_pending;        /* won or lost: the score goes in at game_pause */
/* 0x0042bce0 */ GameState game;
/* 0x0042c47c */ int game_unsaved;
/* 0x0042c480 */ Level *bonus_levels;
/* 0x0042c484 */ Level *levels;
/* 0x0042c490 */ HighScores high_scores;
/* 0x0042c598 */ int title_countdown;          /* ms until the title or end screen moves on */

/* .data */
/* 0x00435930 */ CubeRoll cube_rolls[24] EXE_DATA(0x00435930);
/* 0x00435a20 */ int level_count EXE_DATA(0x00435a20);
/* 0x00435a24 */ int bonus_level_count EXE_DATA(0x00435a24);
/* 0x00435a2c */ int use_roll_table EXE_DATA(0x00435a2c);       /* 1: the top colour from cube_rolls */
/* 0x00435a30 */ int record_scores EXE_DATA(0x00435a30);        /* Options: Record Winning Times */
/* 0x00435a34 */ int new_score_index EXE_DATA(0x00435a34);      /* -1 */
/* 0x00435a38 */ int scores_saved EXE_DATA(0x00435a38);         /* 1 */
/* 0x00435a3c */ int last_life_force_colour EXE_DATA(0x00435a3c); /* -1 */

#define RAND(n) (rand() * (n) / 32768)
#define LIFE_FORCE() (&game.life_forces[game.life_force_count - game.life_force_left])

/* 0x00418300: 0, or 1 when out of memory */
int game_init(void)
{
    levels = (Level *)mem_alloc(0xfd34);
    if (!levels)
        return 1;
    memset(levels, 0, 0xfd34);
    current_level = levels;
    bonus_levels = (Level *)mem_alloc(0xfd34);
    if (!bonus_levels) {
        mem_free(levels);
        return 1;
    }
    memset(bonus_levels, 0, 0xfd34);
    files_load_options();
    games_init();
    messages_load();
    game.music_mode = 1;
    return 0;
}

/* 0x00418390 */
void game_shutdown(void)
{
    sound_stop();
    files_save_options();
    scores_save();
    messages_free();
    games_free();
    mem_free(levels);
    mem_free(bonus_levels);
}

/* 0x004183d0: the title screen */
void game_title(void)
{
    window_start_playing();
    board_clear();
    sound_play_loop("!102RHYT.WAV");
    board_show_again();
    title_timer_start(5000);
}

/* 0x00418400 */
int game_get_music_mode(void)
{
    return game.music_mode;
}

/* 0x00418410 */
void game_set_music_mode(int mode)
{
    game.music_mode = (short)mode;
}

/* 0x00418420: roll the cube (0 left, 1 right, 2 up, 3 down) if the square it would land on
 * takes the colour that would come on top; a bump sound otherwise */
void game_move(int dir)
{
    int row, col, top, pos;

    if (game.state != GS_PLAYING || cube_rolling())
        return;
    row = game_cube_pos() / 11;
    col = game_cube_pos() % 11;
    switch (dir) {
    case 0:
        if (col == 0) {
            sound_effect(1, -1);
            return;
        }
        col--;
        break;
    case 1:
        if (col == 10) {
            sound_effect(1, -1);
            return;
        }
        col++;
        break;
    case 2:
        if (row == 0) {
            sound_effect(1, -1);
            return;
        }
        row--;
        break;
    case 3:
        if (row == 10) {
            sound_effect(1, -1);
            return;
        }
        row++;
        break;
    }
    pos = row * 11 + col;
    top = cube_rolls[game.cube_set].next[dir];
    if (use_roll_table)
        top = cube_rolls[top].top;
    else
        top = cube_colour_set_top(top);
    if (square_accepts(pos, top) == -1) {

        sound_effect(1, -1);
        return;
    }
    cube_roll(dir);
}

/* 0x00418540 */
int rand_range(int lo, int hi)
{
    return rand() * (hi - lo + 1) / 32768 + lo;
}

/* 0x00418570: pos if it is empty, or a random empty square; -1 when there is none */
int random_empty_square(int pos)
{
    int i;
    Square *sq;

    for (i = 0; pos < 0 && i < 500; i++) {
        pos = RAND(121);
        if (game.squares[pos].kind != SQ_EMPTY)
            pos = -1;
    }
    if (pos < 0) {
        /* from a random square on */
        i = 0;
        pos = RAND(121);
        sq = &game.squares[pos];
        while (sq->kind != SQ_EMPTY && i < 121) {
            if (pos == 120) {
                /* BUG: goes on at square 1; square 0 is never looked at */
                pos = 0;
                sq = game.squares;
            }
            pos++;
            sq++;
            i++;
        }
        pos = i < 121 ? pos : -1;
    }
    if (pos < 0 || game.squares[pos].kind != SQ_EMPTY)
        return -1;
    return pos;
}

/* 0x00418630: take a square off the list of squares that go away */
void timed_remove(int pos)
{
    int i;
    short *p;

    for (i = 0, p = game.timed; p < game.timed + 120; p++, i++)
        if (*p == pos) {
            game.timed[i] = -1;
            game.timed_count--;
            return;
        }
}

MATCH_PAD(clear_around, 1)
/* 0x00418670: empty the eight squares around pos (not the walls). The offsets are those of a
 * board 11 wide: on the left and right edges they wrap to the other side. */
void clear_around(int pos)
{
    int off[8];
    int *p;
    int n;

    off[0] = -12;
    off[1] = -11;
    off[2] = -10;
    off[3] = -1;
    off[4] = 1;
    off[5] = 10;
    off[6] = 11;
    off[7] = 12;
    for (p = off; p < off + 8; p++) {
        n = *p + pos;
        if (n >= 0 && n < 121 && game.squares[n].kind != SQ_WALL)
            game.squares[n].kind = SQ_EMPTY;
    }
}

/* 0x004186f0: the cube has landed on pos (or is put on the board: a random square when pos is
 * -1), showing colour set `set` (a random one when out of range) */
void cube_landed(int pos, int set)
{
    int i, points;
    Square *sq;
    char old;

    for (i = 0; pos < 0 && i < 2000; i++) {
        pos = RAND(121);
        if (game.squares[pos].kind == SQ_WALL)
            pos = -1;
    }
    if (pos < 0)
        return;
    if (set < 0 || set > 23)
        set = RAND(24);
    game.cube_set = (short)set;
    game.cube_top = cube_rolls[game.cube_set].top;
    if (game.cube_pos >= 0)
        game.squares[game.cube_pos].kind = SQ_EMPTY;
    else
        clear_around(pos);
    sq = &game.squares[pos];
    old = sq->kind;
    points = square_land(pos);
    game.level_points += points;
    game_set_score(game_get_score() + points);
    game.cube_pos = (short)pos;
    sq->kind = SQ_CUBE;
    if (game_life_force_left() > 0) {
        if (game_life_force_pos() < 0) {
            life_force_place(-1);
            board_square_changed(game_life_force_pos());
            if (game.in_bonus)
                game.special_timer[0] = LIFE_FORCE()->time * 100;
        }
        if (old)
            board_square_changed(pos);
        return;
    }
    next_level(0);
}

MATCH_PAD(life_force_place, 1)
/* 0x00418870: put the next Life Force on the board, colour `colour` (a random one, not
 * the last one's, when out of range) */
void life_force_place(int colour)
{
    int stage = game.life_force_count - game.life_force_left;
    int pos = game.life_forces[stage].pos;
    int n;

    if (pos != -1 && (game.squares[pos].kind == SQ_CUBE || game.squares[pos].kind == SQ_WALL))
        pos = -1;
    for (n = 0; pos < 0 || game.squares[pos].kind == SQ_CUBE ||
                game.squares[pos].kind == SQ_WALL;) {
        if (n >= 2000)
            break;
        n++;
        pos = RAND(121);
    }
    if (n == 2000)
        return;
    timed_remove(pos);
    if (colour < 0 || colour >= 6)
        do
            colour = RAND(6);
        while (colour == last_life_force_colour);
    game.life_force_pos = (short)pos;
    last_life_force_colour = colour;
    game.squares[pos].colour = (char)colour;
    game.squares[pos].kind = SQ_LIFE_FORCE;
    game.squares[pos].points = game.life_forces[stage].points;
}

MATCH_PAD(life_force_choose_next, 2)
/* 0x00418960: choose where the Life Force goes next: `distance` squares from where it is, in a
 * random direction (anywhere when distance is -1) */
void life_force_choose_next(void)
{
    int dist, col, row, pos, n;

    if (game.life_force_pos == -1)
        return;
    dist = LIFE_FORCE()->distance;
    col = game.life_force_pos % 11;
    row = game.life_force_pos / 11;
    pos = -1;
    for (n = 0; n < 100;) {
        if (dist == -1 || n >= 100) {
            pos = random_empty_square(-1);
        } else {
            switch (RAND(4)) {
            case 0:
                /* BUG: dist < col, where the other three allow the board's edge */
                if (dist < col)
                    pos = game.life_force_pos - dist;
                break;
            case 1:
                if (col + dist < 11)
                    pos = game.life_force_pos + dist;
                break;
            case 2:
                if (dist <= row)
                    pos = game.life_force_pos - dist * 11;
                break;
            case 3:
                if (row + dist < 11)
                    pos = game.life_force_pos + dist * 11;
                break;
            }
        }
        if (pos != -1 && game.squares[pos].kind == SQ_CUBE)
            pos = -1;
        n++;
        if (pos != -1)
            break;
    }
    LIFE_FORCE()->pos = (short)pos;
}

/* 0x00418ab0: a Simple Block at pos (a random empty one when pos is -1 or taken), colour
 * `colour` (random when out of range). Its square, or -1. */
int add_simple_block(int pos, int colour)
{
    Square *sq;

    pos = random_empty_square(pos);
    if (pos == -1)
        return -1;
    sq = &game.squares[pos];
    sq->kind = SQ_SIMPLE;
    if (colour < 0 || colour > 5)
        colour = RAND(6);
    sq->colour = (char)colour;
    sq->points = current_level->points;
    return pos;
}

/* 0x00418b20: a Multiplier Block, there for `life` tenths of a second */
int add_multiplier_block(int pos, int colour, int life)
{
    Square *sq;

    pos = random_empty_square(pos);
    if (pos == -1)
        return -1;
    sq = &game.squares[pos];
    sq->kind = SQ_MULTIPLIER;
    if (colour < 0 || colour > 5)
        colour = RAND(6);
    sq->colour = (char)colour;
    sq->time = life * 100;
    sq->count = (short)(RAND(8) + 2);
    sq->points = current_level->points * sq->count;
    return pos;
}

/* 0x00418bc0: a Global Block */
int add_global_block(int pos, int colour, int life)
{
    Square *sq;

    pos = random_empty_square(pos);
    if (pos == -1)
        return -1;
    sq = &game.squares[pos];
    sq->kind = SQ_GLOBAL;
    if (colour < 0 || colour > 5)
        colour = RAND(6);
    sq->colour = (char)colour;
    sq->time = life * 100;
    sq->points = current_level->points;
    return pos;
}

/* 0x00418c40: a Timer Block: 10 to 50 seconds, in fives */
int add_timer_block(int pos, int colour, int life)
{
    Square *sq;

    pos = random_empty_square(pos);
    if (pos == -1)
        return -1;
    sq = &game.squares[pos];
    sq->kind = SQ_TIMER;
    if (colour < 0 || colour > 5)
        colour = RAND(6);
    sq->colour = (char)colour;
    sq->time = life * 100;
    sq->points = (short)((RAND(9) + 2) * 5);
    return pos;
}

/* 0x00418cd0: can the cube go anywhere? (1 while it rolls) */
int can_move(void)
{
    int found = 0, dx = 0, dy = 0;
    int row, col, dir, pos, top;

    if (cube_rolling())
        return 1;
    row = game_cube_pos() / 11;
    col = game_cube_pos() % 11;
    for (dir = 0; dir < 4; dir++) {
        if (found)
            break;
        switch (dir) {
        case 0:
            if (col != 0)
                dx = -1;
            break;
        case 1:
            if (col != 10)
                dx = 1;
            break;
        case 2:
            if (row != 0)
                dy = -1;
            break;
        case 3:
            if (row != 10)
                dy = 1;
            break;
        }
        if (dx == 0 && dy == 0)
            continue;
        pos = (row + dy) * 11 + col + dx;
        top = cube_rolls[game.cube_set].next[dir];
        if (use_roll_table)
            top = cube_rolls[top].top;
        else
            top = cube_colour_set_top(top);
        if (game.squares[pos].kind != SQ_WALL &&
            (game.squares[pos].kind != SQ_SIMPLE || game.squares[pos].colour == top) &&
            (game.squares[pos].kind != SQ_LIFE_FORCE || game.squares[pos].colour == top ||

             (game.in_bonus && random_empty_square(-1) != -1))) {
            found = 1;
            continue;
        }
        dy = dx = 0;

    }
    return found;
}

/* 0x00418e40: 0 for an empty square, 1 when the colour matches, -1 when the cube can't go
 * there */
int square_accepts(int pos, int colour)
{
    if (game.squares[pos].kind == SQ_EMPTY)
        return 0;
    if (game.squares[pos].kind != SQ_WALL && game.squares[pos].colour == colour)
        return 1;
    return -1;
}

/* 0x00418e80: the cube lands on pos: the square's effect, and its points */
int square_land(int pos)
{
    int colour;
    int i;
    int points;
    Square *p;
    int n;

    switch (game.squares[pos].kind) {
    case SQ_EMPTY:
        sound_effect(0, -1);
        return 0;
    case SQ_CUBE:
        break;
    case SQ_SIMPLE:
        sound_effect(2, -1);
        break;
    case SQ_MULTIPLIER:
        sound_effect(3, -1);
        timed_remove(pos);
        break;
    case SQ_GLOBAL:
        sound_effect(4, -1);
        colour = game.squares[pos].colour;
        points = 0;
        for (i = 0, p = game.squares; i < 121; i++, p++)
            if ((p->kind == SQ_SIMPLE || p->kind == SQ_MULTIPLIER || p->kind == SQ_GLOBAL ||
                 p->kind == SQ_TIMER) && p->colour == colour) {
                if (p->kind != SQ_TIMER)
                    points += p->points;
                p->kind = SQ_EMPTY;
                board_square_changed(i);
                timed_remove(pos); /* BUG: pos, not i: the others stay on the list */
            }
        return points;
    case SQ_TIMER:
        sound_effect(5, -1);
        n = game.squares[pos].points;
        if (game.ramp_on && game.ramp_delay <= 0) {
            game.ramp_ms -= n * 1000;
            if (game.ramp_ms < 0)
                game.ramp_ms = 0;
        }
        game.time_left += n;
        if (level_set_get_experience() != EXP_ABUNDANCE)
            game.bonus_countdown += n;
        timed_remove(pos);
        return 0;
    case SQ_LIFE_FORCE:
        sound_effect(6, LIFE_FORCE()->sound);
        game.life_force_left--;
        game.life_force_pos = -1;
        status_show_level(1);
        break;
    }
    return game.squares[pos].points;
}

MATCH_PAD(scale_time, 1)
/* 0x00419040: ms for a wait of t tenths of a second, going down to `fastest` tenths while the
 * level speeds up */
int scale_time(int t, int fastest)
{
    int span, done;

    if (game.ramp_on && game.ramp_delay <= 0) {
        span = game.ramp_time * 10;
        done = game.ramp_ms / 100;
        if (done >= span)
            t = fastest;
        else
            t = (span - done) * (t - fastest) / span + fastest;
    }
    return t * 100;
}

/* 0x004190b0: does the next level go on from this one? */
int next_level_continues(void)
{
    if (!game.in_bonus && game.level < level_count - 1 && levels[game.level + 1].continued)
        return 1;
    return 0;
}

/* 0x00419100: on to the next level (or the Bonus or Challenge Level). continuing: the level goes
 * on from the one before, on the same board. */
void next_level(int continuing)
{
    int mode = level_set_get_experience();
    int i;
    int n;
    int pos;
    Square *sq;

    if (continuing != 1 && game.level != -1 && current_level->bonus_on &&
        ((mode != EXP_ABUNDANCE && game.bonus_countdown > 0) ||
         (mode == EXP_ABUNDANCE && game.level_points / 10 >= game.bonus_countdown))) {
        /* the Bonus or Challenge Level */
        if (!game.in_bonus) {
            for (i = 0, sq = game.squares; i < 121; sq++)
                game.saved_kinds[i++] = sq->kind;
            game.saved_valid = game.in_bonus = 1;
        }
        n = current_level->bonus_level < bonus_level_count ? current_level->bonus_level : 0;
        current_level = &bonus_levels[n];
        srand(current_level->bonus_level);
    } else {
        if (game.saved_valid)
            for (i = 0, sq = game.squares; i < 121; sq++)
                sq->kind = game.saved_kinds[i++];
        game.in_bonus = game.saved_valid = 0;
        do
            game.level++;
        while (game.level < level_count && !continuing && levels[game.level].continued);
        if (game.level == level_count) {
            if (level_set_get_experience() == EXP_LONGEVITY)
                game.level = 0;
            else {
                game_won();
                return;
            }
        }
        current_level = &levels[game.level];
        srand(timeGetTime());
    }

    if (!continuing) {
        if (game.music_mode) {
            game.time_left = current_level->time;
            if (!game.in_bonus)
                for (i = game.level + 1; i < level_count && levels[i].continued; i++)
                    game.time_left += levels[i].time;
        }
        game.level_points = 0;
        game.bonus_countdown = current_level->bonus_needed;
        if (!game.in_bonus || level_set_get_experience() == EXP_LONGEVITY)
            game.levels_played++;
        game.life_force_count = game.life_force_left = current_level->life_force_count;
        for (i = 0; i < game.life_force_count; i++)
            game.life_forces[i] = current_level->life_forces[i];
        if (!game.in_bonus && game.levels_played && current_level->keep_percent) {
            /* keep keep_percent of the Simple Blocks */
            n = 0;
            for (i = 0, sq = game.squares; i < 121; i++, sq++) {
                if (level_wall(current_level, i))
                    sq->kind = SQ_WALL;
                else if (sq->kind == SQ_SIMPLE)
                    n++;
                else
                    sq->kind = SQ_EMPTY;
            }
            n = (100 - current_level->keep_percent) * n / 100;
            while (n) {
                pos = RAND(121);
                /* BUG: as in random_empty_square, square 0 is skipped when this wraps; it
                 * never ends if square 0 is the only Simple Block left */
                sq = &game.squares[pos];
                while (sq->kind != SQ_SIMPLE) {
                    if (pos == 120) {
                        pos = 0;
                        sq = game.squares;
                    }
                    pos++;
                    sq++;
                }
                n--;
                sq->kind = SQ_EMPTY;
            }
        } else {
            for (i = 0; i < 121; i++)
                game.squares[i].kind = level_wall(current_level, i) ? SQ_WALL : SQ_EMPTY;
        }
        board_set_view(current_level->view);
        cube_set_roll_ms(current_level->roll_ms);
        game.life_force_pos = game.cube_pos = -1;
    }

    game.level_time = current_level->time;
    if (mode != EXP_LONGEVITY || game.levels_played == 0) {
        if (current_level->ramp_time) {
            game.ramp_on = 1;
            game.ramp_time = current_level->ramp_time;
            game.ramp_fastest = current_level->ramp_fastest;
            game.ramp_delay = current_level->ramp_delay * 1000;
            game.ramp_ms = 0;

        } else
            game.ramp_on = 0;
    }
    game.square_points = current_level->points;
    n = rand_range(current_level->new_min, current_level->new_max);
    game.new_square_timer = scale_time(n, game.ramp_fastest);
    if (!continuing) {
        memset(game.timed, 0xff, sizeof game.timed);
        game.timed_count = 0;
    }
    if (game.in_bonus)
        game.special_timer[0] = game.life_forces[0].time * 100;
    else if (current_level->multiplier.on) {
        n = rand_range(current_level->multiplier.min, current_level->multiplier.max) +
            current_level->multiplier.delay * 10;
        game.special_timer[0] = scale_time(
            n, current_level->multiplier.min * game.ramp_fastest / current_level->new_min);
    } else
        game.special_timer[0] = 0x7fffffff;
    if (current_level->global.on) {
        n = rand_range(current_level->global.min, current_level->global.max) +
            current_level->global.delay * 10;
        game.special_timer[1] = scale_time(
            n, current_level->global.min * game.ramp_fastest / current_level->new_min);
    } else
        game.special_timer[1] = 0x7fffffff;
    if (current_level->timer.on) {
        n = rand_range(current_level->timer.min, current_level->timer.max) +
            current_level->timer.delay * 10;
        game.special_timer[2] = scale_time(
            n, current_level->timer.min * game.ramp_fastest / current_level->new_min);
    } else
        game.special_timer[2] = 0x7fffffff;

    if (game.music_mode == 1) {
        if (!continuing && (game_levels_played() || game_in_bonus())) {
            window_draw_text(load_string(0x52, 0));
        } else {
            status_show_time(1);
            status_show_level(1);
        }
        sound_play_loop(current_level->loop);
    }
    if (!continuing) {
        status_show_time(1);
        status_show_level(1);
        board_start();
        cube_landed(current_level->start, -1);
        cube_place(game_cube_pos(), game_cube_set());
        timing_start(0);
        game_tick();
        timing_start(0);
    }
}

/* 0x004197a0: Select New Game / Replay Game */
void game_new(void)
{
    int i;
    Level *lv;             /* not used, but taking it out changes the functions after this one */

    game_unsaved = 1;
    game.state = GS_STARTING;
    game_was_saved = 0;
    cube_measure_later();
    game_set_score(0);
    game.level_count = 0;
    game.lost = 0;
    game.level = game.levels_played = -1;
    game.seconds = 0;
    if (level_set_reload() == 1) {
        game.state = GS_IDLE;
        ui_game_not_available();
        return;
    }
    window_start_playing();
#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)
    if (game.music_mode != 1)
        sound_stop();       /* the title's music (game_pause keeps it going) */
#endif
    game_set_started();
    if (level_set_get_experience() != EXP_LONGEVITY)
        for (i = 0; i < level_count; i++)
            if (!levels[i].continued)
                game.level_count++;
    if (game.music_mode == 0)
        game.time_left = (short)((int)cd_play(current_level->cd_track) / 1000);
    next_level(0);
    game.second_timer = 1000;
    palette_cycling_start();
    game.state = GS_PLAYING;
}

/* 0x004198a0: stop the clock and the music; inactive: the window lost the focus (else Pause).
 * A finished game's score goes in the high scores here. */
void game_pause(int inactive)
{
#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)
    /* port: with no game going on (the title, an end screen) its music goes on when the
     * player clicks or taps past it or opens a dialog (the EXE stops it for good); switching
     * to another program still stops it (main_wnd_proc clears app_active first) */
    extern int app_active;
    int keep_loop = app_active && game.state != GS_PLAYING && game.state != GS_PAUSED &&
                    game.state != GS_INACTIVE && game.state != GS_STARTING;
#endif
    if (game.state == GS_PLAYING) {
        game.state = inactive ? GS_INACTIVE : GS_PAUSED;
        game.paused_at = timeGetTime() - game_last_tick;
        if (game.music_mode == 0)
            game.cd_pos = cd_stop();
        timing_stop();
    }
#if !defined(MATCHING) && !defined(ENDORFUN_ORIGINAL)
    if (!keep_loop)
#endif
    sound_stop();
    cd_stop_now();
    title_countdown = 0;
    if (game_over_pending) {
        game_over_pending = 0;
        if (level_set_get_experience() == EXP_ABUNDANCE)
            scores_add(game.score, game.levels_played);
        else
            scores_add(game.seconds, game.levels_played);
    }
}

/* 0x00419940 */
void game_resume(int inactive)
{
    if ((!inactive && game.state == GS_PAUSED) || (inactive && game.state == GS_INACTIVE)) {
        if (game.music_mode == 0)
            cd_resume(current_level->cd_track, game.cd_pos);
        else if (game.music_mode == 1)
            sound_play_loop(current_level->loop);
        timing_start(game.paused_at);
        game_unsaved = 1;
        game.state = GS_PLAYING;
    }
}

/* 0x004199d0: offer to save the game before it is lost */
void game_save_alert(void)
{
    if (save_game_alert && game_unsaved &&
        (game.state == GS_PLAYING || game.state == GS_INACTIVE || game.state == GS_PAUSED))
        ui_ask_save();
}

/* 0x00419a10: File/Save (only while paused) */
void game_save(void)
{
    if (game.state != GS_PAUSED)
        return;
    strcpy(game.title, level_set_get_title());
    cube_get_frames(&game.frame_a, &game.frame_b);
    if (files_save_game() == 0) {
        game_was_saved = 1;
        game_unsaved = 0;
    }
}

/* 0x00419a80: File/Open */
void game_load(void)
{
    game_save_alert();
    if (game.state == GS_PLAYING)
        game_stop();
    if (files_load_game() == 1)
        return;
    game_was_saved = 1;
    game_unsaved = 0;
    games_select(game.title);
    if (level_set_reload() == 1) {
        game.state = GS_IDLE;
        return;
    }
    current_level = (game.in_bonus ? bonus_levels : levels) + game.level;
    board_set_view(current_level->view);
    cube_set_roll_ms(current_level->roll_ms);
    game.state = GS_STARTING;
    window_start_playing();
    board_clear();
    if (game_levels_played() == 0 && game_in_bonus() == 0)
        window_draw_text(load_string(0x53, 0));
    else
        window_draw_text(load_string(0x52, 0));
    board_start();
    cube_place(game_cube_pos(), game_cube_set());
    cube_set_frames(game.frame_a, game.frame_b);
    game.state = GS_PAUSED;
    game_resume(0);
    timing_start(0);
    game_tick();
    timing_start(game.paused_at);
}

/* 0x00419be0 */
int game_get_unsaved(void)
{
    return game_unsaved;
}

/* 0x00419bf0 */
int game_get_was_saved(void)
{
    return game_was_saved;
}

/* 0x00419c00 */
void game_set_started(void)
{
    game_started_once = 1;
}

/* 0x00419c10 */
int game_get_started(void)
{
    return game_started_once;
}

/* 0x00419c20 */
void game_stop(void)
{
    game.state = GS_IDLE;
    timing_stop();
    game_wait(2000);
    cd_stop_now();
    score_hide();
}

/* 0x00419c50: the last level is done */
void game_won(void)
{
    const char *loop;

    status_show_level(1);
    game_stop();
    board_clear();
    window_draw_text(messages_win());
    loop = level_set_get_win_loop();
    if (memcmp(loop, "nosound.wav", 12) != 0) {
        cd_stop_now();
        sound_play_loop(loop);
    }
    board_show_win_picture();
    title_timer_start(5000);
    game_over_pending = 1;
}

/* 0x00419cc0: out of time or moves: the empty squares fill up, one every 20 ms */
void game_lost(void)
{
    const char *loop;
    DWORD until;
    Square *sq;
    int i;

    timing_stop();
    sound_effect(7, -1);
    for (i = 0, sq = game.squares; sq < game.squares + 121; sq++, i++) {
        if (sq->kind != SQ_EMPTY)
            continue;
        until = timeGetTime() + 20;
        if (game.in_bonus)
            sq->kind = SQ_WALL;
        else
            add_simple_block(i, -1);
        board_square_changed(i);
        while (timeGetTime() < until)
            game_tick();
    }
    game_stop();
    game.lost = 1;
    board_clear();
    window_draw_text(messages_lose());
    loop = level_set_get_lose_loop();
    if (memcmp(loop, "nosound.wav", 12) != 0) {
        cd_stop_now();
        sound_play_loop(loop);
    }
    board_show_lose_picture();
    title_timer_start(5000);
    if (level_set_get_experience() == EXP_QUICKENING)
        game.seconds = 7200; /* Quickening: a lost game counts as two hours */
    game_over_pending = 1;
}

/* 0x00419db0 */
int game_get_score(void)
{
    return game.score;
}

/* 0x00419dc0: only Abundance games keep a score */
void game_set_score(int score)
{
    if (level_set_get_experience() == EXP_ABUNDANCE) {
        game.score = score;
        status_show_time(1);
    }
}

/* 0x00419de0 */
int game_levels_played(void)
{
    return game.levels_played;
}

/* 0x00419df0 */
int game_life_force_left(void)
{
    return game.life_force_left;
}

/* 0x00419e00 */
int game_playing(void)
{
    return game.state == GS_PLAYING;
}

/* 0x00419e20 */
int game_paused(void)
{
    return game.state == GS_PAUSED;
}

/* 0x00419e40 */
int game_running(void)
{
    if (game.state == GS_STARTING || game.state == GS_PLAYING)
        return 1;
    return 0;
}

/* 0x00419e60 */
int game_in_bonus(void)
{
    return game.in_bonus;
}

/* 0x00419e70 */
int game_get_lost(void)
{
    return game.lost;
}

/* 0x00419e80 */
int game_get_seconds(void)
{
    return game.seconds;
}

/* 0x00419e90 */
int game_get_time_left(void)
{
    return game.time_left;
}

/* 0x00419ea0: the same as game_in_bonus */
int game_in_bonus_2(void)
{
    return game.in_bonus;
}

/* 0x00419eb0: are the points enough for the Bonus Level? (Abundance) */
int game_bonus_reached(void)
{
    if (level_set_get_experience() == EXP_ABUNDANCE && !game.in_bonus && current_level->bonus_on &&
        (game.life_forces[game.life_force_count - 1].points + game.level_points) / 10 >=
            game.bonus_countdown)
        return 1;
    return 0;
}

/* 0x00419f10: is there a Bonus or Challenge Level to play for? */
int game_bonus_possible(void)
{
    if (level_set_get_experience() == EXP_ABUNDANCE)
        return current_level->bonus_on;
    if (current_level->bonus_on && game.bonus_countdown > 0)
        return 1;
    return 0;
}

/* 0x00419f40 */
int game_square_colour(int pos)
{
    return game.squares[pos].colour;
}

/* 0x00419f50: which picture a Bonus Block shows */
int game_square_frame(int kind, int pos)
{
    Square *sq = &game.squares[pos];
    int n = 0;

    if (kind == SQ_MULTIPLIER)
        n = sq->count - 2;
    else if (kind == SQ_TIMER)
        n = (sq->points - 10) / 5;
    return n * 2 + square_frame_base;
}

/* 0x00419fa0 */
int game_life_force_pos(void)
{
    return game.life_force_pos;
}

/* 0x00419fb0 */
int game_cube_pos(void)
{
    return game.cube_pos;
}

/* 0x00419fc0 */
int game_cube_top(void)
{
    return game.cube_top;
}

/* 0x00419fd0 .. 0x0041a000 */
void game_set_ui_a(int v) { game.ui[0] = (short)v; }    /* 0x00419fd0 */
int game_get_ui_a(void) { return game.ui[0]; }          /* 0x00419fe0 */
void game_set_ui_b(int v) { game.ui[1] = (short)v; }    /* 0x00419ff0 */
int game_get_ui_b(void) { return game.ui[1]; }          /* 0x0041a000 */

/* 0x0041a010 */
int game_square_kind(int pos)
{
    return game.squares[pos].kind;
}

/* 0x0041a020: once a second */
void game_second(void)
{
    int left;

    game.seconds++;
    if (game.music_mode == 0 && (left = cd_seconds_left()) >= 0)
        game.time_left = (short)left;
    else
        game.time_left--;
    if (level_set_get_experience() != EXP_ABUNDANCE)
        game.bonus_countdown--;
    status_show_time(1);
    game.level_time--;
    if (game.time_left == 0 || !can_move()) {
        game_lost();
        return;
    }
    if (game.level_time == 0 && next_level_continues())
        next_level(1);
}

/* 0x0041a0b0 */
void game_set_ui_c(int v) { game.ui[2] = (short)v; }

/* 0x0041a0c0 */
int game_get_ui_c(void) { return game.ui[2]; }

/* 0x0041a0d0 */
int game_cube_set(void)
{
    return game.cube_set;
}

/* 0x0041a0e0: a new Simple Block; in a Bonus or Challenge Level, a wall on the first empty
 * square */
void add_new_square(void)
{
    int i, pos;
    Square *sq;

    if (game.in_bonus) {
        for (i = 0, sq = game.squares; sq < game.squares + 121; sq++, i++)
            if (sq->kind == SQ_EMPTY) {
                game.squares[i].kind = SQ_WALL;
                board_square_changed(i);
                break;
            }
        pos = i == 121 ? -1 : i;
    } else
        pos = add_simple_block(-1, -1);
    if (pos != -1)
        board_square_changed(pos);
    pos = rand_range(current_level->new_min, current_level->new_max);
    game.new_square_timer += scale_time(pos, game.ramp_fastest);
}

/* 0x0041a170 */
void add_multiplier(void)
{
    int i, pos, t;

    for (i = 0; i < 120 && game.timed[i] != -1; i++)
        ;
    if (i == 120)
        return;
    pos = add_multiplier_block(
        -1, -1,
        rand_range(current_level->multiplier.life_min, current_level->multiplier.life_max));
    if (pos != -1) {
        game.timed[i] = (short)pos;
        game.timed_count++;
        board_square_changed(pos);
    }
    t = rand_range(current_level->multiplier.min, current_level->multiplier.max);
    game.special_timer[0] +=
        scale_time(t, current_level->multiplier.min * game.ramp_fastest / current_level->new_min);
}

/* 0x0041a220 */
void add_global(void)
{
    int i, pos, t;

    for (i = 0; i < 120 && game.timed[i] != -1; i++)
        ;
    if (i == 120)
        return;
    pos = add_global_block(
        -1, -1, rand_range(current_level->global.life_min, current_level->global.life_max));
    if (pos != -1) {
        game.timed[i] = (short)pos;
        game.timed_count++;
        board_square_changed(pos);
    }
    t = rand_range(current_level->global.min, current_level->global.max);
    game.special_timer[1] +=
        scale_time(t, current_level->global.min * game.ramp_fastest / current_level->new_min);
}

/* 0x0041a2d0 */
void add_timer(void)
{
    int i, pos, t;

    for (i = 0; i < 120 && game.timed[i] != -1; i++)
        ;
    if (i == 120)
        return;
    pos = add_timer_block(
        -1, -1, rand_range(current_level->timer.life_min, current_level->timer.life_max));
    if (pos != -1) {
        game.timed[i] = (short)pos;
        game.timed_count++;
        board_square_changed(pos);
    }
    t = rand_range(current_level->timer.min, current_level->timer.max);
    game.special_timer[2] +=
        scale_time(t, current_level->timer.min * game.ramp_fastest / current_level->new_min);
}

/* 0x0041a380 */
void title_timer_start(int ms)
{
    game_last_tick = timeGetTime();
    title_countdown = ms;
}

/* 0x0041a3a0: wait, the game going on */
void game_wait(int ms)
{
    DWORD until = timeGetTime() + ms;

    while (timeGetTime() < until)
        game_tick();
}

/* 0x0041a3d0: start the clock, `elapsed` ms into a tick */
void timing_start(int elapsed)
{
    game_timing = 1;
    game_last_tick = timeGetTime() - elapsed;
}

/* 0x0041a3f0 */
void timing_stop(void)
{
    game_timing = 0;
}

/* 0x0041a400: the game's tick, called as often as possible */
void game_tick(void)
{
    DWORD now = timeGetTime();
    int ms = now - game_last_tick;
    int n, colour;
    short *p;
    int pos;

    game_last_tick = now;
    if (title_countdown > 0) {
        title_countdown -= ms;
        if (title_countdown <= 0)
            overcoat_show_continue();
    }
    if (!game_timing) {
        board_palette_tick(ms);
        return;
    }
    cube_measure_speed();
    board_tick(ms);
    game.new_square_timer -= ms;
    game.special_timer[0] -= ms;
    game.special_timer[1] -= ms;
    game.special_timer[2] -= ms;
    if (game.ramp_on) {
        if (game.ramp_delay > 0)
            game.ramp_delay -= ms;
        else
            game.ramp_ms += ms;
    }
    n = game.timed_count;
    for (p = game.timed; n && p < game.timed + 120; p++) {
        pos = *p;
        if (pos == -1)
            continue;
        game.squares[pos].time -= ms;
        if (game.squares[pos].time <= 0) {
            game.squares[pos].kind = SQ_EMPTY;
            board_square_changed(pos);
            *p = -1;
            game.timed_count--;
        }
        n--;
    }
    input_repeat_ms -= ms;
    if (!cube_rolling()) {
        if (game.new_square_timer <= 0)
            add_new_square();
        if (!game.in_bonus) {
            if (game.special_timer[0] <= 0)
                add_multiplier();
            if (game.special_timer[1] <= 0)
                add_global();
            if (game.special_timer[2] <= 0)
                add_timer();
        } else if (game.special_timer[0] <= 0) {
            /* the Life Force moves on */
            colour = -1;
            if (game.life_force_pos != -1) {
                colour = game.squares[game.life_force_pos].colour;
                game.squares[game.life_force_pos].kind = SQ_EMPTY;
                board_square_changed(game.life_force_pos);
                life_force_choose_next();
                game.life_force_pos = -1;
            }
            life_force_place(colour);
            board_square_changed(game.life_force_pos);
            game.special_timer[0] = LIFE_FORCE()->time * 100;
        }
        if (window_input_tick(input_repeat_ms <= 0))
            input_repeat_ms = 100;
    }
    game.second_timer -= ms;
    if (game.second_timer <= 0) {
        game_second();
        game.second_timer += 1000;
    }
}

/* 0x0041a630 .. 0x0041a690: for files.c */
int game_state_size(void) { return sizeof(GameState); }      /* 0x0041a630 */
GameState *game_state(void) { return &game; }                /* 0x0041a640 */
int level_size(void) { return sizeof(Level); }               /* 0x0041a650 */
Level *levels_buffer(int size) { return levels; }            /* 0x0041a660 size unused */
void set_level_count(int n) { level_count = n; }             /* 0x0041a670 */
Level *bonus_levels_buffer(int size) { return bonus_levels; } /* 0x0041a680 */
void set_bonus_level_count(int n) { bonus_level_count = n; } /* 0x0041a690 */

/* 0x0041a6a0: the level a run of continued levels starts with */
Level *level_first(void)
{
    Level *lv = current_level;

    while (lv->continued)
        lv--;
    return lv;
}

/* 0x0041a6c0 */
const char *level_background(void)
{
    return level_first()->background;
}

/* 0x0041a6d0 */
const char *level_palette(void)
{
    return level_first()->palette;
}

/* 0x0041a6e0 */
const char *level_texture(void)
{
    return current_level->texture;
}

/* a byte of Level.walls: two squares, the even one in the high four bits */
typedef struct WallPair {
    unsigned char odd : 4;
    unsigned char even : 4;
} WallPair;

/* 0x0041a6f0: square i's wall nibble (high nibble for even squares) */
int level_wall(Level *lv, int i)
{
    char *b = (char *)&lv->walls[i / 2];

    if (i & 1)
        return *b & 0xf;
    return *b >> 4 & 0xf;
}

/* 0x0041a720 */
void level_set_wall(Level *lv, int i, int v)
{
    WallPair *b = (WallPair *)&lv->walls[i / 2];

    if (i & 1)
        b->odd = v;
    else
        b->even = v;
}

/* 0x0041a770 */
int scores_count(void)
{
    return high_scores.count;
}

/* 0x0041a780 */
int scores_new_index(void)
{
    return new_score_index;
}

/* 0x0041a790 */
char *scores_name(int i)
{
    return high_scores.entry[i].name;
}

/* 0x0041a7b0 */
int scores_value(int i)
{
    return high_scores.entry[i].value;
}

/* 0x0041a7d0 */
int scores_levels(int i)
{
    return high_scores.entry[i].levels;
}

/* 0x0041a7f0 */
int scores_get_record(void)
{
    return record_scores;
}

/* 0x0041a800 */
void scores_toggle_record(void)
{
    record_scores = 1 - record_scores;
}

/* 0x0041a820: the name for the new score */
void scores_set_name(const char *name)
{
    strcpy(high_scores.entry[new_score_index].name, name);
}

/* 0x0041a860 */
void scores_clear(void)
{
    high_scores.count = 0;
    high_scores.entry[0].value = 0;
    scores_saved = 0;
}

MATCH_PAD(scores_add, 3)
/* 0x0041a880: put a finished game in the High Scores or Best Times: more points (Abundance),
 * more seconds (Longevity) or fewer seconds (Quickening) first, then more levels. Asks for the
 * name. */
void scores_add(int value, int levels_played)
{
    HighScore held, t;
    int i;
    HighScore *e;
    int holding, at;

    if (!value || !record_scores)
        return;
    if (high_scores.count < 10) {
        high_scores.entry[high_scores.count].value = 0;
        high_scores.count++;
    }
    i = 0;
    e = high_scores.entry;
    at = -1;
    holding = 0;
    for (; i == 0 || i < high_scores.count; i++, e++) {
        if (!holding) {
            if ((level_set_get_experience() &&
                 (value > e->value || (value == e->value && e->levels < levels_played))) ||
                (!level_set_get_experience() && (e->value == 0 || value < e->value)) ||
                (value == 7200 && e->levels < levels_played)) {
                holding = 1;
                at = i;
                held = *e;
                e->value = value;
                e->levels = (short)levels_played;
            }
        } else {
            /* the rest move down one */
            t = *e;
            *e = held;
            held = t;
        }
    }
    if (at != -1) {
        scores_saved = 0;
        new_score_index = at;
        scores_show(level_set_get_experience());
        new_score_index = -1;
    }
}

/* 0x0041a9f0 */
int scores_size(void)
{
    return sizeof(HighScores);
}

/* 0x0041aa00: the high-score table, for reading or writing whole (its callers push no
 * argument) */
HighScores *scores_buffer(void)
{
    return &high_scores;
}

/* 0x0041aa10 */
int scores_get_saved(void)
{
    return scores_saved;
}

/* 0x0041aa20 */
void scores_set_saved(void)
{
    scores_saved = 1;
}

/* 0x0041aa30 .. 0x0041aa60 */
int game_get_show_status(void) { return show_game_status; }  /* 0x0041aa30 */
void game_set_show_status(int v) { show_game_status = v; }   /* 0x0041aa40 */
int game_get_save_alert(void) { return save_game_alert; }    /* 0x0041aa50 */
void game_set_save_alert(int v) { save_game_alert = v; }     /* 0x0041aa60 */

/* 0x0041aa70: the level's message, or a random losing one */
const char *level_message(void)
{
    char *m = levels[game.level].message;

    if (*m == 0)
        return messages_lose();
    return m;
}

/* 0x0041aaa0 */
int level_solid(void)
{
    if (current_level)
        return current_level->solid;
    return 0;
}

/* 0x0041aac0 */
int game_level_count(void)
{
    return game.level_count;
}

MATCH_PAD(levels_from_v5, 3)
/* 0x0041aad0: .ELV version 5 to 6: the records were 0x281 bytes with 12-byte life_forces. Done from
 * the last level to the first. */
void levels_from_v5(void)
{
    Level *lv = &levels[level_count - 1];
    BYTE *old = (BYTE *)levels + level_count * 0x281 - 0x281;
    BYTE *src;
    LifeForce st; /* only points, pos and sound are set: distance and time keep what was there */
    int i, k;
    LifeForce *dst;

    for (i = 0; i < level_count; i++) {
        /* BUG: 0x281 bytes go into a 0x1cf-byte record, over the start of the next level,
         * which is already done */
        memmove(lv, old, 0x281);
        src = (BYTE *)lv + 0xdf + lv->life_force_count * 12 - 12;
        dst = &lv->life_forces[lv->life_force_count - 1];
        for (k = 0; k < lv->life_force_count; ) {
            st.points = (short)*(int *)src;
            st.pos = (short)*(int *)(src + 4);
            k++;
            st.sound = (char)src[8];
            src -= 12;
            *dst-- = st;
        }
        lv--;
        old -= 0x281;
    }
}

MATCH_PAD(levels_from_v6, 1)
/* 0x0041abc0: version 6 to 7: the records were 0x1c9 bytes, without the speeding up
 * (ramp_delay, ramp_time, ramp_fastest); the delays were in tenths */
void levels_from_v6(void)
{
    Level *lv = &levels[level_count - 1];
    int i;
    BYTE *old = (BYTE *)levels + level_count * 0x1c9 - 0x1c9;

    for (i = 0; i < level_count; i++) {
        memmove((BYTE *)lv + 0x16, old + 0x10, 0x1b9);
        memmove(lv, old, 0x10);
        old -= 0x1c9;
        lv->multiplier.delay /= 10;
        lv->timer.delay /= 10;
        lv->global.delay /= 10;
        lv->ramp_delay = 0;
        lv->ramp_time = 0;
        lv->ramp_fastest = 0;
        lv--;
    }
    lv = &bonus_levels[bonus_level_count - 1];
    old = (BYTE *)bonus_levels + bonus_level_count * 0x1c9 - 0x1c9;
    for (i = 0; i < bonus_level_count; i++) {
        memmove((BYTE *)lv + 0x16, old + 0x10, 0x1b9);
        memmove(lv, old, 0x10);
        old -= 0x1c9;
        /* a new wall every `time` seconds; the ramp fields keep what was there */
        lv->new_min = lv->new_max = lv->time * 10;
        lv--;
    }
}

MATCH_PAD(levels_from_v7, 9)
/* 0x0041ad50: version 7 to 8: points were a hundred times bigger */
void levels_from_v7(void)
{
    int k;
    int i;
    Level *lv;
    LifeForce *lf;

    for (i = 0, lv = levels; i < level_count; i++, lv++) {
        lv->points /= 100;
        lf = lv->life_forces;
        for (k = 0; k < lv->life_force_count; k++, lf++)
            lf->points /= 100;
    }
    for (k = 0, lv = bonus_levels; k < bonus_level_count; k++, lv++) {
        for (i = 0, lf = lv->life_forces; i < lv->life_force_count; i++, lf++)
            lf->points /= 100;
    }
}
