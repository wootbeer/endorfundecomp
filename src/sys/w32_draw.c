/* w32_draw.c: the port's drawing: device contexts, clipping, lines, rectangles, blits, icons
 * and text.
 *
 * A DC draws into the 8-bit screen buffer (window DCs, clipped to the window and to the windows
 * above it through the owner map) or into a bitmap (memory DCs). Text is drawn with the
 * public-domain 8 x 8 font in font8x8.c, doubled in height for the System font's 16-pixel
 * lines and spaced by each glyph's width.
 */
#include "w32_internal.h"
#include "exe.h"

typedef struct Target {
    BYTE *pix;
    int stride, height, bottom_up;
    int ox, oy;                /* the DC's origin in the target */
    RECT clip;                 /* in target pixels */
    const BYTE *owner;         /* screen DCs of windows: the owner map */
    BYTE allowed[256];
} Target;

static int target(HDC dc, Target *t)
{
    HWND h;

    memset(t, 0, sizeof *t);
    if (!dc)
        return 0;
    if (!dc->u.dc.hwnd && dc->u.dc.bitmap) {
        HBITMAP b = dc->u.dc.bitmap;
        if (b->u.bmp.bpp != 8 || !b->u.bmp.bits)
            return 0;
        t->pix = b->u.bmp.bits;
        t->stride = (b->u.bmp.width + 3) & ~3;
        t->height = b->u.bmp.height;
        t->bottom_up = 1;
        t->clip.right = b->u.bmp.width;
        t->clip.bottom = b->u.bmp.height;
        return 1;
    }
    if (!w32_screen)
        return 0;
    t->pix = w32_screen;
    t->stride = w32_screen_w;
    t->height = w32_screen_h;
    h = dc->u.dc.hwnd;
    if (!h) {
        t->clip.right = w32_screen_w;
        t->clip.bottom = w32_screen_h;
        return 1;
    }
    if (!w32_IsWindow(h))
        return 0;
    if (dc->u.dc.whole)
        w32_window_rect_buffer(h, &t->clip);
    else
        w32_client_rect_screen(h, &t->clip);
    t->ox = t->clip.left;
    t->oy = t->clip.top;
    if (t->clip.left < 0) t->clip.left = 0;
    if (t->clip.top < 0) t->clip.top = 0;
    if (t->clip.right > w32_screen_w) t->clip.right = w32_screen_w;
    if (t->clip.bottom > w32_screen_h) t->clip.bottom = w32_screen_h;
    t->owner = w32_owner_map();
    w32_dc_slots(dc, t->allowed);
    w32_screen_dirty = 1;
    return 1;
}

static BYTE *at(Target *t, int x, int y)
{
    x += t->ox;
    y += t->oy;
    if (x < t->clip.left || y < t->clip.top || x >= t->clip.right || y >= t->clip.bottom)
        return NULL;
    if (t->owner && !t->allowed[t->owner[(size_t)y * w32_screen_w + x]])
        return NULL;
    if (t->bottom_up)
        y = t->height - 1 - y;
    return t->pix + (size_t)y * t->stride + x;
}

/* the screen buffer and bitmaps hold hardware palette indices */
static BYTE index_of(HDC dc, COLORREF c)
{
    (void)dc;
    if ((c >> 24) == 1) /* PALETTEINDEX */
        return (BYTE)c;
    return w32_nearest(c);
}

/* --- device contexts ----------------------------------------------------------------------- */

HDC w32_new_dc(HWND hwnd)
{
    HDC dc = w32_new(OBJ_DC);

    dc->u.dc.hwnd = hwnd;
    dc->u.dc.text = RGB(0, 0, 0);
    dc->u.dc.bk = RGB(255, 255, 255);
    dc->u.dc.bkmode = OPAQUE;
    dc->u.dc.brush = w32_GetStockObject(WHITE_BRUSH);
    dc->u.dc.pen = w32_GetStockObject(BLACK_PEN);
    if (hwnd && hwnd->u.win.font)
        dc->u.dc.font = hwnd->u.win.font;
    return dc;
}

HDC w32_GetDC(HWND hwnd) { return w32_new_dc(hwnd); }

HDC w32_GetWindowDC(HWND hwnd)
{
    HDC dc = w32_new_dc(hwnd);
    dc->u.dc.whole = 1;
    return dc;
}

