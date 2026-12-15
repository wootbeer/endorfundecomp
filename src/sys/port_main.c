/* port_main.c: the port's main. Finds the game's files, checks ENDORF95.EXE, opens the SDL
 * window and runs the game's own WinMain. The game draws into one 8-bit screen with a
 * hardware palette (w32_gdi.c); this file shows it.
 *
 *   endorfun [--game DIR] [--headless] [--screenshot FILE.bmp] [--after MS] [--scale N]
 *            [--press KEY@MS]...
 *
 * DIR holds the game's files (the CD's contents); ENDORFUN_DIR is used when --game is not
 * given, else the current folder. --screenshot saves the screen after MS milliseconds (default
 * 3000) and quits: with --headless no window is opened, for testing without a display.
 * --press presses a key (F1-F12, LEFT, RIGHT, UP, DOWN, RETURN, ESCAPE, SPACE, or a letter or
 * digit) MS milliseconds after the start, for tests.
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

#define MAX_PRESSES 32
static struct { WPARAM vk; Uint32 at; int done; } presses[MAX_PRESSES];
static int npresses;

static int add_press(const char *arg)
{
    static const struct { const char *name; WPARAM vk; } names[] = {
        {"LEFT", VK_LEFT}, {"RIGHT", VK_RIGHT}, {"UP", VK_UP}, {"DOWN", VK_DOWN},
        {"RETURN", VK_RETURN}, {"ESCAPE", VK_ESCAPE}, {"SPACE", VK_SPACE}};
    const char *at = strchr(arg, '@');
    size_t len, i;
    WPARAM vk = 0;

    if (!at || npresses == MAX_PRESSES)
        return 0;
    len = (size_t)(at - arg);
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
    presses[npresses].vk = vk;
    presses[npresses].at = (Uint32)atoi(at + 1);
    npresses++;
    return 1;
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
        SDL_SetWindowSize(window, tex_w * scale, tex_h * scale);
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

    for (i = 0; i < npresses; i++)
        if (!presses[i].done && SDL_GetTicks() - start >= presses[i].at) {
            presses[i].done = 1;
            fprintf(stderr, "endorfun: pressing key 0x%02x\n", (unsigned)presses[i].vk);
            w32_post_key(presses[i].vk, 1);
            w32_post_key(presses[i].vk, 0);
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
        else if (!strcmp(argv[i], "--press") && i + 1 < argc && add_press(argv[i + 1]))
            i++;
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc)
            scale = atoi(argv[++i]) > 0 ? atoi(argv[i]) : 1;
        else {
            fprintf(stderr, "usage: %s [--game DIR] [--headless] [--screenshot FILE.bmp] "
                            "[--after MS] [--scale N] [--press KEY@MS]...\n", argv[0]);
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
            w32_desktop_w = dm.w / scale;
            w32_desktop_h = dm.h / scale;
            if (w32_desktop_w > 1024 || w32_desktop_h > 768) {
                w32_desktop_w = 800;
                w32_desktop_h = 600;
            }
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
