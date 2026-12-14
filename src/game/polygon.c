/* polygon.c: Cinematronics' scan-line polygon filler (the Win16 build's asserts name the file).
 *
 * Polygons of up to four points are scanned into an edge table, one entry per screen row, then
 * filled with a colour, copied from another buffer of the same size, or texture-mapped (four
 * points only: each edge walks one side of the texture, affine, 16.16 fixed point). Used for the
 * board squares and the faces of the cube.
 *
 * The original's inner loops are inline assembler (`__asm` blocks: they force an ebp frame and
 * `push edi` / `rep stosb`); here they are plain C that does the same.
 */
#include "endorfun.h"

/* 0x00427000 */ BYTE *poly_bits;                 /* the 8-bit screen buffer being drawn into */
/* 0x00427004 */ int poly_unused;                 /* second argument of poly_init, never read */
/* 0x00427008 */ int poly_clip_xmin;
/* 0x0042700c */ int poly_clip_xmax;
/* 0x00427010 */ int poly_clip_ymin;
/* 0x00427014 */ int poly_clip_ymax;
/* 0x00427018 */ int poly_row_offset[POLY_MAX_ROWS];  /* byte offset of each row in poly_bits */
/* 0x00427798 */ int poly_du;                     /* texture step along an edge (16.16) */
/* 0x0042779c */ int poly_dv;
/* 0x004277a0 */ int poly_u;                      /* texture position along an edge (16.16) */
/* 0x004277a4 */ int poly_v;
/* 0x004277a8 */ int poly_u_end;                  /* where the edge's texture side ends */
/* 0x004277ac */ int poly_v_end;
/* 0x004277b0 */ int poly_ymin;                   /* rows the polygon covers */
/* 0x004277b4 */ int poly_ymax;
/* 0x004277b8 */ PolyEdge poly_edges[POLY_MAX_ROWS];
/* 0x0042ac38 */ int poly_tex_w;                  /* texture size, 16.16 */
/* 0x0042ac3c */ int poly_tex_h;

/* 0x004026c0 */
void poly_init(RECT_I *clip, int unused, BYTE *bits, int pitch, int rows)
{
    int i, off;

    poly_bits = bits;
    poly_unused = unused;
    poly_tex_w = 64 << 16;
    poly_tex_h = 64 << 16;
    poly_set_clip(clip);
    for (i = 0, off = 0; i < rows; i++, off += pitch)
        poly_row_offset[i] = off;
}

/* 0x00402710 */
void poly_set_clip(RECT_I *clip)
{
    poly_clip_xmin = clip->x;
    poly_clip_ymin = clip->y;
    poly_clip_xmax = clip->w + clip->x - 1;
    poly_clip_ymax = clip->h + clip->y - 1;
}

/* 0x00402740: one point of an edge on row y. The first point of a row is kept; a second one
 * makes the span, in left-to-right order; later ones widen it. Rows outside the clip are
 * dropped (note: the last clip row, poly_clip_ymax, is dropped too). */
void poly_add_point(int x, int y)
{
    PolyEdge *e;

    if (poly_clip_ymin > y || poly_clip_ymax <= y)
        return;
    e = &poly_edges[y];
    switch (e->count) {
    case 0:
        e->count = 1;
        e->x0 = x;
        e->u0 = poly_u;
        e->v0 = poly_v;
        break;
    case 1:
        e->count = 2;
        if (e->x0 < x) {
            e->x1 = x;
            e->u1 = poly_u;
            e->v1 = poly_v;
        } else {
            e->x1 = e->x0;
            e->u1 = e->u0;
            e->v1 = e->v0;
            e->x0 = x;
            e->u0 = poly_u;
            e->v0 = poly_v;
        }
        break;
    case 2:
        if (e->x0 > x) {
            e->x0 = x;
            e->u0 = poly_u;
            e->v0 = poly_v;
        } else if (e->x1 < x) {
            e->x1 = x;
            e->u1 = poly_u;
            e->v1 = poly_v;
        }
        break;
    }
}

/* 0x00402870: walk the edge (x0,y0)-(x1,y1) with Bresenham, adding a point on each row it
 * crosses. side 1 to 4 is the side of the texture the edge maps to (top, right, bottom, left),
 * 0 for none. Horizontal edges add nothing (their ends come from the other edges). */