int w32_ReleaseDC(HWND hwnd, HDC dc)
{
    (void)hwnd;
    free(dc);
    return 1;
}

HDC w32_CreateCompatibleDC(HDC dc)
{
    (void)dc;
    return w32_new_dc(NULL);
}

BOOL w32_DeleteDC(HDC dc)
{
    free(dc);
    return TRUE;
}

HGDIOBJ w32_SelectObject(HDC dc, HGDIOBJ o)
{
    HGDIOBJ old = NULL;

    if (!dc || !o)
        return NULL;
    switch (o->type) {
    case OBJ_BITMAP:
        old = dc->u.dc.bitmap;
        dc->u.dc.bitmap = o;
        break;
    case OBJ_BRUSH:
        old = dc->u.dc.brush;
        dc->u.dc.brush = o;
        break;
    case OBJ_PEN:
        old = dc->u.dc.pen;
        dc->u.dc.pen = o;
        break;
    case OBJ_FONT:
        old = dc->u.dc.font;
        dc->u.dc.font = o;
        if (!old)
            old = w32_GetStockObject(SYSTEM_FONT);
        break;
    case OBJ_PALETTE:
        old = dc->u.dc.palette;
        dc->u.dc.palette = o;
        break;
    }
    return old;
}

COLORREF w32_SetBkColor(HDC dc, COLORREF c)
{
    COLORREF old = dc->u.dc.bk;
    dc->u.dc.bk = c;
    return old;
}

int w32_SetMapMode(HDC dc, int mode)
{
    (void)dc;
    (void)mode;
    return MM_TEXT;
}

BOOL w32_GetBrushOrgEx(HDC dc, POINT *p)
{
    (void)dc;
    if (p)
        p->x = p->y = 0;
    return TRUE;
}

BOOL w32_SetBrushOrgEx(HDC dc, int x, int y, POINT *old)
{
    (void)dc, (void)x, (void)y;
    if (old)
        old->x = old->y = 0;
    return TRUE;
}

HPEN w32_CreatePen(int style, int width, COLORREF c)
{
    HPEN p = w32_new(OBJ_PEN);
    p->u.pen.style = style;
    p->u.pen.width = width;
    p->u.pen.colour = c;
    return p;
}

HBRUSH w32_CreatePatternBrush(HBITMAP bmp)
{
    HBRUSH b = w32_new(OBJ_BRUSH);
    b->u.brush.colour = RGB(192, 192, 192);
    b->u.brush.pattern = bmp;
    return b;
}

HFONT w32_CreateFont(int height, int width, int esc, int orient, int weight, DWORD italic,
                     DWORD underline, DWORD strike, DWORD charset, DWORD out, DWORD clip,
                     DWORD quality, DWORD pitch, LPCSTR face)
{
    HFONT f = w32_new(OBJ_FONT);

    (void)width, (void)esc, (void)orient, (void)italic, (void)underline, (void)strike;
    (void)charset, (void)out, (void)clip, (void)quality, (void)pitch, (void)face;
    f->u.font.height = height;
    f->u.font.weight = weight;
    return f;
}

/* --- filling ------------------------------------------------------------------------------- */

static void fill_index(HDC dc, const RECT *r, BYTE c)
{
    Target t;
    int x, y;

    if (!target(dc, &t))
        return;
    for (y = r->top; y < r->bottom; y++)
        for (x = r->left; x < r->right; x++) {
            BYTE *p = at(&t, x, y);
            if (p)
                *p = c;
        }
}

void w32_fill(HDC dc, const RECT *r, COLORREF c) { fill_index(dc, r, index_of(dc, c)); }

static void fill_brush(HDC dc, const RECT *r, HBRUSH b, int invert)
{
    Target t;
    int x, y;
    HBITMAP pat;
    BYTE c;

    if (!b || b->u.brush.null || !target(dc, &t))
        return;
    pat = b->u.brush.pattern;
    if (pat && (pat->u.bmp.bpp != 8 || !pat->u.bmp.bits || pat->u.bmp.width <= 0))
        pat = NULL;
    c = index_of(dc, b->u.brush.colour);
    for (y = r->top; y < r->bottom; y++)
        for (x = r->left; x < r->right; x++) {
            BYTE *p = at(&t, x, y), v = c;
            if (!p)
                continue;
            if (pat) {
                int px = (x + t.ox) % pat->u.bmp.width, py = (y + t.oy) % pat->u.bmp.height;
                int stride = (pat->u.bmp.width + 3) & ~3;
                v = pat->u.bmp.bits[(size_t)(pat->u.bmp.height - 1 - py) * stride + px];
            }
            *p = invert ? (BYTE)(*p ^ v) : v;
        }
}

