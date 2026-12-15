/* gdrv.c: 8-bit bitmaps and the palette (0x0041b910-0x0041c090, one object).
 *
 * The Cinematronics graphics driver, as in 3D Pinball for Windows: a GBitmap is either a DIB
 * (type 2, made by dib.c's CreateDib, palette-relative colours) or a plain block (type 1).
 * Rows are bottom up. Pictures go to the window with StretchDIBits; the WinG path
 * (gdrv_use_wing) is never taken.
 */
#include "endorfun.h"

/* 0x0042bc98 */ int gdrv_sequence_unused;
/* 0x0042bc9c */ HDC gdrv_sequence_dc;
/* 0x0042bca0 */ HINSTANCE gdrv_hinst;
/* 0x0042bca8 */ HPALETTE gdrv_palette;
/* 0x0042bcac */ HWND gdrv_hwnd;
/* 0x00435aa8 */ GdrvLogPalette gdrv_current_palette = { 0x300, 256 };
/* 0x00435eac */ int gdrv_use_wing EXE_DATA(0x00435eac);

/* 0x0041b910 */
int gdrv_init(HINSTANCE hinst, HWND hwnd)
{
    gdrv_hinst = hinst;
    gdrv_hwnd = hwnd;
    if (gdrv_palette == NULL)
        gdrv_palette = CreatePalette((LOGPALETTE *)&gdrv_current_palette);
    return 0;
}

/* 0x0041b940: returns the old window */
HWND gdrv_set_hwnd(HWND hwnd)
{
    HWND old = gdrv_hwnd;

    gdrv_hwnd = hwnd;
    return old;
}

/* 0x0041b950 */
HWND gdrv_get_hwnd(void)
{
    return gdrv_hwnd;
}

/* 0x0041b960: make pal (256 RGBQUADs, NULL to keep the colours) the palette. The 20 system
 * colours stay; entries 10-245 are reserved for animation. */
int gdrv_display_palette(const RGBQUAD *pal)
{
    HDC dc;
    HPALETTE old;
    int i;

    if (gdrv_palette)
        DeleteObject(gdrv_palette);
    gdrv_palette = CreatePalette((LOGPALETTE *)&gdrv_current_palette);
    dc = GetDC(GetDesktopWindow());
    SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
    SetSystemPaletteUse(dc, SYSPAL_STATIC);
    old = SelectPalette(dc, gdrv_palette, FALSE);
    RealizePalette(dc);
    SelectPalette(dc, old, FALSE);
    GetSystemPaletteEntries(dc, 0, 256, gdrv_current_palette.entry);
    for (i = 0; i < 256; i++)
        gdrv_current_palette.entry[i].peFlags = 0;
    for (i = 10; i < 246; i++) {
        if (pal) {
            gdrv_current_palette.entry[i].peRed = pal[i].rgbRed;
            gdrv_current_palette.entry[i].peGreen = pal[i].rgbGreen;
            gdrv_current_palette.entry[i].peBlue = pal[i].rgbBlue;
        }
        gdrv_current_palette.entry[i].peFlags = PC_NOCOLLAPSE;
    }
    ResizePalette(gdrv_palette, 256);
    SetPaletteEntries(gdrv_palette, 0, 256, gdrv_current_palette.entry);
    SelectPalette(dc, gdrv_palette, FALSE);
    RealizePalette(dc);
    for (i = 10; i < 246; i++)
        gdrv_current_palette.entry[i].peFlags = PC_RESERVED;
    SetPaletteEntries(gdrv_palette, 0, 256, gdrv_current_palette.entry);
    ReleaseDC(GetDesktopWindow(), dc);
    return 0;
}

/* 0x0041baa0 */
void gdrv_get_focus(void)
{
}

/* 0x0041bab0 */
void gdrv_kill_focus(void)
{
}

/* 0x0041bac0 */
int gdrv_uninit(void)
{
    if (gdrv_palette)
        DeleteObject(gdrv_palette);
    return 0;
}

