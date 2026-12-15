/* w32_gdi.c: GDI for the port's Win32 layer: one 8-bit screen with a hardware palette, as on
 * the 256-colour displays Endorfun was made for. Palettes are realized into the hardware
 * palette (AnimatePalette changes it at once, the colour cycling's way); DIBs are drawn into the
 * screen through the selected palette. */
#include "w32_internal.h"

int w32_screen_w, w32_screen_h;
BYTE *w32_screen;
PALETTEENTRY w32_syspal[256];
int w32_screen_dirty;
static HPALETTE realized;          /* the palette in the hardware palette */

/* Windows' 20 static colours */
static const BYTE static_colours[20][3] = {
    {0, 0, 0}, {128, 0, 0}, {0, 128, 0}, {128, 128, 0}, {0, 0, 128}, {128, 0, 128},
    {0, 128, 128}, {192, 192, 192}, {192, 220, 192}, {166, 202, 240}, {255, 251, 240},
    {160, 160, 164}, {128, 128, 128}, {255, 0, 0}, {0, 255, 0}, {255, 255, 0}, {0, 0, 255},
    {255, 0, 255}, {0, 255, 255}, {255, 255, 255}};

static void init_syspal(void)
{
    static int done;
    int i;

    if (done)
        return;
    done = 1;
    for (i = 0; i < 10; i++) {
        w32_syspal[i].peRed = static_colours[i][0];
        w32_syspal[i].peGreen = static_colours[i][1];
        w32_syspal[i].peBlue = static_colours[i][2];
        w32_syspal[246 + i].peRed = static_colours[10 + i][0];
        w32_syspal[246 + i].peGreen = static_colours[10 + i][1];
        w32_syspal[246 + i].peBlue = static_colours[10 + i][2];
    }
}

void w32_screen_resize(int w, int h)
{
    BYTE *s;
    int y;

    init_syspal();
    if (w < 1)
        w = 1;
    if (h < 1)
        h = 1;
    if (w == w32_screen_w && h == w32_screen_h)
        return;
    s = (BYTE *)calloc((size_t)w * h, 1);
    if (w32_screen)
        for (y = 0; y < h && y < w32_screen_h; y++)
            memcpy(s + (size_t)y * w, w32_screen + (size_t)y * w32_screen_w,
                   w < w32_screen_w ? w : w32_screen_w);
    free(w32_screen);
    w32_screen = s;
    w32_screen_w = w;
    w32_screen_h = h;
    w32_screen_dirty = 1;
}

BYTE w32_nearest(COLORREF c)
{
    int i, best = 0, bd = 1 << 30;

    for (i = 0; i < 256; i++) {
        int dr = w32_syspal[i].peRed - GetRValue(c), dg = w32_syspal[i].peGreen - GetGValue(c),
            db = w32_syspal[i].peBlue - GetBValue(c);
        int d = dr * dr + dg * dg + db * db;
        if (d < bd)
            bd = d, best = i;
    }
    return (BYTE)best;
}

/* --- palettes ------------------------------------------------------------------------------ */

HPALETTE w32_CreatePalette(const LOGPALETTE *lp)
{
    HPALETTE p = w32_new(OBJ_PALETTE);
    int n = lp->palNumEntries > 256 ? 256 : lp->palNumEntries;

    p->u.pal.count = n;
    memcpy(p->u.pal.entry, lp->palPalEntry, n * sizeof(PALETTEENTRY));
    return p;
}

HPALETTE w32_CreateHalftonePalette(HDC dc)
{
    HPALETTE p = w32_new(OBJ_PALETTE);
    int i;

    (void)dc;
    p->u.pal.count = 256;
    for (i = 0; i < 256; i++) {
        p->u.pal.entry[i].peRed = (BYTE)((i >> 5) * 255 / 7);
        p->u.pal.entry[i].peGreen = (BYTE)(((i >> 2) & 7) * 255 / 7);
        p->u.pal.entry[i].peBlue = (BYTE)((i & 3) * 255 / 3);
    }
    return p;
}

