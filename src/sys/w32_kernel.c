/* w32_kernel.c: files, settings, memory, strings, time for the port's Win32 layer.
 *
 * The game sees two drives: C: is the game's folder (the CD or a copy of it), W: the user's
 * folder, where Endorfun.ini goes. Names are looked up in any letter case. A file the game
 * writes under C: goes to the user's folder instead, and is read from there afterwards.
 */
#include <ctype.h>
#ifdef _MSC_VER
#include <io.h>
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#else
#include <dirent.h>
#endif
#include <stdarg.h>
#include <sys/stat.h>

#include <SDL.h>

#include "w32_internal.h"
#include "exe.h"

#ifdef _MSC_VER
/* the little of dirent.h used here, on the C library's _findfirst */
struct dirent {
    char d_name[260];
};
typedef struct {
    intptr_t h;
    int first;
    struct _finddata_t fd;
    struct dirent e;
} DIR;

static DIR *opendir(const char *dir)
{
    char pat[1100];
    DIR *d = (DIR *)calloc(1, sizeof *d);

    snprintf(pat, sizeof pat, "%s/*", dir);
    d->h = _findfirst(pat, &d->fd);
    if (d->h == -1) {
        free(d);
        return NULL;
    }
    d->first = 1;
    return d;
}

static struct dirent *readdir(DIR *d)
{
    if (!d->first && _findnext(d->h, &d->fd) != 0)
        return NULL;
    d->first = 0;
    snprintf(d->e.d_name, sizeof d->e.d_name, "%s", d->fd.name);
    return &d->e;
}

static void closedir(DIR *d)
{
    _findclose(d->h);
    free(d);
}
#endif

#ifdef _WIN32
#include <direct.h>
#define make_dir(d) _mkdir(d)
#else
#define make_dir(d) mkdir(d, 0755)
#endif

static char game_dir[1024] = ".";
static char user_dir[1024] = ".";

void w32_set_dirs(const char *g, const char *u)
{
    snprintf(game_dir, sizeof game_dir, "%s", g);
    snprintf(user_dir, sizeof user_dir, "%s", u);
}

HANDLE w32_new(int type)
{
    struct w32_object *o = (struct w32_object *)calloc(1, sizeof *o);
    o->type = type;
    return o;
}

/* --- paths --------------------------------------------------------------------------------- */

/* dir/name, finding name in any letter case; the plain join when there is no match */
static void join_case(char *out, size_t n, const char *dir, const char *name)
{
    DIR *d = opendir(dir);
    struct dirent *e;

    snprintf(out, n, "%s/%s", dir, name);
    if (!d)
        return;
    while ((e = readdir(d)) != NULL)
        if (strcasecmp(e->d_name, name) == 0) {
            snprintf(out, n, "%s/%s", dir, e->d_name);
            break;
        }
    closedir(d);
}

static void resolve(char *out, size_t n, const char *root, const char *rest)
{
    char part[256], cur[1024];
    const char *p = rest;

    snprintf(cur, sizeof cur, "%s", root);
    while (*p) {
        size_t k = 0;
        while (*p == '\\' || *p == '/')
            p++;
        while (*p && *p != '\\' && *p != '/' && k < sizeof part - 1)
            part[k++] = *p++;
        part[k] = 0;
        if (k) {
            char next[1024];
            join_case(next, sizeof next, cur, part);
            snprintf(cur, sizeof cur, "%s", next);
        }
    }
    snprintf(out, n, "%s", cur);
}

static int exists(const char *p)
{
    struct stat st;
    return stat(p, &st) == 0;
}

const char *w32_path(const char *win, int for_write)
{
    static char buf[4][1024];
    static int which;
    char *out = buf[which++ & 3];

    if ((win[0] == 'C' || win[0] == 'c') && win[1] == ':') {
        char user[1024];
        resolve(user, sizeof user, user_dir, win + 2);
        if (for_write || exists(user)) {
            snprintf(out, 1024, "%s", user);
            return out;
        }
        resolve(out, 1024, game_dir, win + 2);
    } else if ((win[0] == 'W' || win[0] == 'w') && win[1] == ':') {
        resolve(out, 1024, user_dir, win + 2);
    } else {
        resolve(out, 1024, ".", win);
    }
    return out;
}

static int wildmatch(const char *pat, const char *s)
{
    if (!*pat)
        return !*s;
    if (*pat == '*')
        return wildmatch(pat + 1, s) || (*s && wildmatch(pat, s + 1));
    if (!*s)
        return 0;
    if (*pat == '?' || toupper((unsigned char)*pat) == toupper((unsigned char)*s))
        return wildmatch(pat + 1, s + 1);
    return 0;
}

