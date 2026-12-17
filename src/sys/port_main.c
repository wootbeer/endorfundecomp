/* port_main.c: the port's main. Finds the game's files, checks ENDORF95.EXE, opens the SDL
 * window and runs the game's own WinMain. The game draws into one 8-bit screen with a hardware
 * palette (w32_gdi.c); this file shows it.
 *
 *   endorfun [--game DIR] [--fullscreen] [--headless] [--scale N] [--screenshot FILE.bmp] [--after MS]
 *            [--press KEY@MS] [--hold KEY@MS] [--release KEY@MS] [--shot FILE.bmp@MS]
 *            [--click X,Y@MS] [--rclick X,Y@MS] [--move X,Y@MS] [--type TEXT@MS]
 *            [--menu ID@MS] [--size WxH@MS] [--focus in|out@MS] [--close MS] [--quit MS]
 *
 * DIR holds the game's files (the CD's contents); without --game, ENDORFUN_DIR, then the
 * current folder and the program's folder, or a gamefiles or Endorfun folder in them.
 * --fullscreen starts in full screen (always on the Steam Deck); F11 or Alt+Enter switches.
 * --headless opens no window, for tests. --screenshot saves the screen after MS
 * milliseconds (default 3000) and quits.
 * The rest script a test, MS milliseconds after the start: keys are F1-F12, LEFT, RIGHT, UP,
 * DOWN, RETURN, ESCAPE, SPACE, TAB, BACK, DELETE, ALT, or a letter or digit. --shot saves the
 * screen and goes on, --menu sends a menu command (its IDM_ number), --focus makes the window
 * lose or regain the focus, --close presses the window's close button.
 */
#include <ctype.h>

#include <SDL.h>

#include "w32_internal.h"
#include "exe.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int);

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static int tex_w, tex_h;
static int headless;
static const char *shot_file;
static Uint32 shot_at = 3000, start;
static int scale = 1;
static int fullscreen;          /* the game's screen is scaled to the display (always on Android) */
static int window_desktop_w, window_desktop_h;  /* w32_desktop's size when in a window */
static char title[128] = "Endorfun";

enum { EV_KEY, EV_SHOT, EV_CLICK, EV_RCLICK, EV_MOVE, EV_TYPE, EV_MENU, EV_SIZE, EV_FOCUS, EV_HOLD, EV_RELEASE, EV_CLOSE, EV_QUIT };
#define MAX_EVENTS 256
static struct {
    int kind;
    Uint32 at;
    int done;
    WPARAM vk;            /* EV_KEY; EV_MENU: the command */
    int x, y;             /* EV_CLICK, EV_RCLICK; EV_SIZE: width, height */
    char text[256];       /* EV_TYPE: the characters; EV_SHOT: the file */
} events[MAX_EVENTS];
static int nevents;

static int add_event(int kind, const char *arg)
{
    static const struct { const char *name; WPARAM vk; } names[] = {
        {"LEFT", VK_LEFT}, {"RIGHT", VK_RIGHT}, {"UP", VK_UP}, {"DOWN", VK_DOWN},
        {"RETURN", VK_RETURN}, {"ESCAPE", VK_ESCAPE}, {"SPACE", VK_SPACE}, {"TAB", VK_TAB},
        {"BACK", VK_BACK}, {"DELETE", VK_DELETE}, {"ALT", VK_MENU}};
    int bare = kind == EV_QUIT || kind == EV_CLOSE;   /* the time alone, no '@' */
    const char *at = strrchr(arg, '@');
    size_t len, i;
    WPARAM vk = 0;

    if ((!bare && !at) || nevents == MAX_EVENTS)
        return 0;
    len = bare ? 0 : (size_t)(at - arg);
    memset(&events[nevents], 0, sizeof events[0]);
    events[nevents].kind = kind;
    events[nevents].at = (Uint32)atoi(bare ? arg : at + 1);
    switch (kind) {
    case EV_KEY:
    case EV_HOLD:
    case EV_RELEASE:
        if ((arg[0] == 'F' || arg[0] == 'f') && len >= 2 && len <= 3 && atoi(arg + 1) >= 1 &&
            atoi(arg + 1) <= 12)
            vk = VK_F1 + atoi(arg + 1) - 1;
        else if (len == 1 && isalnum((unsigned char)arg[0]))
            vk = (WPARAM)toupper((unsigned char)arg[0]);
        for (i = 0; !vk && i < sizeof names / sizeof names[0]; i++)
            if (strlen(names[i].name) == len && !strncasecmp(arg, names[i].name, len))
                vk = names[i].vk;
        if (!vk)
            return 0;
        events[nevents].vk = vk;
        break;
    case EV_CLICK:
    case EV_RCLICK:
    case EV_MOVE:
    case EV_SIZE:
        if (sscanf(arg, kind == EV_SIZE ? "%dx%d" : "%d,%d", &events[nevents].x,
                   &events[nevents].y) != 2)
            return 0;
        break;
    case EV_MENU:
        events[nevents].vk = (WPARAM)atoi(arg);
        break;
    case EV_FOCUS:            /* in or out */
        if (len == 2 && !strncasecmp(arg, "in", 2))
            events[nevents].x = 1;
        else if (!(len == 3 && !strncasecmp(arg, "out", 3)))
            return 0;
        break;
    case EV_SHOT:
    case EV_TYPE:
        if (len >= sizeof events[0].text)
            return 0;
        memcpy(events[nevents].text, arg, len);
        break;
    }
    nevents++;
    return 1;
}

