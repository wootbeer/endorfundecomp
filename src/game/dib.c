/* dib.c: device-independent bitmap helpers. This is Microsoft's DIB.C sample from the Windows
 * SDK (the ShowDIB/DIBView samples), compiled in whole; the game only calls DibSetUsage and
 * CreateDib. A packed DIB here is a BITMAPINFOHEADER, its colour table, then the bits, in one
 * global block. */
#include "endorfun.h"

#define DIB_NUM_COLORS(bi) ((bi)->biClrUsed == 0 && (bi)->biBitCount <= 8 ? 1 << (bi)->biBitCount : (int)(bi)->biClrUsed)
#define DIB_WIDTH_BYTES(bits) ((((bits) + 31) & ~31) >> 3)
#define DIB_PTR(bi) ((bi)->biCompression == BI_BITFIELDS ? (BYTE *)(bi) + (bi)->biSize + 12 \
                     : (BYTE *)(bi) + (bi)->biSize + (bi)->biClrUsed * 4)

/* 0x00403560: read a .BMP file (or, failing that, a BITMAP resource of that name) */
BITMAPINFOHEADER *OpenDIB(LPCSTR name)
{
    OFSTRUCT of;
    HFILE fh;
    BITMAPINFOHEADER *bi, *p;
    DWORD size, total;
    int ncol;

    fh = OpenFile(name, &of, OF_READ);
    if (fh == HFILE_ERROR)
        return (BITMAPINFOHEADER *)LockResource(LoadResource(GetModuleHandle(NULL),
                                                FindResource(GetModuleHandle(NULL), name, RT_BITMAP)));
    bi = ReadDibBitmapInfo(fh);
    if (!bi)
        return NULL;
    size = bi->biSizeImage;
    ncol = bi->biClrUsed;
    if (ncol == 0 && bi->biBitCount <= 8)
        ncol = 1 << bi->biBitCount;
    total = ncol * 4 + bi->biSize + size;
    GlobalUnlock(GlobalHandle(bi));
    p = (BITMAPINFOHEADER *)GlobalLock(GlobalReAlloc(GlobalHandle(bi), total, 0));
    if (!p) {
        GlobalUnlock(GlobalHandle(bi));
        GlobalFree(GlobalHandle(bi));
        bi = NULL;
    } else
        bi = p;
    if (bi) {
        ncol = bi->biClrUsed;
        if (ncol == 0 && bi->biBitCount <= 8)
            ncol = 1 << bi->biBitCount;
        _hread(fh, (BYTE *)bi + ncol * 4 + bi->biSize, size);
    }
    _lclose(fh);
    return bi;
}

/* 0x00403690 */
BOOL WriteDIB(LPCSTR name, BITMAPINFOHEADER *bi)
{
    OFSTRUCT of;
    BITMAPFILEHEADER hdr;
    HFILE fh;
    int ncol;
    DWORD size;

    if (!bi)
        return FALSE;
    fh = OpenFile(name, &of, OF_CREATE | OF_READWRITE);
    if (fh == HFILE_ERROR)
        return FALSE;
    ncol = bi->biClrUsed;
    size = bi->biSizeImage + ncol * 4 + bi->biSize;
    hdr.bfType = 0x4d42;   /* "BM" */
    hdr.bfSize = size + sizeof(BITMAPFILEHEADER);
    hdr.bfReserved1 = 0;
    hdr.bfReserved2 = 0;
    if (ncol == 0 && bi->biBitCount <= 8)
        ncol = 1 << bi->biBitCount;
    hdr.bfOffBits = bi->biSize + ncol * 4 + sizeof(BITMAPFILEHEADER);
    _lwrite(fh, (LPCSTR)&hdr, sizeof(BITMAPFILEHEADER));
    _hwrite(fh, (LPCSTR)bi, size);
    _lclose(fh);
    return TRUE;
}