int w32_FillRect(HDC dc, const RECT *r, HBRUSH b)
{
    fill_brush(dc, r, b, 0);
    return 1;
}

static void invert(HDC dc, const RECT *r)
{
    Target t;
    int x, y;

    if (!target(dc, &t))
        return;
    for (y = r->top; y < r->bottom; y++)
        for (x = r->left; x < r->right; x++) {
            BYTE *p = at(&t, x, y);
            if (p)
                *p = (BYTE)~*p; /* the static colours are placed so that this inverts them */
        }
}

BOOL w32_InvertRect(HDC dc, const RECT *r)
{
    invert(dc, r);
    return TRUE;
}

BOOL w32_PatBlt(HDC dc, int x, int y, int w, int h, DWORD rop)
{
    RECT r;

    r.left = w < 0 ? x + w : x;
    r.right = w < 0 ? x : x + w;
    r.top = h < 0 ? y + h : y;
    r.bottom = h < 0 ? y : y + h;
    switch (rop) {
    case PATCOPY: fill_brush(dc, &r, dc->u.dc.brush, 0); break;
    case PATINVERT: fill_brush(dc, &r, dc->u.dc.brush, 1); break;
    case DSTINVERT: invert(dc, &r); break;
    case BLACKNESS: w32_fill(dc, &r, RGB(0, 0, 0)); break;
    case WHITENESS: w32_fill(dc, &r, RGB(255, 255, 255)); break;
    }
    return TRUE;
}

BOOL w32_FrameRect(HDC dc, const RECT *r, HBRUSH b)
{
    RECT e;

    e = *r;
    e.bottom = e.top + 1;
    fill_brush(dc, &e, b, 0);
    e = *r;
    e.top = e.bottom - 1;
    fill_brush(dc, &e, b, 0);
    e = *r;
    e.right = e.left + 1;
    fill_brush(dc, &e, b, 0);
    e = *r;
    e.left = e.right - 1;
    fill_brush(dc, &e, b, 0);
    return TRUE;
}

BOOL w32_DrawFocusRect(HDC dc, const RECT *r)
{
    Target t;
    int x, y;

    if (!target(dc, &t))
        return FALSE;
    for (x = r->left; x < r->right; x += 2) {
        BYTE *p = at(&t, x, r->top), *q = at(&t, x, r->bottom - 1);
        if (p) *p = (BYTE)~*p;
        if (q && r->bottom - 1 > r->top) *q = (BYTE)~*q;
    }
    for (y = r->top + 2; y < r->bottom - 1; y += 2) {
        BYTE *p = at(&t, r->left, y), *q = at(&t, r->right - 1, y);
        if (p) *p = (BYTE)~*p;
        if (q && r->right - 1 > r->left) *q = (BYTE)~*q;
    }
    return TRUE;
}

COLORREF w32_SetPixel(HDC dc, int x, int y, COLORREF c)
{
    Target t;
    BYTE *p;

    if (target(dc, &t) && (p = at(&t, x, y)) != NULL)
        *p = index_of(dc, c);
    return c;
}

/* --- lines --------------------------------------------------------------------------------- */

BOOL w32_MoveToEx(HDC dc, int x, int y, POINT *old)
{
    if (old) {
        old->x = dc->u.dc.x;
        old->y = dc->u.dc.y;
    }
    dc->u.dc.x = x;
    dc->u.dc.y = y;
    return TRUE;
}