/* the main window takes the size of the program's window (resized by the player, or --size) */
void port_resize(int w, int h)
{
    if (!w32_main_window || w < 64 || h < 48)
        return;
    w32_main_window->u.win.maximized = 0;
    MoveWindow(w32_main_window, 0, 0, w, h, TRUE);
}

static int window_px_w, window_px_h; /* the SDL window's size, as last set or reported */

/* In full screen the game's 640 x 480 pictures and menus would be tiny: the game gets a screen
 * 480 high, as wide as the display's in proportion, and SDL scales it up. */
#define SCALED_H 480
static void virtual_size(int pw, int ph, int *w, int *h)
{
    if (pw < ph) {          /* turning: landscape is coming */
        int t = pw;
        pw = ph;
        ph = t;
    }
    if (ph <= SCALED_H) {
        *w = pw;
        *h = ph;
        return;
    }
    *h = SCALED_H;
    *w = (int)((long long)pw * SCALED_H / ph);
    if (*w < 640)
        *w = 640;
}

void port_window_resized(int w, int h)
{
    if (w == window_px_w && h == window_px_h)
        return;
    window_px_w = w;
    window_px_h = h;
    if (fullscreen) {
        virtual_size(w, h, &w, &h);
        w32_desktop_w = w;
        w32_desktop_h = h;
        port_resize(w, h);
    } else {
        w32_desktop_w = window_desktop_w;
        w32_desktop_h = window_desktop_h;
        port_resize(w / scale, h / scale);
    }
}

void port_toggle_fullscreen(void)
{
#ifndef __ANDROID__
    int w, h;

    if (!window)
        return;
    fullscreen = !fullscreen;
    SDL_SetWindowFullscreen(window, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    SDL_GetWindowSize(window, &w, &h);
    window_px_w = window_px_h = 0;
    port_window_resized(w, h);
#endif
}

void port_set_title(const char *t)
{
    snprintf(title, sizeof title, "%s", t);
    if (window)
        SDL_SetWindowTitle(window, title);
}

void port_warp_mouse(int x, int y)
{
    if (window)
        SDL_WarpMouseInWindow(window, x * scale, y * scale);
}

static void to_rgb(Uint32 *out)
{
    Uint32 pal[256];
    int i, n = w32_screen_w * w32_screen_h;

    for (i = 0; i < 256; i++)
        pal[i] = 0xff000000u | (Uint32)w32_syspal[i].peRed << 16 |
                 (Uint32)w32_syspal[i].peGreen << 8 | w32_syspal[i].peBlue;
    for (i = 0; i < n; i++)
        out[i] = pal[w32_screen[i]];
}

static int save_bmp(const char *path)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w32_screen_w, w32_screen_h, 32,
                                                    SDL_PIXELFORMAT_ARGB8888);
    int r;

    if (!s)
        return -1;
    SDL_LockSurface(s);
    if (s->pitch == w32_screen_w * 4)
        to_rgb((Uint32 *)s->pixels);
    SDL_UnlockSurface(s);
    r = SDL_SaveBMP(s, path);
    SDL_FreeSurface(s);
    return r;
}