/* 0x00403760 */
HPALETTE CreateDibPalette(BITMAPINFOHEADER *bi)
{
    LOGPALETTE *pal;
    HPALETTE hpal = NULL;
    HDC dc;
    int n, i;
    RGBQUAD *rgb;

    if (!bi)
        return NULL;
    n = DIB_NUM_COLORS(bi);
    if (n == 3 && bi->biCompression == BI_BITFIELDS)
        n = 0;
    if (n > 0) {
        rgb = (RGBQUAD *)((BYTE *)bi + bi->biSize);
        pal = (LOGPALETTE *)LocalAlloc(LPTR, n * 4 + 8);
        if (pal) {
            pal->palNumEntries = (WORD)n;
            pal->palVersion = 0x300;
            for (i = 0; i < n; i++) {
                pal->palPalEntry[i].peRed = rgb->rgbRed;
                pal->palPalEntry[i].peGreen = rgb->rgbGreen;
                pal->palPalEntry[i].peBlue = rgb->rgbBlue;
                pal->palPalEntry[i].peFlags = 0;
                rgb++;
            }
            hpal = CreatePalette(pal);
            LocalFree(pal);
        }
    } else {
        dc = GetDC(NULL);
        hpal = CreateHalftonePalette(dc);
        ReleaseDC(NULL, dc);
    }
    return hpal;
}

/* 0x00403830: read the header and colour table of a DIB file into a new global block, the
 * file left at the bits. Old OS/2 headers (BITMAPCOREHEADER) are converted. */
BITMAPINFOHEADER *ReadDibBitmapInfo(HFILE fh)
{
    LONG off;
    BITMAPFILEHEADER bf;
    BITMAPINFOHEADER bi;
    BITMAPINFOHEADER *p;
    DWORD hsize;
    int ncol, i;
    RGBQUAD *rgb;
    RGBTRIPLE *tri;
    RGBQUAD q;

    if (fh == HFILE_ERROR)
        return NULL;
    off = _llseek(fh, 0, 1);
    if (_lread(fh, &bf, sizeof(bf)) != sizeof(bf))
        return NULL;
    if (bf.bfType != 0x4d42) {
        bf.bfOffBits = 0;
        _llseek(fh, off, 0);
    }
    if (_lread(fh, &bi, sizeof(bi)) != sizeof(bi))
        return NULL;
    hsize = bi.biSize;
    if (hsize == sizeof(BITMAPCOREHEADER)) {
        BITMAPCOREHEADER bc;

        memcpy(&bc, &bi, sizeof(bc));
        bi.biSize = sizeof(BITMAPINFOHEADER);
        bi.biWidth = bc.bcWidth;
        bi.biHeight = bc.bcHeight;
        bi.biPlanes = bc.bcPlanes;
        bi.biBitCount = bc.bcBitCount;
        bi.biCompression = 0;
        bi.biSizeImage = 0;
        bi.biXPelsPerMeter = 0;
        bi.biYPelsPerMeter = 0;
        bi.biClrUsed = 0;
        bi.biClrImportant = 0;
        _llseek(fh, (LONG)sizeof(BITMAPCOREHEADER) - (LONG)sizeof(BITMAPINFOHEADER), 1);
    }
    ncol = DIB_NUM_COLORS(&bi);
    if (bi.biSizeImage == 0)
        bi.biSizeImage = (((DWORD)bi.biBitCount * bi.biWidth + 31) / 32 * 4) * bi.biHeight;
    if (bi.biClrUsed == 0)
        bi.biClrUsed = DIB_NUM_COLORS(&bi);
    p = (BITMAPINFOHEADER *)GlobalLock(GlobalAlloc(GMEM_MOVEABLE, bi.biSize + ncol * 4));
    if (!p)
        return NULL;
    *p = bi;
    rgb = (RGBQUAD *)((BYTE *)p + p->biSize);
    if (ncol) {
        if (hsize == sizeof(BITMAPCOREHEADER)) {
            /* read RGBTRIPLEs and spread them out to RGBQUADs, from the end */
            _lread(fh, rgb, ncol * 3);
            tri = (RGBTRIPLE *)rgb;
            for (i = ncol - 1; i >= 0; i--) {
                q.rgbRed = tri[i].rgbtRed;
                q.rgbBlue = tri[i].rgbtBlue;
                q.rgbGreen = tri[i].rgbtGreen;
                q.rgbReserved = 0;
                rgb[i] = q;
            }
        } else {
            _lread(fh, rgb, ncol * 4);
        }
    }
    if (bf.bfOffBits != 0)
        _llseek(fh, off + bf.bfOffBits, 0);
    return p;
}

