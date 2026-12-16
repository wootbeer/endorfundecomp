/* port_main.c: the port's main. Finds the game's files, checks ENDORF95.EXE, opens the SDL
 * window and runs the game's own WinMain. The game draws into one 8-bit screen with a
 * hardware palette (w32_gdi.c); this file shows it.
 *
 *   endorfun [--game DIR] [--headless] [--screenshot FILE.bmp] [--after MS] [--scale N]
 *            [--press KEY@MS]... [--shot FILE.bmp@MS]... [--click X,Y@MS]... [--rclick X,Y@MS]...
 *            [--move X,Y@MS]... [--type TEXT@MS]... [--menu ID@MS]... [--size WxH@MS]...
 *            [--quit MS]
 *
 * DIR holds the game's files (the CD's contents); ENDORFUN_DIR is used when --game is not
 * given, else the current folder. --screenshot saves the screen after MS milliseconds (default
 * 3000) and quits: with --headless no window is opened, for testing without a display.
 * --focus out@MS or in@MS: the window loses or regains the focus. --hold KEY@MS and
 * --release KEY@MS press and let go of a key separately (ALT is a key name too). --close MS:
 * the window's close button.
 * The rest script a test, MS milliseconds after the start: --press presses a key (F1-F12,
 * LEFT, RIGHT, UP, DOWN, RETURN, ESCAPE, SPACE, TAB, BACK, DELETE, or a letter or digit),
 * --shot saves the screen and goes on, --click and --rclick click at a point of the screen,
 * --move moves the pointer there, --type types characters, --menu sends a menu command (its
 * IDM_ number) to the main window, --size resizes the main window, and --quit ends the program.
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
    const char *at = kind == EV_QUIT || kind == EV_CLOSE ? arg - 1 : strrchr(arg, '@');
    size_t len, i;
    WPARAM vk = 0;

    if (!at || nevents == MAX_EVENTS)
        return 0;
    len = (size_t)(at - arg);
    memset(&events[nevents], 0, sizeof events[0]);
    events[nevents].kind = kind;
    events[nevents].at = (Uint32)atoi(at + 1);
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

#ifdef __ANDROID__
/* A phone's screen in its own pixels (2400 x 1080, say) would show the game's 640 x 480
 * pictures and its menus tiny: the game gets a screen 480 high, as wide as the phone's is in
 * proportion, which SDL scales up to fill it. */
#define ANDROID_H 480
static void virtual_size(int pw, int ph, int *w, int *h)
{
    if (pw < ph) {          /* turning: landscape is coming */
        int t = pw;
        pw = ph;
        ph = t;
    }
    if (ph <= ANDROID_H) {
        *w = pw;
        *h = ph;
        return;
    }
    *h = ANDROID_H;
    *w = (int)((long long)pw * ANDROID_H / ph);
    if (*w < 640)
        *w = 640;
}
#endif

void port_window_resized(int w, int h)
{
    if (w == window_px_w && h == window_px_h)
        return;
    window_px_w = w;
    window_px_h = h;
#ifdef __ANDROID__
    virtual_size(w, h, &w, &h);
    w32_desktop_w = w;
    w32_desktop_h = h;
    port_resize(w, h);
#else
    port_resize(w / scale, h / scale);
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
#ifndef __ANDROID__    /* (there the window is the screen; the game's is scaled to it) */
        if (window_px_w != tex_w * scale || window_px_h != tex_h * scale) {
            window_px_w = tex_w * scale;
            window_px_h = tex_h * scale;
            SDL_SetWindowSize(window, window_px_w, window_px_h);
        }
#endif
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

int main(int argc, char **argv)
{
    const char *game = getenv("ENDORFUN_DIR");
    char exe_path[1200], err[256], *pref;
    int i;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--game") && i + 1 < argc)
            game = argv[++i];
        else if (!strcmp(argv[i], "--headless"))
            headless = 1;
        else if (!strcmp(argv[i], "--screenshot") && i + 1 < argc)
            shot_file = argv[++i];
        else if (!strcmp(argv[i], "--after") && i + 1 < argc)
            shot_at = (Uint32)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--press") && i + 1 < argc && add_event(EV_KEY, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc && add_event(EV_SHOT, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--click") && i + 1 < argc && add_event(EV_CLICK, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--rclick") && i + 1 < argc &&
                 add_event(EV_RCLICK, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--move") && i + 1 < argc && add_event(EV_MOVE, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--type") && i + 1 < argc && add_event(EV_TYPE, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--menu") && i + 1 < argc && add_event(EV_MENU, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--size") && i + 1 < argc && add_event(EV_SIZE, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--hold") && i + 1 < argc && add_event(EV_HOLD, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--release") && i + 1 < argc &&
                 add_event(EV_RELEASE, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--focus") && i + 1 < argc && add_event(EV_FOCUS, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--close") && i + 1 < argc && add_event(EV_CLOSE, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--quit") && i + 1 < argc && add_event(EV_QUIT, argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc)
            scale = atoi(argv[++i]) > 0 ? atoi(argv[i]) : 1;
        else {
            fprintf(stderr, "usage: %s [--game DIR] [--headless] [--screenshot FILE.bmp] "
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
    if (!game)
        game = ".";
    snprintf(exe_path, sizeof exe_path, "%s/ENDORF95.EXE", game);
    if (exe_open(exe_path, err, sizeof err)) {
        fprintf(stderr, "endorfun: %s\n", err);
        return 1;
    }
    exe_data_load();

    if (SDL_Init(SDL_INIT_EVENTS | SDL_INIT_TIMER | (headless ? 0 : SDL_INIT_VIDEO)) < 0) {
        fprintf(stderr, "endorfun: %s\n", SDL_GetError());
        return 1;
    }
    pref = SDL_GetPrefPath("Onesong", "Endorfun");
    w32_set_dirs(game, pref ? pref : ".");
    if (!headless) {
        SDL_DisplayMode dm;
        if (SDL_GetDesktopDisplayMode(0, &dm) == 0) {
#ifdef __ANDROID__
            virtual_size(dm.w, dm.h, &w32_desktop_w, &w32_desktop_h);
#else
            w32_desktop_w = dm.w / scale;
            w32_desktop_h = dm.h / scale;
            if (w32_desktop_w > 1024 || w32_desktop_h > 768) {
                w32_desktop_w = 800;
                w32_desktop_h = 600;
            }
#endif
        }
#ifdef __ANDROID__
        window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  640, 480, SDL_WINDOW_FULLSCREEN_DESKTOP);
#else
        window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  640 * scale, 480 * scale, SDL_WINDOW_RESIZABLE);
#endif
        renderer = window ? SDL_CreateRenderer(window, -1, 0) : NULL;
        if (!renderer) {
            fprintf(stderr, "endorfun: %s\n", SDL_GetError());
            return 1;
        }
    }
    start = SDL_GetTicks();
    return WinMain(w32_GetModuleHandle(NULL), NULL, "", SW_SHOWNORMAL);
}