static int cmpstr(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/* the files matching a pattern like C:\ELVRL\*.elv, upper case and sorted */
int w32_list_dir(const char *winpattern, char ***names)
{
    char dirwin[1024], dir[1024];
    const char *slash = strrchr(winpattern, '\\'), *pat;
    DIR *d;
    struct dirent *e;
    int n = 0, cap = 16, k;

    *names = (char **)malloc(cap * sizeof(char *));
    if (!slash)
        return 0;
    snprintf(dirwin, sizeof dirwin, "%.*s", (int)(slash - winpattern), winpattern);
    pat = slash + 1;
    snprintf(dir, sizeof dir, "%s", w32_path(dirwin, 0));
    d = opendir(dir);
    if (!d)
        return 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.' || !wildmatch(pat, e->d_name))
            continue;
        if (n == cap)
            *names = (char **)realloc(*names, (cap *= 2) * sizeof(char *));
        (*names)[n] = strdup(e->d_name);
        for (k = 0; (*names)[n][k]; k++)
            (*names)[n][k] = (char)toupper((unsigned char)(*names)[n][k]);
        n++;
    }
    closedir(d);
    qsort(*names, n, sizeof(char *), cmpstr);
    return n;
}

DWORD w32_GetFileAttributes(LPCSTR name)
{
    struct stat st;

    if (stat(w32_path(name, 0), &st) != 0)
        return (DWORD)-1;
    return S_ISDIR(st.st_mode) ? 0x10 : 0x20;
}

DWORD w32_GetModuleFileName(HINSTANCE inst, LPSTR buf, DWORD n)
{
    (void)inst;
    snprintf(buf, n, "C:\\ENDORF95.EXE");
    return (DWORD)strlen(buf);
}

UINT w32_GetWindowsDirectory(LPSTR buf, UINT n)
{
    snprintf(buf, n, "W:");
    return (UINT)strlen(buf);
}

HMODULE w32_GetModuleHandle(LPCSTR name)
{
    static HMODULE inst;
    (void)name;
    if (!inst)
        inst = w32_new(OBJ_INSTANCE);
    return inst;
}

/* --- files --------------------------------------------------------------------------------- */

#define MAX_FILES 64
static FILE *files[MAX_FILES];

static HFILE add_file(FILE *f)
{
    int i;

    if (!f)
        return HFILE_ERROR;
    for (i = 0; i < MAX_FILES; i++)
        if (!files[i]) {
            files[i] = f;
            return i + 3;
        }
    fclose(f);
    return HFILE_ERROR;
}

static FILE *get_file(HFILE h)
{
    if (h < 3 || h >= MAX_FILES + 3)
        return NULL;
    return files[h - 3];
}

HFILE w32__lopen(LPCSTR name, int mode)
{
    const char *m = (mode & 3) == OF_READ ? "rb" : "r+b";
    return add_file(fopen(w32_path(name, (mode & 3) != OF_READ), m));
}

HFILE w32__lcreat(LPCSTR name, int attr)
{
    const char *p = w32_path(name, 1);
    char dir[1024], *s;

    (void)attr;
    snprintf(dir, sizeof dir, "%s", p);
    s = strrchr(dir, '/');
    if (s) {
        *s = 0;
        /* the folders a file under C: needs in the user's folder */
        for (s = dir + 1; *s; s++)
            if (*s == '/') {
                *s = 0;
                make_dir(dir);
                *s = '/';
            }
        make_dir(dir);
    }
    return add_file(fopen(p, "w+b"));
}

int w32__lclose(HFILE h)
{
    FILE *f = get_file(h);

    if (!f)
        return HFILE_ERROR;
    fclose(f);
    files[h - 3] = NULL;
    return 0;
}

UINT w32__lread(HFILE h, void *buf, UINT n)
{
    FILE *f = get_file(h);
    return f ? (UINT)fread(buf, 1, n, f) : (UINT)HFILE_ERROR;
}

UINT w32__lwrite(HFILE h, const void *buf, UINT n)
{
    FILE *f = get_file(h);
    return f ? (UINT)fwrite(buf, 1, n, f) : (UINT)HFILE_ERROR;
}

LONG w32__hread(HFILE h, void *buf, LONG n) { return (LONG)w32__lread(h, buf, (UINT)n); }
LONG w32__hwrite(HFILE h, const void *buf, LONG n) { return (LONG)w32__lwrite(h, buf, (UINT)n); }