/* 0x00403a60: a packed DIB from a device-dependent bitmap */
BITMAPINFOHEADER *DibFromBitmap(HBITMAP hbm, DWORD compression, UINT bits, HPALETTE hpal, UINT usage)
{
    BITMAP bm;
    BITMAPINFOHEADER *bi, *p;
    DWORD *masks;
    HDC dc;
    int ncol = 0;
    int n;

    if (!hbm)
        return NULL;
    if (!hpal)
        hpal = (HPALETTE)GetStockObject(DEFAULT_PALETTE);
    GetObject(hbm, sizeof(bm), &bm);
    GetObject(hpal, sizeof(int), &ncol);
    if (bits == 0)
        bits = bm.bmPlanes * bm.bmBitsPixel;
    bi = (BITMAPINFOHEADER *)GlobalLock(GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + 256 * 4));
    if (!bi)
        return NULL;
    bi->biSize = sizeof(BITMAPINFOHEADER);
    bi->biWidth = bm.bmWidth;
    bi->biHeight = bm.bmHeight;
    bi->biPlanes = 1;
    bi->biBitCount = (WORD)bits;
    bi->biCompression = compression;
    bi->biSizeImage = 0;
    bi->biXPelsPerMeter = 0;
    bi->biYPelsPerMeter = 0;
    bi->biClrUsed = 0;
    bi->biClrImportant = 0;
    if (bi->biClrUsed == 0 && bi->biBitCount <= 8)
        bi->biClrUsed = 1 << bi->biBitCount;
    if (compression == BI_BITFIELDS) {
        masks = (DWORD *)((BYTE *)bi + bi->biSize);
        switch (bits) {
        case 16:
            masks[0] = 0xf800;
            masks[1] = 0x07e0;
            masks[2] = 0x001f;
            break;
        case 24:
        case 32:
            masks[0] = 0x0000ff;
            masks[1] = 0x00ff00;
            masks[2] = 0xff0000;
            break;
        }
    }
    dc = CreateCompatibleDC(NULL);
    hpal = SelectPalette(dc, hpal, FALSE);
    RealizePalette(dc);
    SetStretchBltMode(dc, HALFTONE);
    /* first call fills in biSizeImage */
    GetDIBits(dc, hbm, 0, bi->biHeight, NULL, (BITMAPINFO *)bi, usage);
    if (bi->biClrUsed == 0 && bi->biBitCount <= 8)
        bi->biClrUsed = 1 << bi->biBitCount;
    if (bi->biSizeImage == 0)
        bi->biSizeImage = ((DWORD)bi->biBitCount * bi->biWidth + 31) / 32 * 4 * bi->biHeight;
    if (bi->biSizeImage == 0) {
        bi->biSizeImage = ((DWORD)bi->biBitCount * bi->biWidth + 31) / 32 * 4 * bi->biHeight;
        if (compression != BI_RGB)
            bi->biSizeImage = bi->biSizeImage * 3 / 2;
    }
    GlobalUnlock(GlobalHandle(bi));
    p = (BITMAPINFOHEADER *)GlobalLock(GlobalReAlloc(GlobalHandle(bi),
                                       bi->biClrUsed * 4 + bi->biSize + bi->biSizeImage, 0));
    if (p) {
        n = GetDIBits(dc, hbm, 0, p->biHeight, DIB_PTR(p), (BITMAPINFO *)p, usage);
        if (p->biClrUsed == 0 && p->biBitCount <= 8)
            p->biClrUsed = 1 << p->biBitCount;
        if (p->biSizeImage == 0)
            p->biSizeImage = ((DWORD)p->biBitCount * p->biWidth + 31) / 32 * 4 * p->biHeight;
        if (n == 0) {           /* GetDIBits failed */
            GlobalUnlock(GlobalHandle(p));
            GlobalFree(GlobalHandle(p));
            p = NULL;
        }
    } else {
        GlobalUnlock(GlobalHandle(bi));
        GlobalFree(GlobalHandle(bi));
        p = NULL;
    }
    SelectPalette(dc, hpal, FALSE);
    DeleteDC(dc);
    return p;
}