void port_present(void)
{
    static Uint32 last;
    Uint32 now = SDL_GetTicks();
    void *pixels;
    int pitch;

    if (headless || !window || !w32_screen || now - last < 15)
        return;
    last = now;
    if (tex_w != w32_screen_w || tex_h != w32_screen_h) {
        if (texture)
            SDL_DestroyTexture(texture);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                    SDL_TEXTUREACCESS_STREAMING, w32_screen_w, w32_screen_h);
        tex_w = w32_screen_w;
        tex_h = w32_screen_h;
        if (!fullscreen &&
            (window_px_w != tex_w * scale || window_px_h != tex_h * scale)) {
            window_px_w = tex_w * scale;
            window_px_h = tex_h * scale;
            SDL_SetWindowSize(window, window_px_w, window_px_h);
        }
        SDL_RenderSetLogicalSize(renderer, tex_w, tex_h);
    }
    if (SDL_LockTexture(texture, NULL, &pixels, &pitch) == 0) {
        if (pitch == tex_w * 4)
            to_rgb((Uint32 *)pixels);
        SDL_UnlockTexture(texture);
    }
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void port_check_quit(void)
{
    static int done;
    int i;

    for (i = 0; i < nevents; i++) {
        const char *c;
        if (events[i].done || SDL_GetTicks() - start < events[i].at)
            continue;
        events[i].done = 1;
        switch (events[i].kind) {
        case EV_KEY:
            fprintf(stderr, "endorfun: pressing key 0x%02x\n", (unsigned)events[i].vk);
            w32_post_key(events[i].vk, 1);
            w32_post_key(events[i].vk, 0);
            break;
        case EV_HOLD:
        case EV_RELEASE:
            w32_post_key(events[i].vk, events[i].kind == EV_HOLD);
            break;
        case EV_SHOT:
            if (save_bmp(events[i].text) == 0)
                fprintf(stderr, "endorfun: saved %s\n", events[i].text);
            break;
        case EV_CLICK:
        case EV_RCLICK:
            w32_post_click(events[i].x, events[i].y, events[i].kind == EV_RCLICK);
            break;
        case EV_MOVE:
            w32_post_move(events[i].x, events[i].y);
            break;
        case EV_TYPE:
            for (c = events[i].text; *c; c++)
                w32_post_char((unsigned char)*c);
            break;
        case EV_MENU:
            w32_PostMessage(w32_main_window, WM_COMMAND, events[i].vk, 0);
            break;
        case EV_SIZE:
            port_resize(events[i].x, events[i].y);
            break;
        case EV_FOCUS: {      /* as the window manager would send it */
            SDL_Event e;
            memset(&e, 0, sizeof e);
            e.type = SDL_WINDOWEVENT;
            e.window.event = events[i].x ? SDL_WINDOWEVENT_FOCUS_GAINED : SDL_WINDOWEVENT_FOCUS_LOST;
            SDL_PushEvent(&e);
            break;
        }
        case EV_CLOSE: {      /* the window's close button */
            SDL_Event e;
            memset(&e, 0, sizeof e);
            e.type = SDL_QUIT;
            SDL_PushEvent(&e);
            break;
        }
        case EV_QUIT:
            exit(0);
        }
    }

    if (!shot_file || done || SDL_GetTicks() - start < shot_at)
        return;
    done = 1;
    if (save_bmp(shot_file) == 0)
        fprintf(stderr, "endorfun: saved %dx%d screen to %s\n", w32_screen_w, w32_screen_h,
                shot_file);
    else
        fprintf(stderr, "endorfun: cannot save %s: %s\n", shot_file, SDL_GetError());
    exit(0);
}

/* the scripted test options: an event kind each */
static int event_option(const char *opt)
{
    static const struct { const char *name; int kind; } opts[] = {
        {"--press", EV_KEY}, {"--shot", EV_SHOT}, {"--click", EV_CLICK},
        {"--rclick", EV_RCLICK}, {"--move", EV_MOVE}, {"--type", EV_TYPE},
        {"--menu", EV_MENU}, {"--size", EV_SIZE}, {"--hold", EV_HOLD},
        {"--release", EV_RELEASE}, {"--focus", EV_FOCUS}, {"--close", EV_CLOSE},
        {"--quit", EV_QUIT}};
    size_t i;

    for (i = 0; i < sizeof opts / sizeof opts[0]; i++)
        if (!strcmp(opt, opts[i].name))
            return opts[i].kind;
    return -1;
}

static void fail(const char *msg)
{
    fprintf(stderr, "endorfun: %s\n", msg);
    if (!headless)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Endorfun", msg, NULL);
}

/* dir/ENDORF95.EXE, in upper or lower case */
static int find_exe(const char *dir, char *path, size_t n)
{
    static const char *const names[] = {"ENDORF95.EXE", "endorf95.exe", "Endorf95.exe"};
    size_t i;
    FILE *f;

    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        snprintf(path, n, "%s/%s", dir, names[i]);
        if ((f = fopen(path, "rb")) != NULL) {
            fclose(f);
            return 1;
        }
    }
    return 0;
}

/* the game's folder: the current folder or the program's, or a gamefiles or Endorfun folder in
 * either */