UINT w32_GetPaletteEntries(HPALETTE p, UINT start, UINT n, PALETTEENTRY *e)
{
    UINT i;

    if (!p)
        return 0;
    if (!e)
        return (UINT)p->u.pal.count;
    for (i = 0; i < n && start + i < (UINT)p->u.pal.count; i++)
        e[i] = p->u.pal.entry[start + i];
    return i;
}

UINT w32_SetPaletteEntries(HPALETTE p, UINT start, UINT n, const PALETTEENTRY *e)
{
    UINT i;

    for (i = 0; i < n && start + i < 256; i++)
        p->u.pal.entry[start + i] = e[i];
    if (start + n > (UINT)p->u.pal.count)
        p->u.pal.count = start + n > 256 ? 256 : (int)(start + n);
    return n;
}

BOOL w32_ResizePalette(HPALETTE p, UINT n)
{
    p->u.pal.count = n > 256 ? 256 : (int)n;
    return TRUE;
}

/* As Windows does: only the palette's own entries (up to its size) whose flags have
 * PC_RESERVED change, to the new colours (their flags stay); the others are skipped, so a
 * caller may pass more entries than are animated (board_black_palette passes 491 from 10). */
BOOL w32_AnimatePalette(HPALETTE p, UINT start, UINT n, const PALETTEENTRY *e)
{
    UINT i;

    if (!p)
        return FALSE;
    for (i = 0; i < n && start + i < (UINT)p->u.pal.count; i++) {
        PALETTEENTRY *d = &p->u.pal.entry[start + i];
        if (!(d->peFlags & PC_RESERVED))
            continue;
        d->peRed = e[i].peRed;
        d->peGreen = e[i].peGreen;
        d->peBlue = e[i].peBlue;
        if (p == realized)
            w32_syspal[start + i] = *d;
    }
    if (p == realized)
        w32_screen_dirty = 1;
    return TRUE;
}

UINT w32_GetNearestPaletteIndex(HPALETTE p, COLORREF c)
{
    int i, best = 0, bd = 1 << 30;

    for (i = 0; i < p->u.pal.count; i++) {
        int dr = p->u.pal.entry[i].peRed - GetRValue(c), dg = p->u.pal.entry[i].peGreen - GetGValue(c),
            db = p->u.pal.entry[i].peBlue - GetBValue(c);
        int d = dr * dr + dg * dg + db * db;
        if (d < bd)
            bd = d, best = i;
    }
    return (UINT)best;
}

HPALETTE w32_SelectPalette(HDC dc, HPALETTE p, BOOL bg)
{
    HPALETTE old = dc->u.dc.palette;
    (void)bg;
    dc->u.dc.palette = p;
    return old;
}

/* Identity palettes only: entry i goes to hardware entry i (the static colours too: the game
 * copies them into its palette itself) */
UINT w32_RealizePalette(HDC dc)
{
    HPALETTE p = dc->u.dc.palette;
    int i;

    init_syspal();
    if (!p || p->u.pal.count < 256)
        return 0;
    for (i = 0; i < 256; i++)
        w32_syspal[i] = p->u.pal.entry[i];
    realized = p;
    w32_screen_dirty = 1;
    return 256;
}

UINT w32_GetSystemPaletteEntries(HDC dc, UINT start, UINT n, PALETTEENTRY *e)
{
    UINT i;

    (void)dc;
    init_syspal();
    for (i = 0; i < n && start + i < 256; i++)
        e[i] = w32_syspal[start + i];
    return i;
}

UINT w32_SetSystemPaletteUse(HDC dc, UINT use) { (void)dc; (void)use; return SYSPAL_STATIC; }
BOOL w32_UnrealizeObject(HGDIOBJ o) { (void)o; return TRUE; }

/* --- device contexts ----------------------------------------------------------------------- */

int w32_GetDeviceCaps(HDC dc, int what)
{
    (void)dc;
    switch (what) {
    case RASTERCAPS:
        return RC_PALETTE | RC_BITBLT;
    case SIZEPALETTE:
        return 256;
    case NUMRESERVED:
        return 20;
    case NUMCOLORS:
        return 20;
    case BITSPIXEL:
        return 8;
    case PLANES:
        return 1;
    case 8: /* HORZRES */
        return w32_desktop_w;
    case 10: /* VERTRES */
        return w32_desktop_h;
    }
    return 0;
}