/* from the current position to (x, y), the last point not drawn */
BOOL w32_LineTo(HDC dc, int x1, int y1)
{
    Target t;
    HPEN pen = dc->u.dc.pen;
    int x0 = dc->u.dc.x, y0 = dc->u.dc.y;
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    BYTE c;

    dc->u.dc.x = x1;
    dc->u.dc.y = y1;
    if ((pen && pen->u.pen.style == PS_NULL) || !target(dc, &t))
        return TRUE;
    c = index_of(dc, pen ? pen->u.pen.colour : 0);
    while (x0 != x1 || y0 != y1) {
        BYTE *p = at(&t, x0, y0);
        int e2 = 2 * err;
        if (p)
            *p = c;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
    return TRUE;
}

BOOL w32_Rectangle(HDC dc, int l, int t, int r, int b)
{
    RECT in;
    HPEN pen = dc->u.dc.pen;

    in.left = l + 1;
    in.top = t + 1;
    in.right = r - 1;
    in.bottom = b - 1;
    fill_brush(dc, &in, dc->u.dc.brush, 0);
    if (!pen || pen->u.pen.style != PS_NULL) {
        w32_MoveToEx(dc, l, t, NULL);
        w32_LineTo(dc, r - 1, t);
        w32_LineTo(dc, r - 1, b - 1);
        w32_LineTo(dc, l, b - 1);
        w32_LineTo(dc, l, t);
    }
    return TRUE;
}

/* --- blits --------------------------------------------------------------------------------- */

int w32_StretchDIBits(HDC dc, int xd, int yd, int wd, int hd, int xs, int ys, int ws, int hs,
                      const void *bits, const BITMAPINFO *bi, UINT usage, DWORD rop)
{
    const BITMAPINFOHEADER *h;
    BYTE map[256];
    Target t;
    int x, y, i, stride, height, ncol;

    (void)rop;
    if (!bits || !bi)
        return 0;
    h = &bi->bmiHeader;
    if (h->biBitCount != 8 || wd <= 0 || hd <= 0 || ws <= 0 || hs <= 0 || !target(dc, &t))
        return 0;
    ncol = h->biClrUsed ? (int)h->biClrUsed : 256;
    for (i = 0; i < 256; i++) {
        if (i >= ncol)
            map[i] = 0;
        else if (usage == DIB_PAL_COLORS) {
            WORD k = ((const WORD *)bi->bmiColors)[i];
            map[i] = (BYTE)k; /* identity palettes: palette entry k is hardware entry k */
        } else if (usage == DIB_PAL_INDICES)
            map[i] = (BYTE)i;
        else {
            const RGBQUAD *q = &bi->bmiColors[i];
            map[i] = w32_nearest(RGB(q->rgbRed, q->rgbGreen, q->rgbBlue));
        }
    }
    stride = (h->biWidth + 3) & ~3;
    height = h->biHeight < 0 ? -h->biHeight : h->biHeight;
    for (y = 0; y < hd; y++) {
        int sy = ys + hs - 1 - (y * hs / hd); /* DIB rows go up from ys */
        const BYTE *row;
        if (sy < 0 || sy >= height)
            continue;
        row = (const BYTE *)bits + (size_t)(h->biHeight < 0 ? height - 1 - sy : sy) * stride;
        for (x = 0; x < wd; x++) {
            int sx = xs + x * ws / wd;
            BYTE *p;
            if (sx < 0 || sx >= h->biWidth)
                continue;
            p = at(&t, xd + x, yd + y);
            if (p)
                *p = map[row[sx]];
        }
    }
    return hd;
}

int w32_SetDIBitsToDevice(HDC dc, int xd, int yd, DWORD w, DWORD h, int xs, int ys, UINT start,
                          UINT lines, const void *bits, const BITMAPINFO *bi, UINT usage);

/* from a memory DC's 8-bit bitmap or from a window */
static int source_pixel(HDC s, Target *st, int x, int y, BYTE *v)
{
    BYTE *p;
    Target copy = *st;

    (void)s;
    copy.owner = NULL; /* reading: no clipping by windows above */
    p = at(&copy, x, y);
    if (!p)
        return 0;
    *v = *p;
    return 1;
}

BOOL w32_StretchBlt(HDC d, int x, int y, int w, int h, HDC s, int xs, int ys, int ws, int hs,
                    DWORD rop)
{
    Target dt, st;
    int i, j;

    if (w <= 0 || h <= 0 || ws <= 0 || hs <= 0)
        return FALSE;
    if (!s) {
        return w32_PatBlt(d, x, y, w, h, rop);
    }
    if (!target(d, &dt) || !target(s, &st))
        return FALSE;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            BYTE v, *p = at(&dt, x + i, y + j);
            if (!p || !source_pixel(s, &st, xs + i * ws / w, ys + j * hs / h, &v))
                continue;
            switch (rop) {
            case NOTSRCCOPY: *p = (BYTE)~v; break;
            case SRCINVERT: *p ^= v; break;
            case SRCAND: *p &= v; break;
            case SRCPAINT: *p |= v; break;
            default: *p = v; break;
            }
        }
    return TRUE;
}

