/* files.c: paths, level sets, options, saved games, high scores (0x0040ef40-0x00411350, one
 * object).
 *
 * Files are found from the directory of the program. On a CD whose file system mangled the
 * names ('!' and '-' are not ISO 9660 characters), path_join turns '!' into 'X' and '-' into
 * '_' in file names. The options are in Endorfun.ini in the Windows directory; the board
 * views in ENDORFUN.BVW. File formats: docs/FORMATS.md.
 */
#include "endorfun.h"

/* remove() takes the game's Windows path (W:\...). The port maps it to a host path first, as
 * its file functions do (src/sys/w32_kernel.c); the matching build calls remove() as the EXE
 * did. */
#ifdef MATCHING
#define files_remove(path) remove(path)
#else
const char *w32_path(const char *win, int for_write);
#define files_remove(path) remove(w32_path((path), 1))
#endif

/* 0x0042c5d0 */ char level_set_path[MAX_PATH];
/* 0x0042cc80 */ char home_dir[MAX_PATH];       /* the program's directory */
/* 0x0042c6d8 */ int names_mangled;            /* the CD has X102RHYT.WAV, not !102RHYT.WAV */
/* 0x0042c6e0 */ char save_name[MAX_PATH];     /* the saved game's file */
/* 0x0042c7e4 */ int save_as;
/* 0x0042c7f0 */ char win_picture_name[20];
/* 0x0042c80c */ short win_message_count;
/* 0x0042c6d4 */ short lose_message_count; /* declared after win_message_count: messages_load
                                           * adds the two in this order */
/* 0x0042c810 */ short *message_offsets;       /* lose messages, then win messages */
/* 0x0042c820 */ char install_dir[MAX_PATH];
/* 0x0042c924 */ char *messages;               /* ENDOISMS.TXT */
/* 0x0042c928 */ char (*win_pictures)[13];     /* the names in ART\WIN */
/* 0x0042cc70 */ GameEntry *current_game;      /* also the list's tail while it is made */
/* 0x0042c92c */ GameEntry *remembered_game;
/* 0x0042c930 */ LevelSetInfo level_set_info;   /* the LVTL chunk */
/* 0x0042cb50 */ char path_buffer[MAX_PATH];    /* path_join's result, and the INI's path */
/* 0x0042cc74 */ short *win_message_offsets;
/* 0x0042cc78 */ int save_dialog_used;
/* 0x0042cd84 */ GameEntry *games;             /* the level sets in ELVRL */
/* 0x0042cd88 */ int win_picture_count;

/* 0x0040ef40 */
void files_init(void)
{
    char *p;
    DWORD n;

    home_dir[0] = 0;
    n = GetModuleFileName(main_hinstance, home_dir, MAX_PATH);
    if (n == MAX_PATH)
        n--;
    p = home_dir + n;
    while (p > home_dir) {
        if (*p == '\\') {
            *p = 0;
            break;
        }
        p--;
    }

    if (p == home_dir) {
        p = strchr(home_dir, ':');
        if (p)
            p[1] = 0;
    }
    names_mangled = GetFileAttributes(path_join("\\rloops", "!102RHYT.WAV")) == (DWORD)-1;
}

/* 0x0040efd0: home_dir + dir + '\' + name in a static buffer */
char *path_join(const char *dir, const char *name)
{
    short n;
    char *p;

    strcpy(path_buffer, home_dir);
    strcat(path_buffer, dir);
    if (path_buffer[strlen(path_buffer) - 1] != '\\')
        strcat(path_buffer, "\\");
    n = (short)strlen(path_buffer);
    strcat(path_buffer, name);
    if (names_mangled) {
        for (p = path_buffer + n; *p; p++) {
            if (*p == '-')
                *p = '_';
            else if (*p == '!')
                *p = 'X';
        }
    }
    return path_buffer;
}