/* 0x00403d20 */
HBITMAP BitmapFromDib(BITMAPINFOHEADER *bi, HPALETTE hpal, UINT usage)
{
    HDC dc;
    HPALETTE old;
    HBITMAP hbm;
    DWORD init = CBM_INIT;

    if (!bi)
        return NULL;
    if (usage == (UINT)-1) {
        /* 6 is CBM_INIT | 2, a flag Windows does not define for CreateDIBitmap */
        if (bi->biCompression == BI_RGB || bi->biCompression == BI_BITFIELDS)
            init = 6;
        if (usage == (UINT)-1)
            usage = DIB_RGB_COLORS;
    }
    dc = GetDC(NULL);
    if (hpal) {
        old = SelectPalette(dc, hpal, FALSE);
        RealizePalette(dc);
    }
    SetStretchBltMode(dc, HALFTONE);
    hbm = CreateDIBitmap(dc, bi, init, DIB_PTR(bi), (BITMAPINFO *)bi, usage);
    if (hpal && old)
        SelectPalette(dc, old, FALSE);
    ReleaseDC(NULL, dc);
    return hbm;
}

/* 0x00403df0: make the DIB's colour table palette indices (DIB_PAL_COLORS) or RGB values
 * read from the palette (DIB_RGB_COLORS) */
BOOL DibSetUsage(BITMAPINFOHEADER *bi, HPALETTE hpal, UINT usage)
{
    PALETTEENTRY pe[256];
    RGBQUAD *rgb;
    WORD *idx;
    int n, i;

    if (!hpal)
        hpal = (HPALETTE)GetStockObject(DEFAULT_PALETTE);
    if (!bi)
        return FALSE;
    n = DIB_NUM_COLORS(bi);
    if (n == 3 && bi->biCompression == BI_BITFIELDS)
        n = 0;
    if (n > 0) {
        rgb = (RGBQUAD *)((BYTE *)bi + bi->biSize);
        idx = (WORD *)rgb;
        switch (usage) {
        case DIB_PAL_COLORS:
        case DIB_PAL_INDICES:
            for (i = 0; i < n; i++)
                *idx++ = (WORD)i;
            break;
        default:
            if (n >= 256)
                n = 256;
            GetPaletteEntries(hpal, 0, n, pe);
            for (i = 0; i < n; i++) {
                rgb[i].rgbRed = pe[i].peRed;
                rgb[i].rgbGreen = pe[i].peGreen;
                rgb[i].rgbBlue = pe[i].peBlue;
                rgb[i].rgbReserved = 0;
            }
            break;
        }
    }
    return TRUE;
}

MATCH_PAD(StretchDibBlt, 1)
/* 0x00403ed0: x, y, dx, dy, the DIB, x0, y0, dx0, dy0, rop, usage. -1 sizes mean the DIB's. */
BOOL StretchDibBlt(HDC dc, int x, int y, int dx, int dy, BITMAPINFOHEADER *bi, int x0, int y0,
                   int dx0, int dy0, DWORD rop, UINT usage)
{
    if (!bi)
        return FALSE;
    if (dx0 == -1 && dy0 == -1) {
        dx0 = bi->biWidth;
        dy0 = bi->biHeight;
    }
    if (dx == -1 && dy == -1) {
        dx = dx0;
        dy = dy0;
    }
    return StretchDIBits(dc, x, y, dx, dy, x0, y0, dx0, dy0, DIB_PTR(bi), (BITMAPINFO *)bi, usage, rop);
}

/* 0x00403f60 */
BITMAPINFOHEADER *CopyDib(BITMAPINFOHEADER *bi)
{
    BITMAPINFOHEADER *p;
    DWORD size;

    if (!bi)
        return NULL;
    p = (BITMAPINFOHEADER *)GlobalLock(GlobalAlloc(GMEM_MOVEABLE,
                                       bi->biClrUsed * 4 + bi->biSizeImage + bi->biSize));
    if (p) {
        size = bi->biClrUsed * 4 + bi->biSizeImage + bi->biSize;
        memcpy(p, bi, size);
    }
    return p;
}