BOOL w32_BitBlt(HDC d, int x, int y, int w, int h, HDC s, int xs, int ys, DWORD rop)
{
    return w32_StretchBlt(d, x, y, w, h, s, xs, ys, w, h, rop);
}

/* The program has no BITMAP resources: LoadBitmap finds none, as Windows would */
HBITMAP w32_LoadBitmap(HINSTANCE inst, LPCSTR name)
{
    uint32_t size;
    const BITMAPINFOHEADER *h;
    HBITMAP b;
    int ncol, stride, y;
    const BYTE *bits;

    (void)inst;
    h = (const BITMAPINFOHEADER *)exe_resource(RT_BITMAP, name, &size);
    if (!h || h->biBitCount != 8)
        return NULL;
    ncol = h->biClrUsed ? (int)h->biClrUsed : 256;
    bits = (const BYTE *)h + h->biSize + ncol * 4;
    b = w32_CreateBitmap(h->biWidth, h->biHeight, 1, 8, NULL);
    stride = (h->biWidth + 3) & ~3;
    for (y = 0; y < h->biHeight * stride; y++) {
        const RGBQUAD *q = (const RGBQUAD *)((const BYTE *)h + h->biSize) + bits[y];
        b->u.bmp.bits[y] = w32_nearest(RGB(q->rgbRed, q->rgbGreen, q->rgbBlue));
    }
    return b;
}

/* --- icons --------------------------------------------------------------------------------- */

#define RT_ICON_ MAKEINTRESOURCE(3)
#define RT_GROUP_ICON_ MAKEINTRESOURCE(14)

HICON w32_LoadIcon(HINSTANCE inst, LPCSTR name)
{
    uint32_t size, isize;
    const BYTE *g;
    HICON icon = w32_new(OBJ_ICON);
    int n, i, best = -1, bestw = 0;

    if (!inst || !name)
        return icon; /* the system's icons: none */
    g = (const BYTE *)exe_resource(RT_GROUP_ICON_, name, &size);
    if (!g || size < 6)
        return icon;
    n = g[4] | g[5] << 8;
    for (i = 0; i < n && 6 + 14 * (i + 1) <= (int)size; i++) {
        const BYTE *e = g + 6 + 14 * i;
        int w = e[0] ? e[0] : 256, bpp = e[6] | e[7] << 8;
        /* the 32 x 32 one, as many colours as there are */
        int score = (w == 32 ? 1000 : w) + bpp;
        if (score > bestw) {
            bestw = score;
            best = i;
        }
    }
    if (best >= 0) {
        const BYTE *e = g + 6 + 14 * best;
        unsigned id = e[12] | e[13] << 8;
        icon->u.rsrc.data = exe_resource(RT_ICON_, MAKEINTRESOURCE(id), &isize);
        icon->u.rsrc.size = isize;
    }
    return icon;
}

BOOL w32_DrawIcon(HDC dc, int x, int y, HICON icon)
{
    const BITMAPINFOHEADER *h;
    const RGBQUAD *pal;
    const BYTE *xor_bits, *and_bits;
    int w, ht, bpp, ncol, xstride, astride, i, j;
    Target t;
    BYTE map[256];

    if (!icon || icon->type != OBJ_ICON || !icon->u.rsrc.data || !target(dc, &t))
        return FALSE;
    h = (const BITMAPINFOHEADER *)icon->u.rsrc.data;
    w = h->biWidth;
    ht = h->biHeight / 2;
    bpp = h->biBitCount;
    if (bpp != 1 && bpp != 4 && bpp != 8)
        return FALSE;
    ncol = h->biClrUsed ? (int)h->biClrUsed : 1 << bpp;
    pal = (const RGBQUAD *)((const BYTE *)h + h->biSize);
    for (i = 0; i < ncol && i < 256; i++)
        map[i] = w32_nearest(RGB(pal[i].rgbRed, pal[i].rgbGreen, pal[i].rgbBlue));
    xor_bits = (const BYTE *)(pal + ncol);
    xstride = ((w * bpp + 31) / 32) * 4;
    astride = ((w + 31) / 32) * 4;
    and_bits = xor_bits + xstride * ht;
    for (j = 0; j < ht; j++) {
        const BYTE *xr = xor_bits + (size_t)(ht - 1 - j) * xstride;
        const BYTE *ar = and_bits + (size_t)(ht - 1 - j) * astride;
        for (i = 0; i < w; i++) {
            int v;
            BYTE *p;
            if (ar[i >> 3] & (0x80 >> (i & 7)))
                continue; /* transparent */
            if (bpp == 8)
                v = xr[i];
            else if (bpp == 4)
                v = (xr[i >> 1] >> ((i & 1) ? 0 : 4)) & 15;
            else
                v = (xr[i >> 3] >> (7 - (i & 7))) & 1;
            p = at(&t, x + i, y + j);
            if (p)
                *p = map[v & 255];
        }
    }
    return TRUE;
}