void poly_scan_edge(int x0, int y0, int x1, int y1, int side)
{
    int dx, dy, sx, sy, len, err, dx2, dy2, last_y, i;

    sx = 1;
    sy = 1;
    dx = x1 - x0;
    dy = y1 - y0;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    }
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    }
    len = dx + dy;
    if (len == 0)
        return;
    switch (side) {
    case 1:
        poly_u = 0x8000;
        poly_v = 0x8000;
        poly_du = poly_tex_w / len;
        poly_v_end = 0x8000;
        poly_dv = 0;
        poly_u_end = poly_tex_w - 0x18000;
        break;
    case 2:
        poly_v = 0x8000;
        poly_dv = poly_tex_h / len;
        poly_du = 0;
        poly_v_end = poly_tex_h - 0x18000;
        poly_u = poly_tex_w - 0x18000;
        poly_u_end = poly_u;
        break;
    case 3:
        poly_u = 0x8000;
        poly_du = poly_tex_w / len;
        poly_dv = 0;
        poly_u_end = poly_tex_w - 0x18000;
        poly_v = poly_tex_h - 0x18000;
        poly_v_end = poly_v;
        break;
    case 4:
        poly_v = 0x8000;
        poly_u = 0x8000;
        poly_dv = poly_tex_h / len;
        poly_u_end = 0x8000;
        poly_du = 0;
        poly_v_end = poly_tex_h - 0x18000;
        break;
    }
    if (dx == 0) {                      /* vertical */
        if (y1 > y0) {
            do {
                poly_add_point(x0, y0++);
                poly_u += poly_du;
                poly_v += poly_dv;
            } while (y0 <= y1);
        } else if (y1 < y0) {
            do {
                poly_add_point(x0, y0--);
                poly_u += poly_du;
                poly_v += poly_dv;
            } while (y0 >= y1);
        } else {
            poly_add_point(x0, y0);
            poly_add_point(x0, y0);
        }
        return;
    }
    if (dy == 0)
        return;
    dx2 = dx * 2;
    dy2 = dy * 2;
    err = dy2 - dx;
    last_y = y0 - 1;
    for (i = 0; i <= len; i++) {
        if (y0 != last_y) {
            last_y = y0;
            poly_add_point(x0, y0);
        }
        while (err >= 0) {
            y0 += sy;
            if (y1 == y0) {             /* the last row ends exactly at the texture's corner */
                poly_u = poly_u_end;
                poly_v = poly_v_end;
                poly_add_point(x1, y1);
                return;
            }
            err -= dx2;
            i++;
            poly_u += poly_du;
            poly_v += poly_dv;
            if (y0 != last_y) {
                last_y = y0;
                poly_add_point(x0, y0);
            }
        }
        x0 += sx;
        err += dy2;
        poly_u += poly_du;
        poly_v += poly_dv;
    }
}

/* 0x00402bd0: scan n points (2 to 4) into the edge table. Four points are a textured quad. */
void poly_scan(int n, POINT3_I *pts)
{
    int i, y;

    poly_ymax = 0;
    poly_ymin = 480;
    for (i = 0; i < n; i++) {
        if (pts[i].y > poly_ymax)
            poly_ymax = pts[i].y;
        if (pts[i].y < poly_ymin)
            poly_ymin = pts[i].y;
    }
    if (poly_ymin < 0)
        poly_ymin = 0;
    if (poly_ymax > poly_clip_ymax)
        poly_ymax = poly_clip_ymax;
    for (y = poly_ymin; y <= poly_ymax; y++)
        poly_edges[y].count = 0;
    if (n == 4) {
        poly_scan_edge(pts[0].x, pts[0].y, pts[1].x, pts[1].y, 1);
        poly_scan_edge(pts[1].x, pts[1].y, pts[2].x, pts[2].y, 2);
        poly_scan_edge(pts[3].x, pts[3].y, pts[2].x, pts[2].y, 3);
        poly_scan_edge(pts[0].x, pts[0].y, pts[3].x, pts[3].y, 4);
        return;
    }
    poly_scan_edge(pts[0].x, pts[0].y, pts[n - 1].x, pts[n - 1].y, 0);
    if (n > 1)
        poly_scan_edge(pts[0].x, pts[0].y, pts[1].x, pts[1].y, 0);
    if (n > 2)
        poly_scan_edge(pts[1].x, pts[1].y, pts[2].x, pts[2].y, 0);
    if (n > 3)
        poly_scan_edge(pts[2].x, pts[2].y, pts[3].x, pts[3].y, 0);
}