/* 0x0041bae0: 0, or 1 when the DIB cannot be made */
int gdrv_create_bitmap_dib(GBitmap *bmp, int width, int height)
{
    bmp->dib = (BITMAPINFOHEADER *)CreateDib(8, width, height);
    if (bmp->dib == NULL)
        return 1;
    DibSetUsage(bmp->dib, gdrv_palette, DIB_PAL_COLORS);
    bmp->width = width;
    bmp->stride = width;
    if (width % 4)
        width = width - width % 4 + 4;
    bmp->stride = width;
    bmp->height = height;
    bmp->type = 2;
    if (bmp->dib->biCompression == BI_BITFIELDS)
        bmp->bits = (BYTE *)bmp->dib + bmp->dib->biSize + 12;
    else
        bmp->bits = (BYTE *)bmp->dib + bmp->dib->biSize + bmp->dib->biClrUsed * 4;
    bmp->bits_alias = bmp->bits;
    return 0;
}

/* 0x0041bb80 */
int gdrv_create_bitmap(GBitmap *bmp, int width, int height)
{
    return gdrv_create_bitmap_dib(bmp, width, height);
}

/* 0x0041bba0: a plain block, rows padded to a dword when align */
int gdrv_create_raw_bitmap(GBitmap *bmp, int width, int height, int align)
{
    bmp->dib = NULL;
    bmp->width = width;
    bmp->stride = width;
    if (align && width % 4)
        bmp->stride = width - width % 4 + 4;
    bmp->type = 1;
    bmp->height = height;
    bmp->bits = (BYTE *)mem_alloc(bmp->stride * height);
    bmp->bits_alias = bmp->bits;
    return 0;
}

/* 0x0041bc00 */
void gdrv_bitmap_palette_changed(GBitmap *bmp)
{
    if (bmp) {
        switch (bmp->type) {
        case 2:
            DibSetUsage(bmp->dib, gdrv_palette, DIB_PAL_COLORS);
        }
    }
}

/* 0x0041bc30 */
int gdrv_destroy_bitmap(GBitmap *bmp)
{
    if (bmp == NULL)
        return -1;
    switch (bmp->type) {
    case 1:
        mem_free(bmp->bits);
        break;
    case 2:
        GlobalUnlock(GlobalHandle(bmp->dib));
        GlobalFree(GlobalHandle(bmp->dib));
        break;
    }
    memset(bmp, 0, sizeof(*bmp));
    return 0;
}

/* 0x0041bc90 */
void gdrv_start_blit_sequence(void)
{
    gdrv_sequence_dc = GetDC(gdrv_hwnd);
    gdrv_sequence_unused = 0;
    SelectPalette(gdrv_sequence_dc, gdrv_palette, FALSE);
    RealizePalette(gdrv_sequence_dc);
}

MATCH_PAD(gdrv_blit_sequence, 2)
/* 0x0041bcd0 */
void gdrv_blit_sequence(GBitmap *bmp, int x_src, int y_src, int x_dst, int y_dst, int w, int h)
{
    if (!gdrv_use_wing)
        StretchDIBits(gdrv_sequence_dc, x_dst, y_dst, w, h, x_src, bmp->height - y_src - h, w, h,
                      bmp->bits, (BITMAPINFO *)bmp->dib, DIB_PAL_COLORS, SRCCOPY);
}

/* 0x0041bd20 */
void gdrv_end_blit_sequence(void)
{
    ReleaseDC(gdrv_hwnd, gdrv_sequence_dc);
}

MATCH_PAD(gdrv_blit_dc, 2)
/* 0x0041bd40 */
void gdrv_blit_dc(HDC dc, GBitmap *bmp, int x_src, int y_src, int x_dst, int y_dst, int w, int h)
{
    SelectPalette(dc, gdrv_palette, FALSE);
    RealizePalette(dc);
    if (!gdrv_use_wing)
        StretchDIBits(dc, x_dst, y_dst, w, h, x_src, bmp->height - y_src - h, w, h,
                      bmp->bits, (BITMAPINFO *)bmp->dib, DIB_PAL_COLORS, SRCCOPY);
}