/* --- text ---------------------------------------------------------------------------------- */

static int tall(HDC dc)
{
    HFONT f = dc ? dc->u.dc.font : NULL;
    int hgt = f ? abs(f->u.font.height) : 0;

    return hgt == 0 || hgt > 10;
}

/* The VGA font's strokes are two pixels wide already, as heavy as the System font: bold
 * fonts are drawn the same, so that text fits the controls the dialogs were laid out for */
static int bold(HDC dc)
{
    (void)dc;
    return 0;
}

int w32_line_height(HDC dc) { return tall(dc) ? 16 : 10; }

static const unsigned char *glyph(int c)
{
    if (c == '\t')
        c = ' ';
    if (c < 0x20 || c > 0x7e)
        c = '?';
    return w32_font8x8[c - 0x20];
}

/* the glyph's first column and width */
static void glyph_span(int c, int *first, int *width)
{
    const unsigned char *g = glyph(c);
    int bits = 0, i, lo = 8, hi = -1;

    for (i = 0; i < 8; i++)
        bits |= g[i];
    for (i = 0; i < 8; i++)
        if (bits & (1 << i)) {
            if (i < lo)
                lo = i;
            hi = i;
        }
    if (hi < 0) {
        *first = 0;
        *width = c == '\t' ? 16 : 4;
        return;
    }
    *first = lo;
    *width = hi - lo + 1;
}

static int char_advance(HDC dc, int c)
{
    int first, width;

    glyph_span(c, &first, &width);
    return width + 1 + (bold(dc) && width > 0 ? 1 : 0);
}

/* the width of text, '&' prefixes taken out unless noprefix */
static int measure(HDC dc, const char *s, int n, int prefix)
{
    int w = 0, i;

    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (prefix && c == '&') {
            if (i + 1 < n && s[i + 1] == '&')
                i++;
            else
                continue;
        }
        w += char_advance(dc, s[i]);
    }
    return w;
}

int w32_text_width(HDC dc, const char *text, int n)
{
    return measure(dc, text, n < 0 ? (int)strlen(text) : n, 0);
}

static void draw_glyph(Target *t, int x, int y, int c, BYTE colour, int is_tall, int is_bold)
{
    const unsigned char *g = glyph(c);
    int first, width, row, col, k;

    glyph_span(c, &first, &width);
    for (row = 0; row < 8; row++)
        for (col = 0; col < width; col++) {
            if (!(g[row] & (1 << (first + col))))
                continue;
            for (k = 0; k < (is_tall ? 2 : 1); k++) {
                int py = y + (is_tall ? 0 : 1) + row * (is_tall ? 2 : 1) + k;
                BYTE *p = at(t, x + col, py);
                if (p)
                    *p = colour;
                if (is_bold && (p = at(t, x + col + 1, py)) != NULL)
                    *p = colour;
            }
        }
}