/* 0x00403fb0: a blank DIB with the default 16 colours in its colour table (repeated) */
BITMAPINFOHEADER *CreateDib(int bits, int dx, int dy)
{
    BITMAPINFOHEADER *bi;
    int row, i;
    DWORD *rgb;

    row = (((dx * bits) / 8 + 3) & ~3) * dy;
    bi = (BITMAPINFOHEADER *)GlobalLock(GlobalAlloc(GHND, row + sizeof(BITMAPINFOHEADER) + 256 * 4));
    if (!bi)
        return NULL;
    bi->biSize = sizeof(BITMAPINFOHEADER);
    bi->biWidth = dx;
    bi->biHeight = dy;
    bi->biPlanes = 1;
    bi->biBitCount = (WORD)bits;
    bi->biCompression = 0;
    bi->biSizeImage = row;
    bi->biXPelsPerMeter = 0;
    bi->biYPelsPerMeter = 0;
    bi->biClrUsed = 0;
    bi->biClrImportant = 0;
    if (bits == 4)
        bi->biClrUsed = 16;
    else if (bits == 8)
        bi->biClrUsed = 256;
    rgb = (DWORD *)((BYTE *)bi + bi->biSize);
    for (i = 0; i < (int)bi->biClrUsed / 16; i++) {
        *rgb++ = 0x000000;
        *rgb++ = 0x800000;
        *rgb++ = 0x008000;
        *rgb++ = 0x808000;
        *rgb++ = 0x000080;
        *rgb++ = 0x800080;
        *rgb++ = 0x008080;
        *rgb++ = 0xc0c0c0;
        *rgb++ = 0x808080;
        *rgb++ = 0xff0000;
        *rgb++ = 0x00ff00;
        *rgb++ = 0xffff00;
        *rgb++ = 0x0000ff;
        *rgb++ = 0xff00ff;
        *rgb++ = 0x00ffff;
        *rgb++ = 0xffffff;
    }
    return bi;
}

/* 0x00404120: re-encode a DIB at another depth through a bitmap */
BITMAPINFOHEADER *DibToDib(BITMAPINFOHEADER *bi, UINT bits, DWORD compression)
{
    HPALETTE hpal = NULL;
    HBITMAP hbm;
    BITMAPINFOHEADER *p;

    if (!bi)
        return NULL;
    if (DIB_NUM_COLORS(bi) > 3)
        hpal = CreateDibPalette(bi);
    hbm = BitmapFromDib(bi, hpal, (UINT)-1);
    if (hbm)
        p = DibFromBitmap(hbm, compression, bits, hpal, 0);
    else
        p = NULL;
    if (hbm)
        DeleteObject(hbm);
    if (hpal)
        DeleteObject(hpal);
    return p;
}

/* 0x004041b0 */
void DibMap8(BYTE *p, DWORD n, const BYTE *map)
{
    while (n) {
        *p = map[*p];
        p++;
        n--;
    }
}

/* 0x004041e0 */
void DibMap4(BYTE *p, DWORD n, const BYTE *map)
{
    while (n) {
        *p = (BYTE)(map[*p >> 4] << 4 | map[*p & 15]);
        p++;
        n--;
    }
}

/* 0x00404220: map the pixel values of RLE8 data in place (n is not used: the data's end code
 * stops it) */
void DibMapRle8(BYTE *p, DWORD n, const BYTE *map)
{
    BYTE c, k;

    (void)n;
    for (;;) {
        c = p[0];
        k = p[1];
        p++;
        if (c == 0) {
            p++;
            switch (k) {
            case 0:             /* end of line */
                continue;
            case 1:             /* end of bitmap */
                return;
            case 2:             /* delta */
                p++;
                p++;
                continue;
            default:            /* k literal pixels, padded to a word */
                for (c = k; c; c--) {
                    p++;
                    p[-1] = map[p[-1]];
                }
                if (k & 1)
                    p++;
                continue;
            }
        } else {                /* a run: count, value */
            p++;
            p[-1] = map[k];
        }
    }
}

/* 0x00404280: RLE4 is not done */
void DibMapRle4(BYTE *p, DWORD n, const BYTE *map)
{
    (void)p;
    (void)n;
    (void)map;
}