/* 0x0041bdb0: copy part of a bitmap to the window; y_src counts from the top */
void gdrv_blit(GBitmap *bmp, int x_src, int y_src, int x_dst, int y_dst, int w, int h)
{
    HDC dc = GetDC(gdrv_hwnd);

    if (dc) {
        SelectPalette(dc, gdrv_palette, FALSE);
        RealizePalette(dc);
        if (!gdrv_use_wing)
            StretchDIBits(dc, x_dst, y_dst, w, h, x_src, bmp->height - y_src - h, w, h,
                          bmp->bits, (BITMAPINFO *)bmp->dib, DIB_PAL_COLORS, SRCCOPY);
        ReleaseDC(gdrv_hwnd, dc);
    }
}

/* 0x0041be40: the whole bitmap to the window */
void gdrv_blat(GBitmap *bmp, int x_dst, int y_dst)
{
    HDC dc = GetDC(gdrv_hwnd);

    SelectPalette(dc, gdrv_palette, FALSE);
    RealizePalette(dc);
    if (!gdrv_use_wing)
        StretchDIBits(dc, x_dst, y_dst, bmp->width, bmp->height, 0, 0, bmp->width, bmp->height,
                      bmp->bits, (BITMAPINFO *)bmp->dib, DIB_PAL_COLORS, SRCCOPY);
    ReleaseDC(gdrv_hwnd, dc);
}

/* 0x0041beb0: fill a rectangle (y_off from the top) */
void gdrv_fill_bitmap(GBitmap *bmp, int width, int height, int x_off, int y_off, char colour)
{
    int bh = bmp->height;
    BYTE *p;
    int x, y;

    if (bh < 0)
        bh = -bh;
    /* BUG (as in Pinball): the row offset uses the width, not the stride. */
    p = bmp->bits + bmp->width * (bh - y_off - height) + x_off;

    for (y = height; y > 0; y--) {
        for (x = width; x > 0; x--)
            *p++ = colour;
        p += bmp->stride - width;
    }
}

/* 0x0041bf30: copy a rectangle between bitmaps (offsets from the top) */
void gdrv_copy_bitmap(GBitmap *dst, int width, int height, int x_dst, int y_dst,
                      GBitmap *src, int x_src, int y_src)
{
    int sh = src->height;
    BYTE *s;
    int dh = dst->height;
    BYTE *d;
    int x;

    if (sh < 0)
        sh = -sh;
    if (dh < 0)
        dh = -dh;
    s = src->bits + src->stride * (sh - y_src - height) + x_src;
    d = dst->bits + dst->stride * (dh - y_dst - height) + x_dst;
    for (; height > 0; height--) {
        for (x = width; x > 0; x--)
            *d++ = *s++;
        s += src->stride - width;
        d += dst->stride - width;
    }
}

/* 0x0041bfb0: the same, colour 0 transparent */
void gdrv_copy_bitmap_transparent(GBitmap *dst, int width, int height, int x_dst, int y_dst,
                                  GBitmap *src, int x_src, int y_src)
{
    int sh = src->height;
    BYTE *s;
    int dh = dst->height;
    BYTE *d;
    int x;

    if (sh < 0)
        sh = -sh;
    if (dh < 0)
        dh = -dh;
    d = dst->bits + dst->stride * (dh - y_dst - height) + x_dst;
    s = src->bits + src->stride * (sh - y_src - height) + x_src;
    for (; height > 0; height--) {
        for (x = width; x > 0; x--) {
            if (*s)
                *d = *s;
            s++;
            d++;
        }
        s += src->stride - width;
        d += dst->stride - width;
    }
}

/* 0x0041c040: turn a bitmap upside down */
void gdrv_flip_bitmap(GBitmap *bmp)
{
    int stride = bmp->stride;
    int height = bmp->height;
    BYTE *lo = bmp->bits;
    BYTE *hi = lo + (height - 1) * stride;
    int n, x;
    BYTE t;

    for (n = height / 2; n > 0; n--) {
        for (x = 0; x < stride; x++) {
            t = lo[x];
            lo[x] = hi[x];
            hi[x] = t;
        }
        lo += stride;
        hi -= stride;
    }
}