/* 0x0040f0e0: File/Open level set. 1 when one was loaded. */
int files_choose_level_set(HWND owner, UINT msg, WPARAM wparam, LPARAM lparam)
{
    OPENFILENAME ofn;
    char filter[256];
    char file[MAX_PATH];
    int i, n;

    zero_memory(&ofn, sizeof(ofn));
    lstrcpy(filter, "Level Set Files (*.ELV)|*.ELV|");
    for (i = 0; filter[i]; i++)
        if (filter[i] == '|')
            filter[i] = 0;
    file[0] = 0;
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.hInstance = main_hinstance;
    ofn.lpstrFilter = filter;
    ofn.lpstrCustomFilter = NULL;
    ofn.nMaxCustFilter = 0;
    ofn.nFilterIndex = 0;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = NULL;
    ofn.Flags = OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    ofn.nFileOffset = 0;
    ofn.nFileExtension = 0;
    ofn.lpstrDefExt = NULL;
    ofn.lCustData = 0;
    ofn.lpfnHook = NULL;
    ofn.lpTemplateName = NULL;
    if (!GetOpenFileName(&ofn))

        return 0;
    if (strchr(file, '.') == NULL) {
        strcat(file, ".ELV");
    } else {
        n = strlen(file);
        if (memcmp(file + n - 4, ".ELV", 5) != 0) {
            files_error(owner, load_string(59, 0), file); /* "not a level set" */
            return 0;
        }
    }
    if (files_load_level_set(file) == 1) {
        files_error(owner, load_string(60, 0), file);     /* "cannot read" */
        return 0;
    }
    return 1;
}

/* 0x0040f2a0 */
int files_true(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return 1;
}

/* 0x0040f2b0 */
void files_error(HWND owner, const char *fmt, const char *arg)
{
    char text[100];

    wsprintf(text, fmt, arg);
    MessageBox(owner, text, NULL, MB_ICONEXCLAMATION);
}

/* 0x0040f2f0: load a level set (.ELV). 0, or 1 on error. Older versions (5-7) are brought
 * up to date. */
int files_load_level_set(const char *name)
{
    HFILE f;
    ElvHeader hdr;
    ElvChunk ck;
    int err = 0;
    unsigned size;

    if ((f = _lopen(name, OF_READ)) < 0)
        return 1;
    if (_lread(f, &hdr, 8) != 8 || _lread(f, &ck, 6) != 6 || strncmp(hdr.id, "ELVD", 4) != 0 ||
        hdr.version < 5)
        err = 1; /* and it goes on reading */
    level_set_set_win_picture("ef_win.lbm");
    level_set_set_lose_picture("ef_nowin.lbm");
    level_set_set_win_loop("!93RHYT.WAV");
    level_set_set_lose_loop("!200RHYT.WAV");
    level_set_set_texture("texture.lbm");
    level_set_set_experience(0);
    if (strncmp(ck.id, "LVTL", 4) == 0) {
        size = ck.size;
        if ((unsigned)_lread(f, &level_set_info, size) == size)
            _lread(f, &ck, 6);
    }
    /* BUG: the LVDS ID is only checked after an error; a good file's next chunk is taken as
     * the levels whatever it is. */
    if (err == 1 && strncmp(ck.id, "LVDS", 4) != 0)
        goto bad;
    if ((unsigned)(level_size() * 140) < ck.size)
        goto bad;
    size = ck.size;
    if ((unsigned)_lread(f, levels_buffer(size), size) != size)
        goto bad;
    set_level_count(hdr.levels);
    err = 0;
    level_set_set_path(name);
    goto bonus;
bad:
    err = 1;
bonus:
    if (!err && _lread(f, &ck, 6) == 6 && strncmp(ck.id, "LVBN", 4) == 0 &&
        (unsigned)(level_size() * 140) >= ck.size) {
        size = ck.size;
        if ((unsigned)_lread(f, bonus_levels_buffer(size), size) == size)
            set_bonus_level_count(hdr.bonus_levels);
    }
    _lclose(f);
    if (!err && hdr.version < 8) {
        if (hdr.version == 5) {
            levels_from_v5();
            hdr.version = 6;
        }
        if (hdr.version == 6) {
            levels_from_v6();
            hdr.version = 7;
        }
        if (hdr.version == 7)
            levels_from_v7();
    }
    return err;
}

/* 0x0040f530: read a level set's title (for the list of games); the file name without its
 * extension when it has none */
void files_read_level_title(const char *name, const char *dir)
{
    HFILE f;
    ElvHeader hdr;
    ElvChunk ck;

    strcpy(level_set_info.title, name);
    *strchr(level_set_info.title, '.') = 0;
    level_set_info.experience = 0;
    level_set_info.difficulty = 0;
    level_set_info.description[0] = 0;
    f = _lopen(path_join(dir, name), OF_READ);
    if (f < 0)
        return;
    if (_lread(f, &hdr, 8) == 8 && _lread(f, &ck, 6) == 6 && strncmp(hdr.id, "ELVD", 4) == 0 &&
        hdr.version >= 5 && strncmp(ck.id, "LVTL", 4) == 0)
        _lread(f, &level_set_info, ck.size);
    _lclose(f);
}