/* one line of text at (x, y): the cell's top left */
static void draw_line(HDC dc, int x, int y, const char *s, int n, int prefix)
{
    Target t;
    BYTE fg, bk;
    int i, lh = w32_line_height(dc), is_tall = tall(dc), is_bold = bold(dc);
    int underline_next = 0;

    if (!target(dc, &t))
        return;
    fg = index_of(dc, dc->u.dc.text);
    bk = index_of(dc, dc->u.dc.bk);
    if (dc->u.dc.bkmode != TRANSPARENT) {
        RECT r;
        r.left = x;
        r.top = y;
        r.right = x + measure(dc, s, n, prefix);
        r.bottom = y + lh;
        fill_index(dc, &r, bk);
    }
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        int adv;
        if (prefix && c == '&') {
            if (i + 1 < n && s[i + 1] == '&')
                i++;
            else {
                underline_next = 1;
                continue;
            }
        }
        adv = char_advance(dc, c);
        draw_glyph(&t, x, y + (is_tall ? 0 : 0), c, fg, is_tall, is_bold);
        if (underline_next) {
            int k, uy = y + lh - 1;
            for (k = 0; k < adv - 1; k++) {
                BYTE *p = at(&t, x + k, uy);
                if (p)
                    *p = fg;
            }
            underline_next = 0;
        }
        x += adv;
    }
}

BOOL w32_GetTextExtentPoint32(HDC dc, LPCSTR text, int n, SIZE *sz)
{
    sz->cx = w32_text_width(dc, text, n);
    sz->cy = w32_line_height(dc);
    return TRUE;
}

BOOL w32_TextOut(HDC dc, int x, int y, LPCSTR text, int n)
{
    draw_line(dc, x, y, text, n < 0 ? (int)strlen(text) : n, 0);
    return TRUE;
}

void w32_draw_chars(HDC dc, int x, int y, const char *text, int n)
{
    draw_line(dc, x, y, text, n < 0 ? (int)strlen(text) : n, 0);
}

/* break text into lines that fit width (word wrap), or at line feeds only */
typedef struct Line {
    int start, len;
} Line;

static int break_lines(HDC dc, const char *s, int n, int width, int wrap, int prefix, Line *out,
                       int max)
{
    int nl = 0, i = 0;

    while (i <= n && nl < max) {
        int start = i, end = i, last_space = -1, w = 0;
        while (end < n && s[end] != '\n' && s[end] != '\r') {
            int cw = measure(dc, s + end, 1, prefix);
            if (wrap && w + cw > width && end > start) {
                if (last_space > start)
                    end = last_space;
                break;
            }
            if (s[end] == ' ')
                last_space = end;
            w += cw;
            end++;
        }
        out[nl].start = start;
        out[nl].len = end - start;
        /* no trailing spaces */
        while (out[nl].len > 0 && s[start + out[nl].len - 1] == ' ')
            out[nl].len--;
        nl++;
        i = end;
        if (i < n && s[i] == '\r')
            i++;
        if (i < n && s[i] == '\n')
            i++;
        else if (i < n && s[i] == ' ')
            while (i < n && s[i] == ' ')
                i++;
        else if (i >= n)
            break;
    }
    return nl;
}

int w32_DrawText(HDC dc, LPCSTR text, int n, RECT *r, UINT fmt)
{
    static Line lines[256];
    int len = n < 0 ? (int)strlen(text) : n;
    int prefix = !(fmt & DT_NOPREFIX);
    int width = r->right - r->left, lh = w32_line_height(dc), nl, i, y, maxw = 0;

    if (fmt & DT_SINGLELINE) {
        nl = 1;
        lines[0].start = 0;
        lines[0].len = len;
    } else
        nl = break_lines(dc, text, len, width, (fmt & DT_WORDBREAK) != 0, prefix, lines, 256);
    for (i = 0; i < nl; i++) {
        int w = measure(dc, text + lines[i].start, lines[i].len, prefix);
        if (w > maxw)
            maxw = w;
    }
    if (fmt & DT_CALCRECT) {
        if (!(fmt & DT_WORDBREAK) || maxw < width || width <= 0)
            r->right = r->left + maxw;
        r->bottom = r->top + nl * lh;
        return nl * lh;
    }
    y = r->top;
    if (fmt & DT_SINGLELINE) {
        if (fmt & DT_VCENTER)
            y = (r->top + r->bottom - lh) / 2;
        else if (fmt & DT_BOTTOM)
            y = r->bottom - lh;
    }
    for (i = 0; i < nl; i++, y += lh) {
        int w = measure(dc, text + lines[i].start, lines[i].len, prefix), x = r->left;
        if (fmt & DT_CENTER)
            x = (r->left + r->right - w) / 2;
        else if (fmt & DT_RIGHT)
            x = r->right - w;
        draw_line(dc, x, y, text + lines[i].start, lines[i].len, prefix);
    }
    return nl * lh;
}