LONG w32__llseek(HFILE h, LONG off, int origin)
{
    FILE *f = get_file(h);

    if (!f || fseek(f, off, origin) != 0)
        return HFILE_ERROR;
    return (LONG)ftell(f);
}

HFILE w32_OpenFile(LPCSTR name, OFSTRUCT *of, UINT mode)
{
    const char *p = w32_path(name, (mode & 3) != OF_READ);

    if (of)
        snprintf(of->szPathName, sizeof of->szPathName, "%s", name);
    if (mode & OF_EXIST)
        return exists(p) ? 1 : HFILE_ERROR;
    if (mode & OF_CREATE)
        return w32__lcreat(name, 0);
    return w32__lopen(name, (int)mode);
}

/* --- INI files ----------------------------------------------------------------------------- */

static char *read_all(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    char *s;

    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    s = (char *)malloc(n + 1);
    n = (long)fread(s, 1, n, f);
    s[n] = 0;
    fclose(f);
    return s;
}

/* finds key in section; the value's start and end, or 0 */
static int ini_find(const char *text, const char *sect, const char *key, const char **vs,
                    const char **ve, const char **sect_end)
{
    const char *p = text;
    int in = 0;

    *sect_end = NULL;
    while (p && *p) {
        const char *eol = strchr(p, '\n'), *q = p;
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        while (q < p + len && (*q == ' ' || *q == '\t'))
            q++;
        if (*q == '[') {
            if (in && !*sect_end)
                *sect_end = p;
            in = strncasecmp(q + 1, sect, strlen(sect)) == 0 && q[1 + strlen(sect)] == ']';
        } else if (in && key) {
            size_t kl = strlen(key);
            if (strncasecmp(q, key, kl) == 0) {
                const char *r = q + kl;
                while (*r == ' ' || *r == '\t')
                    r++;
                if (*r == '=') {
                    r++;
                    *vs = r;
                    *ve = p + len;
                    while (*ve > r && ((*ve)[-1] == '\r' || (*ve)[-1] == ' '))
                        (*ve)--;
                    return 1;
                }
            }
        }
        p = eol ? eol + 1 : NULL;
    }
    if (in && !*sect_end)
        *sect_end = text + strlen(text);
    return 0;
}

DWORD w32_GetPrivateProfileString(LPCSTR sect, LPCSTR key, LPCSTR def, LPSTR out, DWORD n,
                                  LPCSTR file)
{
    char *text = read_all(w32_path(file, 0));
    const char *vs, *ve, *se;

    if (text && ini_find(text, sect, key, &vs, &ve, &se))
        snprintf(out, n, "%.*s", (int)(ve - vs), vs);
    else if (sect && key && !strcasecmp(sect, "Options") && !strcasecmp(key, "Install Directory"))
        /* written by the CD's setup on Windows; the game keeps the High Scores and Best Times
         * there, and without it keeps none. The port's is the user's folder. */
        snprintf(out, n, "W:");
    else
        snprintf(out, n, "%s", def ? def : "");
    free(text);
    return (DWORD)strlen(out);
}

UINT w32_GetPrivateProfileInt(LPCSTR sect, LPCSTR key, int def, LPCSTR file)
{
    char buf[32];

    w32_GetPrivateProfileString(sect, key, "", buf, sizeof buf, file);
    return buf[0] ? (UINT)atoi(buf) : (UINT)def;
}

BOOL w32_WritePrivateProfileString(LPCSTR sect, LPCSTR key, LPCSTR value, LPCSTR file)
{
    const char *path = w32_path(file, 1);
    char *text = read_all(path), *out;
    const char *vs, *ve, *se;
    FILE *f;

    if (!text)
        text = strdup("");
    out = (char *)malloc(strlen(text) + strlen(sect) + strlen(key) + strlen(value) + 16);
    if (ini_find(text, sect, key, &vs, &ve, &se))
        sprintf(out, "%.*s%s%s", (int)(vs - text), text, value, ve);
    else if (se)
        sprintf(out, "%.*s%s=%s\r\n%s", (int)(se - text), text, key, value, se);
    else
        sprintf(out, "%s[%s]\r\n%s=%s\r\n", text, sect, key, value);
    f = fopen(path, "wb");
    if (f) {
        fputs(out, f);
        fclose(f);
    }
    free(text);
    free(out);
    return f != NULL;
}