/* 0x00402d60 */
void poly_fill(int n, POINT3_I *pts, BYTE color)
{
    int y;
    PolyEdge *e;

    poly_scan(n, pts);
    for (y = poly_ymin; y <= poly_ymax; y++) {
        e = &poly_edges[y];
        if (e->count == 1)
            poly_bits[poly_row_offset[y] + e->x0] = color;
        else if (e->count != 0)
            memset(poly_bits + poly_row_offset[y] + e->x0, color, e->x1 - e->x0 + 1);  /* __asm rep stosb */
    }
}

/* 0x00402e00 */
void poly_fill_triangle(POINT3_I *a, POINT3_I *b, POINT3_I *c, BYTE color)
{
    POINT3_I pts[3];

    pts[0] = *a;
    pts[1] = *b;
    pts[2] = *c;
    poly_fill(3, pts, color);
}

/* 0x00402e60: texture-map a quad. Texture modes: 0 copies the texels, 2 replaces texel 0 with
 * tex->zero_color, 1 shows the background texture where a texel is 0. */
void poly_texture(POINT3_I *pts, Texture *tex)
{
    int shift, mask, y, n, du, dv, u, v;
    BYTE *dst;
    BYTE c;
    unsigned idx;
    PolyEdge *e;

    poly_tex_w = (WORD)tex->x << 16;
    poly_tex_h = (WORD)tex->y << 16;
    shift = 1;
    if (tex->x > 2) {
        do
            shift++;
        while ((1 << shift) < tex->x);
    }
    mask = tex->y * tex->x - 1;
    poly_scan(4, pts);
    du = dv = 0;    /* BUG: uninitialised in the original when a row has a single point */
    for (y = poly_ymin; y <= poly_ymax; y++) {
        e = &poly_edges[y];
        if (e->count == 0)
            continue;
        if (e->count == 1) {
            n = 1;
        } else {
            n = e->x1 - e->x0 + 1;
            du = (e->u1 - e->u0) / n;
            dv = (e->v1 - e->v0) / n;
        }
        u = e->u0;
        v = (WORD)tex->y * 65536 - e->v0;  /* the texture's rows run bottom to top */
        dv = -dv;
        dst = poly_bits + poly_row_offset[y] + e->x0;
        if (tex->mode == 0) {
            /* __asm: the counter is a 16-bit word */
            WORD k = (WORD)n;
            do {
                idx = ((((unsigned)v >> 16) << shift) + ((unsigned)u >> 16)) & mask;
                *dst++ = tex->bits[idx];
                u += du;
                v += dv;
            } while (--k);
        } else if (tex->mode == 2) {
            WORD k = (WORD)n;
            BYTE zero = tex->zero_color;
            do {
                idx = ((((unsigned)v >> 16) << shift) + ((unsigned)u >> 16)) & mask;
                c = tex->bits[idx];
                *dst++ = c ? c : zero;
                u += du;
                v += dv;
            } while (--k);
        } else if (tex->mode == 1) {
            while (n--) {
                idx = (((((unsigned)v >> 16) & 0xffff) << shift) + (((unsigned)u >> 16) & 0xffff)) & mask;
                c = tex->bits[idx];
                if (c == 0)
                    c = tex->background[idx];
                *dst++ = c;
                u += du;
                v += dv;
            }
        }
    }
}

/* 0x004030e0: copy the polygon's pixels from src, a buffer laid out like poly_bits */
void poly_copy(int n, POINT3_I *pts, BYTE *src)
{
    int y;
    PolyEdge *e;
    int off;

    poly_scan(n, pts);
    for (y = poly_ymin; y <= poly_ymax; y++) {
        e = &poly_edges[y];
        if (e->count == 0)
            continue;
        off = poly_row_offset[y] + e->x0;
        if (e->count == 1)
            poly_bits[off] = src[off];
        else
            memcpy(poly_bits + off, src + off, e->x1 - e->x0 + 1);   /* __asm rep movsb */
    }
}