/* 0x0040f620: the level set's path relative to the program's directory */
const char *level_set_relative_path(void)
{
    const char *p = level_set_path;
    const char *h = home_dir;

    while (*h == *p) {
        p++;
        h++;
    }
    if (*p == '\\')
        p++;
    return p;
}

/* 0x0040f650 */
void level_set_set_path(const char *path)
{
#ifdef MATCHING
    strcpy(level_set_path, path);
#else
    /* path can be level_set_path itself, which strcpy does not allow */
    memmove(level_set_path, path, strlen(path) + 1);
#endif
}

/* 0x0040f680 */
char *level_set_get_title(void)
{
    return level_set_info.title;
}

/* 0x0040f690 */
void level_set_set_title(const char *s)
{
    strcpy(level_set_info.title, s);
}

/* 0x0040f6c0 */
char *level_set_get_description(void)
{
    return level_set_info.description;
}

/* 0x0040f6d0 */
void level_set_set_description(const char *s)
{
    strcpy(level_set_info.description, s);
}

/* 0x0040f700 */
char *level_set_get_win_picture(void)
{
    return level_set_info.win_picture;
}

/* 0x0040f710 */
char *level_set_get_lose_picture(void)
{
    return level_set_info.lose_picture;
}

/* 0x0040f720 */
char *level_set_get_win_loop(void)
{
    return level_set_info.win_loop;
}

/* 0x0040f730 */
char *level_set_get_lose_loop(void)
{
    return level_set_info.lose_loop;
}

/* 0x0040f740 */
char *level_set_get_texture(void)
{
    return level_set_info.texture;
}

/* 0x0040f750 */
void level_set_set_win_picture(const char *s)
{
    strcpy(level_set_info.win_picture, s);
}

/* 0x0040f780 */
void level_set_set_lose_picture(const char *s)
{
    strcpy(level_set_info.lose_picture, s);
}

/* 0x0040f7b0 */
void level_set_set_win_loop(const char *s)
{
    strcpy(level_set_info.win_loop, s);
}

/* 0x0040f7e0 */
void level_set_set_lose_loop(const char *s)
{
    strcpy(level_set_info.lose_loop, s);
}

/* 0x0040f810 */
void level_set_set_texture(const char *s)
{
    strcpy(level_set_info.texture, s);
}

/* 0x0040f840 */
int level_set_get_experience(void)
{
    return level_set_info.experience;
}

/* 0x0040f850 */
int level_set_get_difficulty(void)
{
    return level_set_info.difficulty;
}

/* 0x0040f860 */
void level_set_set_experience(int v)
{
    level_set_info.experience = (char)v;
}

/* 0x0040f870 */
void level_set_set_difficulty(int v)
{
    level_set_info.difficulty = (char)v;
}

/* 0x0040f880 */
int level_set_reload(void)
{
    return files_load_level_set(level_set_path);
}

/* 0x0040f890: the Windows directory + "\Endorfun.ini" */
void files_ini_path(char *buf)
{
    GetWindowsDirectory(buf, MAX_PATH);
    if (buf[strlen(buf) - 1] != '\\')
        strcat(buf, "\\");
    strcat(buf, "Endorfun.ini");
}