/* 0x00404290: map a DIB's pixels to hpal's nearest colours and give it hpal's colour table */
void DibMapToPalette(BITMAPINFOHEADER *bi, HPALETTE hpal)
{
    BYTE map[256];
    PALETTEENTRY pe;
    RGBQUAD *rgb;
    int npal = 0, n, i;
    DWORD size;
    BYTE *bits;

    if (!hpal || !bi)
        return;
    rgb = (RGBQUAD *)((BYTE *)bi + bi->biSize);
    GetObject(hpal, sizeof(int), &npal);
    n = DIB_NUM_COLORS(bi);
    size = bi->biSizeImage;
    if (size == 0)
        size = ((DWORD)bi->biBitCount * bi->biWidth + 31) / 32 * 4 * bi->biHeight;
    for (i = 0; i < n; i++)
        map[i] = (BYTE)GetNearestPaletteIndex(hpal, RGB(rgb[i].rgbRed, rgb[i].rgbGreen, rgb[i].rgbBlue));
    bits = DIB_PTR(bi);
    bi->biClrUsed = npal;
    /* BUG: the resized block is used where it was (bi, and the caller's pointer, are not
     * updated); nothing calls this */
    if (npal > n) {             /* grow the colour table: move the bits up */
        GlobalUnlock(GlobalHandle(bi));
        GlobalLock(GlobalReAlloc(GlobalHandle(bi), npal * 4 + bi->biSize + size, 0));
        memmove(DIB_PTR(bi), bits, size);
        bits = DIB_PTR(bi);
    } else if (npal < n) {      /* shrink it: move the bits down */
        memcpy(DIB_PTR(bi), bits, size);
        GlobalUnlock(GlobalHandle(bi));
        GlobalLock(GlobalReAlloc(GlobalHandle(bi), npal * 4 + bi->biSize + size, 0));
        bits = DIB_PTR(bi);
    }
    switch (bi->biCompression) {
    case BI_RGB:
        if (bi->biBitCount == 8)
            DibMap8(bits, size, map);
        else
            DibMap4(bits, size, map);
        break;
    case BI_RLE8:
        DibMapRle8(bits, size, map);
        break;
    case BI_RLE4:
        DibMapRle4(bits, size, map);
        break;
    }
    for (i = 0; i < npal; i++) {
        GetPaletteEntries(hpal, i, 1, &pe);
        rgb[i].rgbRed = pe.peRed;
        rgb[i].rgbGreen = pe.peGreen;
        rgb[i].rgbBlue = pe.peBlue;
        rgb[i].rgbReserved = 0;
    }
}

/* 0x00404520: on a 256-colour display, take over the static colours (SYSPAL_NOSTATIC) and give
 * hpal the system's black and white at its ends */
void SetPaletteStatic(HPALETTE hpal)
{
    PALETTEENTRY pe[256];
    HWND w;
    HDC dc;
    HPALETTE old;
    int n, nstatic, half, i, k;

    w = GetActiveWindow();
    dc = GetDC(w);
    n = GetDeviceCaps(dc, SIZEPALETTE);
    nstatic = GetDeviceCaps(dc, NUMRESERVED);
    if ((GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE) && n <= 256) {
        SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
        SetSystemPaletteUse(dc, SYSPAL_STATIC);
        old = SelectPalette(dc, hpal, FALSE);
        RealizePalette(dc);
        SelectPalette(dc, old, FALSE);
        GetSystemPaletteEntries(dc, 0, n, pe);
        half = nstatic / 2;
        for (i = 0; i < half; i++)
            pe[i].peFlags = 0;
        for (k = i; k < n - half; k++)
            pe[k].peFlags = PC_NOCOLLAPSE;
        for (; k < n; k++)
            pe[k].peFlags = 0;
        for (i = 0; i < half; i++) {
            pe[i].peRed = (BYTE)i;
            pe[i].peFlags = PC_EXPLICIT;
        }
        for (i = n - half; i < n; i++) {
            pe[i].peRed = (BYTE)i;
            pe[i].peFlags = PC_EXPLICIT;
        }
        ResizePalette(hpal, n);
        SetPaletteEntries(hpal, 0, n, pe);
    }
    ReleaseDC(w, dc);
}

/* 0x00404680 */
HPALETTE CopyPalette(HPALETTE hpal)
{
    LOGPALETTE *pal;
    int n = 0;
    HPALETTE p;

    if (!hpal)
        return NULL;
    GetObject(hpal, sizeof(int), &n);
    if (n == 0)
        return NULL;
    pal = (LOGPALETTE *)LocalAlloc(LPTR, n * 4 + 8);
    if (!pal)
        return NULL;
    pal->palVersion = 0x300;
    pal->palNumEntries = (WORD)n;
    GetPaletteEntries(hpal, 0, n, pal->palPalEntry);
    p = CreatePalette(pal);
    LocalFree(pal);
    return p;
}