static HGDIOBJ stock[20];

int w32_is_stock(HGDIOBJ o)
{
    int i;

    for (i = 0; i < 20; i++)
        if (o && stock[i] == o)
            return 1;
    return 0;
}

HGDIOBJ w32_GetStockObject(int what)
{

    if (what < 0 || what >= 20)
        return NULL;
    if (!stock[what]) {
        if (what == DEFAULT_PALETTE) {
            int i;
            stock[what] = w32_new(OBJ_PALETTE);
            stock[what]->u.pal.count = 20;
            for (i = 0; i < 20; i++) {
                stock[what]->u.pal.entry[i].peRed = static_colours[i][0];
                stock[what]->u.pal.entry[i].peGreen = static_colours[i][1];
                stock[what]->u.pal.entry[i].peBlue = static_colours[i][2];
            }
        } else if (what <= NULL_BRUSH) {
            static const BYTE grey[5] = {255, 192, 128, 64, 0};
            stock[what] = w32_new(OBJ_BRUSH);
            if (what == NULL_BRUSH)
                stock[what]->u.brush.null = 1;
            else
                stock[what]->u.brush.colour = RGB(grey[what], grey[what], grey[what]);
        } else if (what == WHITE_PEN || what == BLACK_PEN || what == NULL_PEN) {
            stock[what] = w32_new(OBJ_PEN);
            stock[what]->u.pen.colour = what == WHITE_PEN ? RGB(255, 255, 255) : 0;
            stock[what]->u.pen.style = what == NULL_PEN ? PS_NULL : PS_SOLID;
        } else
            stock[what] = w32_new(OBJ_FONT);
    }
    return stock[what];
}

BOOL w32_DeleteObject(HGDIOBJ o)
{
    if (!o || o == realized || w32_is_stock(o))
        return FALSE;
    if (o->type == OBJ_BITMAP)
        free(o->u.bmp.bits);
    if (o->type == OBJ_PALETTE || o->type == OBJ_BITMAP || o->type == OBJ_BRUSH ||
        o->type == OBJ_PEN || o->type == OBJ_FONT)
        free(o);
    return TRUE;
}

int w32_GetObject(HGDIOBJ o, int n, void *out)
{
    if (!o)
        return 0;
    if (o->type == OBJ_PALETTE && n >= 2) {
        memset(out, 0, n); /* a WORD, into the game's int */
        *(WORD *)out = (WORD)o->u.pal.count;
        return 2;
    }
    if (o->type == OBJ_BITMAP && n >= (int)sizeof(BITMAP)) {
        BITMAP *b = (BITMAP *)out;
        memset(b, 0, sizeof *b);
        b->bmWidth = o->u.bmp.width;
        b->bmHeight = o->u.bmp.height;
        b->bmWidthBytes = (o->u.bmp.width * o->u.bmp.bpp / 8 + 3) & ~3;
        b->bmPlanes = 1;
        b->bmBitsPixel = (WORD)o->u.bmp.bpp;
        b->bmBits = o->u.bmp.bits;
        return sizeof(BITMAP);
    }
    return 0;
}

int w32_SetBkMode(HDC dc, int mode)
{
    int old = dc->u.dc.bkmode;
    dc->u.dc.bkmode = mode;
    return old;
}

COLORREF w32_SetTextColor(HDC dc, COLORREF c)
{
    COLORREF old = dc->u.dc.text;
    dc->u.dc.text = c;
    return old;
}

int w32_SetStretchBltMode(HDC dc, int mode) { (void)dc; (void)mode; return 1; }

/* --- drawing ------------------------------------------------------------------------------- */

/* Device-dependent bitmaps: kept as 8-bit DIBs (dib.c's conversions) */
HBITMAP w32_CreateBitmap(int w, int h, UINT planes, UINT bpp, const void *bits)
{
    HBITMAP b = w32_new(OBJ_BITMAP);
    size_t n = (size_t)((w * (int)bpp / 8 + 3) & ~3) * h;

    (void)planes;
    b->u.bmp.width = w;
    b->u.bmp.height = h;
    b->u.bmp.bpp = (int)bpp;
    b->u.bmp.bits = (BYTE *)calloc(n ? n : 1, 1);
    if (bits)
        memcpy(b->u.bmp.bits, bits, n);
    return b;
}