/* 0x0040f900: save the options */
int files_save_options(void)
{
    char s[12];

    files_ini_path(path_buffer);
    _itoa(game_get_show_status(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Show Game Status", s, path_buffer);
    _itoa(game_get_save_alert(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Save Game Alert", s, path_buffer);
    _itoa(sound_get_mode(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Sound Status", s, path_buffer);
    _itoa(palette_cycling_enabled(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Color Animation", s, path_buffer);
    _itoa(cube_get_textured(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Textured Cube", s, path_buffer);
    _itoa(scores_get_record(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Record Winning Times", s, path_buffer);
    _itoa(window_get_mouse_sensitivity(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Mouse Sensitivity", s, path_buffer);
    _itoa(play_mode_get(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Play Mode Showing", s, path_buffer);
    _itoa(quick_buttons_get(), s, 10);
    WritePrivateProfileString("Endorfun Options", "Quick Play Buttons", s, path_buffer);
    _itoa(keymap_get(0), s, 10);
    WritePrivateProfileString("Endorfun Options", "Cube Left", s, path_buffer);
    _itoa(keymap_get(1), s, 10);
    WritePrivateProfileString("Endorfun Options", "Cube Right", s, path_buffer);
    _itoa(keymap_get(3), s, 10);
    WritePrivateProfileString("Endorfun Options", "Cube Down", s, path_buffer);
    _itoa(keymap_get(2), s, 10);
    WritePrivateProfileString("Endorfun Options", "Cube Up", s, path_buffer);
    if (current_game) {
        if (current_game->title[0] == ' ')
            current_game->title[0] = '_';
        WritePrivateProfileString("Endorfun Options", "Last Game Played", current_game->title,
                                  path_buffer);
    }
    return 0;
}

/* 0x0040fba0: load the options, then the board views from ENDORFUN.BVW. 1 when that file is
 * missing or bad. */
int files_load_options(void)
{
#ifdef MATCHING
    char ini[256];
#else
    char ini[MAX_PATH];
#endif
    char flags[20];
    BvwChunk hdr;
    BvwChunk ck;
    short ani;
    HFILE f;
    int err = 0;
    unsigned size;

    files_ini_path(ini);
    if ((int)GetPrivateProfileInt("Endorfun Options", "Record Winning Times", 1, ini) !=
        scores_get_record())
        scores_toggle_record();
    game_set_show_status(GetPrivateProfileInt("Endorfun Options", "Show Game Status", 1, ini));
    game_set_save_alert(GetPrivateProfileInt("Endorfun Options", "Save Game Alert", 1, ini));
    sound_set_mode(GetPrivateProfileInt("Endorfun Options", "Sound Status", 0, ini));
    palette_cycling_enable(GetPrivateProfileInt("Endorfun Options", "Color Animation", 1, ini));
    cube_set_textured(GetPrivateProfileInt("Endorfun Options", "Textured Cube", 1, ini));
    window_set_mouse_sensitivity(
        GetPrivateProfileInt("Endorfun Options", "Mouse Sensitivity", 10, ini));
    play_mode_set(GetPrivateProfileInt("Endorfun Options", "Play Mode Showing", 0, ini));
    quick_buttons_set(GetPrivateProfileInt("Endorfun Options", "Quick Play Buttons", 1, ini));
    keymap_set(0, GetPrivateProfileInt("Endorfun Options", "Cube Left", keymap_get(0), ini));
    keymap_set(1, GetPrivateProfileInt("Endorfun Options", "Cube Right", keymap_get(1), ini));
    keymap_set(2, GetPrivateProfileInt("Endorfun Options", "Cube Up", keymap_get(2), ini));
    keymap_set(3, GetPrivateProfileInt("Endorfun Options", "Cube Down", keymap_get(3), ini));
    GetPrivateProfileString("Options", "Install Directory", "", install_dir, MAX_PATH, ini);

    f = _lopen(path_join("", "ENDORFUN.BVW"), OF_READ);
    if (f < 0)
        return 1;
    if (_lread(f, &hdr, 6) != 6 || strncmp(hdr.id, "ECFG", 4) != 0 || hdr.size != 1) {
        err = 1;
    } else {
        do {
            if (_lread(f, &ck, 6) != 6)
                break;
            if (strncmp(ck.id, "EANI", 4) == 0) {
                if (_lread(f, &ani, 2) != 2) /* read and not used */
                    err = 1;
            } else if (strncmp(ck.id, "EBVW", 4) == 0) {
                if ((unsigned)_lread(f, board_get_views(), ck.size) != ck.size)
                    err = 1;
                else
                    board_set_view_count(ck.size / board_view_size());
            } else if (strncmp(ck.id, "FLGS", 4) == 0) {
                /* read and not used; a chunk bigger than 4 bytes runs over into ini */
                size = ck.size;
#ifndef MATCHING
                if (size > sizeof(flags)) {     /* the EXE reads on over ini */
                    if (_llseek(f, size, 1) < 0)
                        err = 1;
                } else
#endif
                if ((unsigned)_lread(f, flags, size) != size)
                    err = 1;
            }
            /* any other chunk: its data is read as the next chunk header */
        } while (err != 1);
    }
    _lclose(f);
    return err;
}

/* 0x0040fef0: save the game (asking for a name the first time, or for Save As). 0, or 1 on
 * error or cancel; a file that could not be written is deleted. */
int files_save_game(void)
{
    HFILE f;
    SgHeader hdr;
    ElvChunk ck;
    void *data;

    if ((save_as || save_name[0] == 0) && !files_ask_save_name())
        return 1;
    f = _lcreat(save_name, 0);
    if (f < 0)
        return 1;
    strncpy(hdr.id, "ESVG", 4);
    hdr.version = 9;
    strncpy(ck.id, "EGST", 4);
    ck.size = (WORD)game_state_size();
    data = game_state();
    if (_lwrite(f, (LPCSTR)&hdr, 6) == 6 && _lwrite(f, (LPCSTR)&ck, 6) == 6 &&
        _lwrite(f, (LPCSTR)data, ck.size) == ck.size) {
        _lclose(f);
        return 0;
    }
    _lclose(f);
    files_remove(save_name);
    return 1;
}

/* 0x0040fff0: File/Open a saved game. 0, or 1 on error or cancel. The data is read into the
 * game's state with no check of its size. */
int files_load_game(void)
{
    HFILE f;
    SgHeader hdr;
    ElvChunk ck;
    int err;

    if (!files_ask_open_name())
        return 1;
    f = _lopen(save_name, OF_READ);
    if (f < 0) {
        ui_game_not_available();
        return 1;
    }
    if (_lread(f, &hdr, 6) == 6 && hdr.version == 9 && _lread(f, &ck, 6) == 6 &&
        strncmp(hdr.id, "ESVG", 4) == 0 && strncmp(ck.id, "EGST", 4) == 0 &&
        _lread(f, game_state(), ck.size) == (UINT)ck.size)
        err = 0;
    else {
        err = 1;
        ui_game_not_available();
    }

    _lclose(f);
    return err;
}

/* 0x004100d0: the Open dialog */
int files_ask_open_name(void)
{
    OPENFILENAME ofn;
    char filter[256];
    char file[MAX_PATH];
    int i;

    zero_memory(&ofn, sizeof(ofn));
    lstrcpy(filter, load_string(55, 0)); /* "Saved Games (*.ESG)|*.ESG|" */
    for (i = 0; filter[i]; i++)
        if (filter[i] == '|')
            filter[i] = 0;
    file[0] = 0;
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = main_hwnd;
    ofn.hInstance = main_hinstance;
    ofn.lpstrFilter = filter;
    ofn.lpstrCustomFilter = NULL;
    ofn.nMaxCustFilter = 0;
    ofn.nFilterIndex = 0;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = save_dialog_used ? NULL : install_dir;
    ofn.lpstrTitle = NULL;
    ofn.Flags = OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    ofn.nFileOffset = 0;
    ofn.nFileExtension = 0;
    ofn.lpstrDefExt = NULL;
    ofn.lCustData = 0;
    ofn.lpfnHook = NULL;
    ofn.lpTemplateName = NULL;
    if (!GetOpenFileName(&ofn))
        return 0;
    if (memcmp(file + strlen(file) - 4, ".ESG", 5) != 0 &&
        memcmp(file + strlen(file) - 4, ".esg", 5) != 0)
        strcat(file, ".ESG");
    strcpy(save_name, file);
    save_dialog_used = 1;
    return 1;
}

/* 0x00410270: the Save As dialog */
int files_ask_save_name(void)
{
    OPENFILENAME ofn;
    char filter[256];
    char file[MAX_PATH];
    int i;

    zero_memory(&ofn, sizeof(ofn));
    lstrcpy(filter, load_string(55, 0)); /* "Saved Games (*.ESG)|*.ESG|" */
    for (i = 0; filter[i]; i++)
        if (filter[i] == '|')
            filter[i] = 0;
    file[0] = 0;
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = main_hwnd;
    ofn.hInstance = main_hinstance;
    ofn.lpstrFilter = filter;
    ofn.lpstrCustomFilter = NULL;
    ofn.nMaxCustFilter = 0;
    ofn.nFilterIndex = 0;
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = save_dialog_used ? NULL : install_dir;
    ofn.lpstrTitle = NULL;
    ofn.Flags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST |
                OFN_FILEMUSTEXIST;
    ofn.nFileOffset = 0;
    ofn.nFileExtension = 0;
    ofn.lpstrDefExt = NULL;
    ofn.lCustData = 0;
    ofn.lpfnHook = NULL;
    ofn.lpTemplateName = NULL;
    if (!GetSaveFileName(&ofn))
        return 0;
    if (memcmp(file + strlen(file) - 4, ".ESG", 5) != 0 &&
        memcmp(file + strlen(file) - 4, ".esg", 5) != 0)
        strcat(file, ".ESG");
    strcpy(save_name, file);
    save_dialog_used = 1;
    return 1;
}

/* 0x00410410: Save As */
int files_save_as(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    save_as = 1;
    game_save();
    save_as = 0;
    return 1;
}

/* 0x00410430: list the level sets in ELVRL and the pictures in ART\WIN, and choose the game
 * last played (or the first Quickening game in alphabetical order) */
void games_init(void)
{
    char last[30];
    char name[256];
    int i, n, found = 0;
    HWND lb;
    GameEntry *best = NULL;

    files_ini_path(path_buffer);
    GetPrivateProfileString("Endorfun Options", "Last Game Played", "", last, 30, path_buffer);
    if (last[0] == '_')
        last[0] = ' ';
    /* a hidden list box does the directory listing */
    lb = CreateWindowEx(0, "listbox", NULL, WS_CHILD, 0, 0, 100, 100, main_hwnd, (HMENU)101,
                        main_hinstance, NULL);
    if (lb == NULL)
        return;
    SendMessage(lb, LB_DIR, 0, (LPARAM)path_join("\\ELVRL", "*.elv"));
    n = (int)SendMessage(lb, LB_GETCOUNT, 0, 0);
    for (i = 0; i < n; i++) {
        SendMessage(lb, LB_GETTEXT, i, (LPARAM)name);
        games_add(name, "\\ELVRL", 1);
        if (found)
            continue;
        if (strcmp(current_game->title, last) == 0) {
            best = current_game;
            found = 1;
        } else if (current_game->experience == EXP_QUICKENING) {
            if (best == NULL)
                best = current_game;
            else if (strcmp(current_game->title, best->title) < 0)
                best = current_game;

        }
    }
    current_game = NULL;
    if (best) {
        if (found)
            game_set_started();
        games_select(best->title);
    }
    SendMessage(lb, LB_RESETCONTENT, 0, 0);
    SendMessage(lb, LB_DIR, 0, (LPARAM)path_join("\\art\\win", "*.lbm"));
    win_picture_count = (int)SendMessage(lb, LB_GETCOUNT, 0, 0);
    if (win_picture_count) {
        win_pictures = (char (*)[13])mem_alloc(win_picture_count * 13);
        if (win_pictures)
            for (i = 0; i < win_picture_count; i++)
                SendMessage(lb, LB_GETTEXT, i, (LPARAM)win_pictures[i]);
    }
    DestroyWindow(lb);
}

/* 0x00410680 */
void games_add(const char *file, const char *dir, int kind)
{
    GameEntry *e = (GameEntry *)mem_alloc(sizeof(GameEntry));

    if (e == NULL)
        return;
    e->next = NULL;
    e->kind = kind;
    strcpy(e->file, file);
    files_read_level_title(file, dir);
    strcpy(e->title, level_set_info.title);
    strcpy(e->description, level_set_info.description);
    e->experience = level_set_info.experience;
    e->difficulty = level_set_info.difficulty;
    if (current_game)
        current_game->next = e;
    else
        games = e;
    current_game = e;
}

/* 0x00410760 */
void games_free(void)
{
    GameEntry *next;

    if (win_pictures)
        mem_free(win_pictures);
    while (games) {
        next = games->next;
        mem_free(games);
        games = next;
    }

}

MATCH_PAD(games_fill_listbox, 18)
/* 0x004107a0: fill a list box with the games of a music mode (kind) and Game Experience
 * (EXP_ALL for any), ordered by difficulty and then by title. The select dialog passes a
 * fourth argument (select_unused) that is never read */
void games_fill_listbox(HWND lb, int kind, int want, int unused)
{
    char text[32];
    GameEntry *e;
    int i, idx;
    LRESULT data;
    int n;

    SendMessage(lb, LB_RESETCONTENT, 0, 0);
    for (e = games; e; e = e->next) {
        if (e->kind != kind || (want != EXP_ALL && e->experience != want))
            continue;
        text[0] = (char)('A' + e->difficulty);
        strcpy(text + 1, e->title);
        idx = (int)SendMessage(lb, LB_ADDSTRING, 0, (LPARAM)text);
        SendMessage(lb, LB_SETITEMDATA, idx, e->difficulty);
    }
    n = (int)SendMessage(lb, LB_GETCOUNT, 0, 0);
    for (i = 0; i < n; i++) {
        data = SendMessage(lb, LB_GETITEMDATA, i, 0);
        SendMessage(lb, LB_GETTEXT, i, (LPARAM)text);
        SendMessage(lb, LB_DELETESTRING, i, 0);
        SendMessage(lb, LB_INSERTSTRING, i, (LPARAM)(text + 1));
        SendMessage(lb, LB_SETITEMDATA, i, data);
    }
}

/* 0x004108b0: fill a combo box with the games of a Game Experience (Quickening takes Longevity
 * too: Best Times) and select the current one, or the first */
void games_fill_combo(HWND cb, int want)
{
    char text[32];
    GameEntry *e;
    LRESULT idx;

    SendMessage(cb, CB_RESETCONTENT, 0, 0);
    for (e = games; e; e = e->next)
        if (e->experience == want || (want == EXP_QUICKENING && e->experience == EXP_LONGEVITY))
            SendMessage(cb, CB_ADDSTRING, 0, (LPARAM)e->title);
    idx = -1;
    if (current_game)
        idx = SendMessage(cb, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)current_game->title);
    if (idx != -1) {
        SendMessage(cb, CB_SETCURSEL, idx, 0);
        return;
    }
    SendMessage(cb, CB_SETCURSEL, 0, 0);
    SendMessage(cb, CB_GETLBTEXT, 0, (LPARAM)text);
    games_select(text);
}

/* 0x00410970 */
void games_remember(void)
{
    scores_save();
    remembered_game = current_game;
}

/* 0x00410980: go back to the remembered game */
void games_restore(void)
{
    if (remembered_game == current_game)
        return;
    current_game = remembered_game;
    if (current_game) {
        level_set_set_path(path_join("\\ELVRL", current_game->file));
        strcpy(level_set_info.title, current_game->title);
        level_set_info.experience = current_game->experience;
        level_set_info.difficulty = current_game->difficulty;
        scores_load();
    } else {
        EnableMenuItem(GetMenu(main_hwnd), 4001, MF_GRAYED);
        level_set_path[0] = 0;
    }
}

/* 0x00410a30 */
void games_select(const char *title)
{
    GameEntry *e;

    for (e = games; e; e = e->next) {
        if (strcmp(e->title, title) == 0) {
            scores_save();
            current_game = e;
            level_set_set_path(path_join("\\ELVRL", current_game->file));
            strcpy(level_set_info.title, current_game->title);
            level_set_info.experience = current_game->experience;
            level_set_info.difficulty = current_game->difficulty;
            scores_load();
            return;
        }
    }
}

/* 0x00410af0 */
const char *games_description(const char *title)
{
    GameEntry *e;

    for (e = games; e; e = e->next)
        if (strcmp(e->title, title) == 0)
            return e->description;
    return "";
}

/* 0x00410b50: the high-score file: the install directory, the level set's name, ".ehs" */
void scores_path(char *buf)
{
    strcpy(buf, install_dir);
    strcat(buf, "\\");
    strcat(buf, current_game->file);
    strcpy(strchr(buf, '.'), ".ehs");
}

/* 0x00410bf0: write the high scores when they changed. 0, or 1 on error. */
int scores_save(void)
{
    HFILE f;
    SgHeader hdr;
    ElvChunk ck;
    UINT size;

    if (scores_get_saved() || current_game == NULL || install_dir[0] == 0)
        return 0;
    scores_path(path_buffer);
    f = _lcreat(path_buffer, 0);
    if (f < 0)
        return 1;
    strncpy(hdr.id, "EHSC", 4);
    hdr.version = 1;
    strncpy(ck.id, "HISC", 4);
    ck.size = (WORD)scores_size();
    if (_lwrite(f, (LPCSTR)&hdr, 6) == 6 && _lwrite(f, (LPCSTR)&ck, 6) == 6) {
        size = ck.size;
        if (_lwrite(f, (LPCSTR)scores_buffer(), size) == size) {
            _lclose(f);
            scores_set_saved();
            return 0;
        }
    }
    _lclose(f);
    files_remove(path_buffer);
    return 1;
}

/* 0x00410d00: read the high scores (cleared when there are none). 0, or 1. */
int scores_load(void)
{
    HFILE f;
    SgHeader hdr;
    ElvChunk ck;
    int err;

    if (current_game == NULL || install_dir[0] == 0) {
        scores_clear();
        scores_set_saved();
        return 1;
    }
    scores_path(path_buffer);
    f = _lopen(path_buffer, OF_READ);
    if (f < 0) {
        scores_clear();
        scores_set_saved();
        return 1;
    }
    if (_lread(f, &hdr, 6) == 6 && strncmp(hdr.id, "EHSC", 4) == 0 && hdr.version == 1 &&
        _lread(f, &ck, 6) == 6 && strncmp(ck.id, "HISC", 4) == 0 &&
        _lread(f, scores_buffer(), ck.size) == (UINT)ck.size)
        err = 0;
    else {
        err = 1;
        scores_clear();
        scores_set_saved();
    }

    _lclose(f);
    scores_set_saved();
    return err;
}

MATCH_PAD(files_load_window_rect, 4)
/* 0x00410e10: the window's place from Endorfun.ini in the program's directory; right is -1
 * for maximized */
void files_load_window_rect(RECT *r)
{
    const char *ini = path_join("", "Endorfun.ini");

    if (GetPrivateProfileInt("Window", "Maximized", 1, ini)) {
        r->right = -1;
        return;
    }
    r->left = GetPrivateProfileInt("Window", "Left", 0, ini);
    r->top = GetPrivateProfileInt("Window", "Top", 0, ini);
    r->right = GetPrivateProfileInt("Window", "Right", 0, ini);
    r->bottom = GetPrivateProfileInt("Window", "Bottom", 0, ini);
}

/* 0x00410ea0 */
void files_save_window_rect(const RECT *r)
{
    const char *ini = path_join("", "Endorfun.ini");
    char s[12];

    _itoa(r->right == -1, s, 10);
    WritePrivateProfileString("Window", "Maximized", s, ini);
    if (r->right == -1)
        return;
    _itoa(r->left, s, 10);
    WritePrivateProfileString("Window", "Left", s, ini);
    _itoa(r->top, s, 10);
    WritePrivateProfileString("Window", "Top", s, ini);
    _itoa(r->right, s, 10);
    WritePrivateProfileString("Window", "Right", s, ini);
    _itoa(r->bottom, s, 10);
    WritePrivateProfileString("Window", "Bottom", s, ini);
}

/* 0x00410fa0: load ENDOISMS.TXT: lines up to "[Win Messages]" are said on losing, the lines
 * after it on winning */
void messages_load(void)
{
    HFILE f;
    LONG size;
    char *p;
    short *o;
    int in_win = 0;

    if ((f = _lopen(path_join("", "ENDOISMS.TXT"), OF_READ)) < 0)
        return;
    size = _llseek(f, 0, 2);
    _llseek(f, 0, 0);
    size &= 0x7fff;
    messages = (char *)mem_alloc(size + 1);
    if (messages == NULL || _lread(f, messages, size) != (UINT)size) {
        _lclose(f);
        if (messages) {
            mem_free(messages);
            messages = NULL;
        }
        return;
    }
    _lclose(f);
    messages[size] = 0;
    for (p = messages; p; p = strchr(p, '\r')) {
        while (*p && *p < ' ')
            p++;
        if (in_win)
            win_message_count++;
        else if (strncmp("[Win Messages]", p, 14))
            lose_message_count++;
        else
            in_win = 1;
    }
    message_offsets = (short *)mem_alloc((win_message_count + lose_message_count) * 2);
    if (message_offsets == NULL) {
        mem_free(messages);
        messages = NULL;
        return;
    }
    win_message_offsets = message_offsets + lose_message_count;
    if (win_message_count)
        win_message_count--; /* the empty piece after the last line */
    p = messages;
    o = message_offsets;
    in_win = 0;
    for (; p; p = strchr(p, '\r')) {
        while (*p && *p < ' ')
            *p++ = 0;
        *o++ = (short)(p - messages);
        if (!in_win && strncmp("[Win Messages]", p, 14) == 0) {
            o = win_message_offsets;
            in_win = 1;
        }
    }
}

/* 0x00411180 */
void messages_free(void)
{
    if (messages) {
        mem_free(messages);
        mem_free(message_offsets);
    }
}

/* 0x004111b0 */
const char *messages_lose(void)
{
    if (messages)
        return messages + message_offsets[rand() * lose_message_count / 32768];
    return rand() * 2 / 32768 ? load_string(86, 0) : load_string(87, 0);
}

/* 0x00411220 */
const char *messages_win(void)
{
    if (messages)
        return messages + win_message_offsets[rand() * win_message_count / 32768];
    return rand() * 2 / 32768 ? load_string(84, 0) : load_string(85, 0);
}

/* 0x00411290: a picture from ART\WIN at random, or the title picture */
const char *files_random_win_picture(void)
{
    if (win_pictures && win_picture_count) {
        strcpy(win_picture_name, "win\\");
        strcat(win_picture_name, win_pictures[rand() * win_picture_count / 32768]);
    } else
        strcpy(win_picture_name, "title.lbm");
    return win_picture_name;
}
