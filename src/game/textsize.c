/* textsize.c: the size of a string in a window's font (0x00408f90, one object). */
#include "endorfun.h"

/* 0x00408f90: width and height of text as GetTextExtentPoint32 measures it in hwnd's DC */
void text_size(HWND hwnd, const char *text, int *width, int *height)
{
    HDC dc = GetDC(hwnd);
    SIZE sz;

    sz.cx = 0;
    sz.cy = 0;
    if (GetTextExtentPoint32(dc, text, lstrlen(text), &sz)) {
        if (height)
            *height = sz.cy;
        if (width)
            *width = sz.cx;
    }
    ReleaseDC(hwnd, dc);
}
