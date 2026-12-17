/* palutil.c: three small helpers about the display's palette, kept in an object of their own. */
#include "endorfun.h"

/* 0x00403450 */
void pal_animate(UINT start, UINT count, const PALETTEENTRY *entries)
{
    AnimatePalette(gdrv_palette, start, count, entries);
}

/* 0x00403470: the display has a palette of 256 colours */
BOOL pal_is_palette_device(void)
{
    HDC dc;
    BOOL ok;

    dc = GetDC(gdrv_hwnd);
    if ((GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE) && GetDeviceCaps(dc, SIZEPALETTE) == 256)
        ok = TRUE;
    else
        ok = FALSE;
    ReleaseDC(gdrv_hwnd, dc);
    return ok;
}

MATCH_PAD(pal_is_16_colours, 17)
/* 0x004034c0: the display has 16 colours (4 bit planes or 4 bits a pixel) */
BOOL pal_is_16_colours(void)
{
    int bits, planes;
    BOOL ok;
    HDC dc;

    dc = GetDC(gdrv_hwnd);
    bits = GetDeviceCaps(dc, BITSPIXEL);
    planes = GetDeviceCaps(dc, PLANES);
    if ((bits == 1 && planes == 4) || (bits == 4 && planes == 1))
        ok = TRUE;
    else
        ok = FALSE;
    ReleaseDC(gdrv_hwnd, dc);
    return ok;
}