HBITMAP w32_CreateDIBitmap(HDC dc, const BITMAPINFOHEADER *h, DWORD init, const void *bits,
                           const BITMAPINFO *bi, UINT usage)
{
    (void)dc;
    (void)bi;
    (void)usage;
    return w32_CreateBitmap(h->biWidth, h->biHeight < 0 ? -h->biHeight : h->biHeight, 1,
                            h->biBitCount, (init & CBM_INIT) ? bits : NULL);
}

int w32_GetDIBits(HDC dc, HBITMAP b, UINT start, UINT n, void *bits, BITMAPINFO *bi, UINT usage)
{
    size_t stride;

    (void)dc;
    (void)usage;
    if (!b)
        return 0;
    stride = (size_t)((b->u.bmp.width * b->u.bmp.bpp / 8 + 3) & ~3);
    bi->bmiHeader.biWidth = b->u.bmp.width;
    bi->bmiHeader.biHeight = b->u.bmp.height;
    bi->bmiHeader.biBitCount = (WORD)b->u.bmp.bpp;
    bi->bmiHeader.biSizeImage = (DWORD)(stride * b->u.bmp.height);
    if (bits)
        memcpy(bits, b->u.bmp.bits + stride * start, stride * n);
    return (int)n;
}

int w32_SetDIBits(HDC dc, HBITMAP b, UINT start, UINT n, const void *bits, const BITMAPINFO *bi,
                  UINT usage)
{
    size_t stride;

    (void)dc;
    (void)bi;
    (void)usage;
    if (!b)
        return 0;
    stride = (size_t)((b->u.bmp.width * b->u.bmp.bpp / 8 + 3) & ~3);
    memcpy(b->u.bmp.bits + stride * start, bits, stride * n);
    return (int)n;
}

/* --- rectangles ---------------------------------------------------------------------------- */

BOOL w32_IntersectRect(RECT *d, const RECT *a, const RECT *b)
{
    RECT r;

    r.left = a->left > b->left ? a->left : b->left;
    r.top = a->top > b->top ? a->top : b->top;
    r.right = a->right < b->right ? a->right : b->right;
    r.bottom = a->bottom < b->bottom ? a->bottom : b->bottom;
    if (r.left >= r.right || r.top >= r.bottom) {
        memset(d, 0, sizeof *d);
        return FALSE;
    }
    *d = r;
    return TRUE;
}

BOOL w32_UnionRect(RECT *d, const RECT *a, const RECT *b)
{
    int ea = a->left >= a->right || a->top >= a->bottom;
    int eb = b->left >= b->right || b->top >= b->bottom;
    RECT r;

    if (ea && eb) {
        memset(d, 0, sizeof *d);
        return FALSE;
    }
    if (ea) {
        *d = *b;
        return TRUE;
    }
    if (eb) {
        *d = *a;
        return TRUE;
    }
    r.left = a->left < b->left ? a->left : b->left;
    r.top = a->top < b->top ? a->top : b->top;
    r.right = a->right > b->right ? a->right : b->right;
    r.bottom = a->bottom > b->bottom ? a->bottom : b->bottom;
    *d = r;
    return TRUE;
}

BOOL w32_OffsetRect(RECT *r, int dx, int dy)
{
    r->left += dx;
    r->right += dx;
    r->top += dy;
    r->bottom += dy;
    return TRUE;
}

/* --- the rest of what ui.c uses ----------------------------------------------------------- */

HBRUSH w32_CreateSolidBrush(COLORREF c)
{
    HBRUSH b = w32_new(OBJ_BRUSH);
    b->u.brush.colour = c;
    return b;
}

DWORD w32_GetSysColor(int what)
{
    return what == COLOR_WINDOW ? RGB(255, 255, 255) : RGB(192, 192, 192);
}