/* --- memory: a handle is the block's address; its size is kept before it ------------------ *
 * The game works out some sizes for 32-bit pointers (the WindowsMAKER runtime's list of modeless
 * dialogs: 8 bytes an entry), so where pointers are wider every block gets room for that much
 * more: twice the bytes asked for. GlobalSize still answers the size asked for. */
#define ROOM(n) ((size_t)(n) * (sizeof(void *) > 4 ? 2 : 1) + 16)

HGLOBAL w32_GlobalAlloc(UINT flags, DWORD n)
{
    size_t *p = (size_t *)calloc(1, ROOM(n));
    (void)flags;
    if (!p)
        return NULL;
    p[0] = n;
    return (HGLOBAL)((char *)p + 16);
}

HGLOBAL w32_GlobalFree(HGLOBAL h)
{
    if (h)
        free((char *)h - 16);
    return NULL;
}

HGLOBAL w32_GlobalReAlloc(HGLOBAL h, DWORD n, UINT flags)
{
    size_t *p;

    (void)flags;
    if (!h)
        return w32_GlobalAlloc(flags, n);
    p = (size_t *)realloc((char *)h - 16, ROOM(n));
    if (!p)
        return NULL;
    p[0] = n;
    return (HGLOBAL)((char *)p + 16);
}

DWORD w32_GlobalSize(HGLOBAL h) { return h ? (DWORD) * (size_t *)((char *)h - 16) : 0; }
void *w32_GlobalLock(HGLOBAL h) { return (void *)h; }
BOOL w32_GlobalUnlock(HGLOBAL h) { (void)h; return TRUE; }
HGLOBAL w32_GlobalHandle(const void *p) { return (HGLOBAL)p; }
HANDLE w32_LocalAlloc(UINT flags, UINT n) { return w32_GlobalAlloc(flags, n); }
HANDLE w32_LocalFree(HANDLE h) { return w32_GlobalFree(h); }

/* --- resources ----------------------------------------------------------------------------- */

HRSRC w32_FindResource(HMODULE mod, LPCSTR name, LPCSTR type)
{
    uint32_t size;
    const void *p = exe_resource(type, name, &size);
    HRSRC r;

    (void)mod;
    if (!p)
        return NULL;
    r = w32_new(OBJ_RSRC);
    r->u.rsrc.data = p;
    r->u.rsrc.size = size;
    return r;
}

HGLOBAL w32_LoadResource(HMODULE mod, HRSRC r)
{
    (void)mod;
    return r ? (HGLOBAL)r->u.rsrc.data : NULL;
}

void *w32_LockResource(HGLOBAL h) { return (void *)h; }

int w32_LoadString(HINSTANCE inst, UINT id, LPSTR buf, int n)
{
    (void)inst;
    return exe_string(id, buf, n);
}

/* --- strings and time ---------------------------------------------------------------------- */

LPSTR w32_lstrcpy(LPSTR d, LPCSTR s) { return strcpy(d, s); }
int w32_lstrlen(LPCSTR s) { return s ? (int)strlen(s) : 0; }
int w32_lstrcmpi(LPCSTR a, LPCSTR b) { return strcasecmp(a, b); }

int w32_wsprintf(LPSTR buf, LPCSTR fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsprintf(buf, fmt, ap);
    va_end(ap);
    return n;
}

char *w32_itoa(int v, char *buf, int radix)
{
    if (radix == 16)
        sprintf(buf, "%x", (unsigned)v);
    else
        sprintf(buf, "%d", v);
    return buf;
}

DWORD w32_timeGetTime(void)
{
    return SDL_GetTicks();
}

LPSTR w32_lstrcat(LPSTR d, LPCSTR s) { return strcat(d, s); }

int w32_MulDiv(int a, int b, int c)
{
    long long v;

    if (!c)
        return -1;
    v = (long long)a * b;
    /* rounded, as Windows does */
    v = (v >= 0) == (c > 0) ? (v + (c > 0 ? c : -c) / 2) / c : (v - (c > 0 ? c : -c) / 2) / c;
    return (int)v;
}

DWORD w32_SizeofResource(HMODULE mod, HRSRC r)
{
    (void)mod;
    return r ? r->u.rsrc.size : 0;
}

/* Microsoft C's rand: the game scales it by 32768 */
static unsigned long rand_state = 1;

void w32_srand(unsigned seed) { rand_state = seed; }

int w32_rand(void)
{
    rand_state = rand_state * 214013UL + 2531011UL;
    return (int)((rand_state >> 16) & 0x7fff);
}