static int find_game(const char **game, char *path, size_t n)
{
    static char found[1024];
    static const char *const subs[] = {"", "/gamefiles", "/Endorfun"};
    char *base = SDL_GetBasePath();
    const char *roots[2];
    size_t r, i;
    int ok = 0;

    roots[0] = ".";
    roots[1] = base;
    for (r = 0; r < 2 && !ok; r++)
        for (i = 0; roots[r] && i < sizeof subs / sizeof subs[0] && !ok; i++) {
            size_t len;
            snprintf(found, sizeof found, "%s%s", roots[r], subs[i]);
            len = strlen(found);
            if (len > 1 && (found[len - 1] == '/' || found[len - 1] == '\\'))
                found[len - 1] = 0;         /* SDL's base path ends in a slash */
            ok = find_exe(found, path, n);
        }
    SDL_free(base);
    if (ok)
        *game = found;
    return ok;
}

int main(int argc, char **argv)
{
    const char *game = getenv("ENDORFUN_DIR");
    char exe_path[1200], err[256], *pref;
    int i, kind;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--game") && i + 1 < argc)
            game = argv[++i];
        else if (!strcmp(argv[i], "--fullscreen"))
            fullscreen = 1;
        else if (!strcmp(argv[i], "--headless"))
            headless = 1;
        else if (!strcmp(argv[i], "--screenshot") && i + 1 < argc)
            shot_file = argv[++i];
        else if (!strcmp(argv[i], "--after") && i + 1 < argc)
            shot_at = (Uint32)atoi(argv[++i]);
        else if ((kind = event_option(argv[i])) >= 0 && i + 1 < argc &&
                 add_event(kind, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc)
            scale = atoi(argv[++i]) > 0 ? atoi(argv[i]) : 1;
        else {
            fprintf(stderr, "usage: %s [--game DIR] [--fullscreen] [--headless] [--screenshot FILE.bmp] "
                            "[--after MS] [--scale N] [--press KEY@MS]... (see port_main.c)\n", argv[0]);
            return 2;
        }
    }
#ifdef __ANDROID__
    /* the files the app's setup screen copied (android/) */
    static char android_game[1024];
    if (!game && SDL_AndroidGetInternalStoragePath()) {
        snprintf(android_game, sizeof android_game, "%s/gamefiles",
                 SDL_AndroidGetInternalStoragePath());
        game = android_game;
    }
#endif
    if (!(game ? find_exe(game, exe_path, sizeof exe_path) : find_game(&game, exe_path, sizeof exe_path))) {
        fail("The Endorfun game files were not found.\n\n"
             "Put ENDORF95.EXE and the ART, ELVRL, RLOOPS and SFX folders from the Endorfun CD "
             "next to the program, in a gamefiles folder next to it, or give the folder with --game.");
        return 1;
    }
    if (exe_open(exe_path, err, sizeof err)) {
        fail(err);
        return 1;
    }
    exe_data_load();

    if (SDL_Init(SDL_INIT_EVENTS | SDL_INIT_TIMER | (headless ? 0 : SDL_INIT_VIDEO)) < 0) {
        fprintf(stderr, "endorfun: %s\n", SDL_GetError());
        return 1;
    }
    pref = SDL_GetPrefPath("EndorfunDecomp", "Endorfun");
    w32_set_dirs(game, pref ? pref : ".");
    if (!headless) {
        SDL_DisplayMode dm;
#ifdef __ANDROID__
        fullscreen = 1;
#else
        if (getenv("SteamDeck") && atoi(getenv("SteamDeck")))
            fullscreen = 1;
#endif
        if (SDL_GetDesktopDisplayMode(0, &dm) == 0) {
            window_desktop_w = dm.w / scale;
            window_desktop_h = dm.h / scale;
            if (window_desktop_w > 1024 || window_desktop_h > 768) {
                window_desktop_w = 800;
                window_desktop_h = 600;
            }
            if (fullscreen)
                virtual_size(dm.w, dm.h, &w32_desktop_w, &w32_desktop_h);
            else {
                w32_desktop_w = window_desktop_w;
                w32_desktop_h = window_desktop_h;
            }
        } else {
            window_desktop_w = w32_desktop_w;
            window_desktop_h = w32_desktop_h;
        }
        window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  640 * scale, 480 * scale,
                                  SDL_WINDOW_RESIZABLE | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
        renderer = window ? SDL_CreateRenderer(window, -1, 0) : NULL;
        if (!renderer) {
            fprintf(stderr, "endorfun: %s\n", SDL_GetError());
            return 1;
        }
    }
    start = SDL_GetTicks();
    return WinMain(w32_GetModuleHandle(NULL), NULL, "", SW_SHOWNORMAL);
}
