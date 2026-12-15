/* ilbm.c: the IFF picture loader (0x00409290-0x00409f70, one object).
 *
 * Reads the chunky "PBM " form of IFF (Deluxe Paint II Enhanced's .BBM/.LBM): BMHD, CMAP,
 * CRNG and a ByteRun1 BODY, one byte a pixel, into a bottom-up 8-bit GBitmap. Planar ILBM
 * bodies are not decoded. The file goes through an 11000-byte buffer refilled when fewer than
 * 4000 bytes are left. A picture half the bitmap's size each way is drawn four times,
 * mirrored about both middles (the kaleidoscope backgrounds).
 *
 * Chunk readers return 2 to go on, 1 on a read error and 0 when the BODY is done.
 * See docs/FORMATS.md.
 */
#include "endorfun.h"

#ifdef MATCHING
#pragma function(memcmp)
#endif

#define ILBM_BUFFER 11000
#define ILBM_LOW 4000

/* 0x0042ce74 */ int ilbm_width;
/* 0x0042ce78 */ HFILE ilbm_file;
/* 0x0042cef4 */ int ilbm_compression;
/* 0x0042cef8 */ BYTE *ilbm_bits;           /* where the BODY goes */
/* 0x0042ce70 */ int ilbm_height;           /* declared out of address order: see docs/MATCHING.md */
/* 0x0042cefc */ int ilbm_unused;           /* set to 3, never read */
/* 0x0042cf00 */ int ilbm_planes;
/* 0x0042cf04 */ int ilbm_pos;              /* read position in ilbm_buffer */
/* 0x0042cf08 */ BYTE *ilbm_buffer;
/* 0x0042cf0c */ BYTE *ilbm_cmap;           /* 768 bytes: the last CMAP, 6 bits a component */
/* 0x0042cf10 */ int ilbm_fill;             /* bytes in ilbm_buffer (always ILBM_BUFFER) */

/* 0x00409290: 0, or 2 when out of memory */
int ilbm_init(void)
{
    ilbm_buffer = (BYTE *)mem_alloc(ILBM_BUFFER);
    ilbm_cmap = (BYTE *)mem_alloc(0x300);
    if (ilbm_buffer && ilbm_cmap)
        return 0;
    return 2;
}

/* 0x004092d0 */
void ilbm_free(void)
{
    mem_free(ilbm_buffer);
    mem_free(ilbm_cmap);
}

/* 0x004092f0: IFF chunks are padded to an even size */
int ilbm_even(int n)
{
    if (n % 2 == 1)
        return n + 1;
    return n;
}

/* 0x00409310: big-endian dword */
unsigned long ilbm_get_long(void)
{
    unsigned long v;

    v = (unsigned long)ilbm_buffer[ilbm_pos++] << 24;
    v |= (unsigned long)ilbm_buffer[ilbm_pos++] << 16;
    v |= (unsigned long)ilbm_buffer[ilbm_pos++] << 8;
    v |= ilbm_buffer[ilbm_pos++];
    return v;
}

/* 0x00409390: big-endian word */
int ilbm_get_word(void)
{
    int v;

    v = ilbm_buffer[ilbm_pos++] << 8;
    v |= ilbm_buffer[ilbm_pos++];
    return v;
}

/* 0x004093d0: move what is left to the front and read as much as was used. 1 on error.
 * A short read at the end of the file leaves stale bytes in the buffer; ilbm_fill is not
 * changed. */
int ilbm_refill(void)
{
    int n;

#ifdef MATCHING
    /* the regions overlap: the original's inline rep movsd copies forward, which is safe */
    memcpy(ilbm_buffer, ilbm_buffer + ilbm_pos, ilbm_fill - ilbm_pos);
#else
    memmove(ilbm_buffer, ilbm_buffer + ilbm_pos, ilbm_fill - ilbm_pos);
#endif
    n = _lread(ilbm_file, ilbm_buffer + (ilbm_fill - ilbm_pos), ilbm_pos);
    ilbm_pos = 0;
    if (n == -1) {
        _lclose(ilbm_file);
        ilbm_file = 0;
        return 1;
    }
    return 0;
}

/* 0x00409450: skip a chunk ID */
void ilbm_skip_id(void)
{
    ilbm_pos += 4;
}

/* 0x00409460: decode a ByteRun1 BODY into ilbm_bits (rows of dword-padded width, bottom up) */
int ilbm_read_body(void)
{
    int stride = ilbm_width;
    BYTE *dst;
    int x, y, n, c;

    if (ilbm_width % 4)
        stride = ilbm_width - ilbm_width % 4 + 4;
    dst = ilbm_bits + (ilbm_height - 1) * stride;
    ilbm_skip_id();
    ilbm_skip_id(); /* and the size */
    for (y = 0; y < ilbm_height; y++) {
        x = 0;
        do {
            if ((unsigned)(ilbm_fill - ilbm_pos) <= ILBM_LOW && ilbm_refill())
                return 1;
            c = ilbm_buffer[ilbm_pos++];
            if (c & 0x80) {
                /* 0x80, the no-op, repeats the next byte 129 times */
                n = 0x81 - (c & 0x7f);
                c = ilbm_buffer[ilbm_pos++];
                if (n > 0) {
                    memset(dst, c, n);
                    dst += n;
                    x += n;
                }
            } else {
                n = (c & 0x7f) + 1;
                x += n;
                while (n--)
                    *dst++ = ilbm_buffer[ilbm_pos++];
            }
        } while (x < ilbm_width);
        dst -= ilbm_width + stride; /* assumes the row ended exactly at ilbm_width */
    }
    return 0;
}

/* 0x004095b0: decode a BODY into a bitmap twice its size each way, mirrored into all four
 * quarters. No row padding: the doubled width must be a multiple of 4. */
int ilbm_read_body_mirrored(void)
{
    int w = ilbm_width;
    int w2 = w * 2;
    BYTE *bl = ilbm_bits;                                  /* bottom row, from the left */
    BYTE *br = ilbm_bits + w2 - 1;                         /* bottom row, from the right */
    BYTE *tl = ilbm_bits + (ilbm_height * 2 - 1) * w2;     /* top row, from the left */
    BYTE *tr = tl + w2 - 1;                                /* top row, from the right */
    int x, y, n, c;

    ilbm_skip_id();
    ilbm_skip_id();
    for (y = 0; y < ilbm_height; y++) {
        x = 0;
        do {
            if ((unsigned)(ilbm_fill - ilbm_pos) <= ILBM_LOW && ilbm_refill())
                return 1;
            c = ilbm_buffer[ilbm_pos++];
            if (c & 0x80) {
                n = 0x81 - (c & 0x7f);
                c = ilbm_buffer[ilbm_pos++];
                if (n > 0) {
                    x += n;
                    do {
                        *br-- = (BYTE)c;
                        *bl++ = (BYTE)c;
                        *tr-- = (BYTE)c;
                        *tl++ = (BYTE)c;
                    } while (--n);
                }
            } else {
                n = (c & 0x7f) + 1;
                x += n;
                do {
                    c = ilbm_buffer[ilbm_pos++];
                    *br-- = (BYTE)c;
                    *bl++ = (BYTE)c;
                    *tr-- = (BYTE)c;
                    *tl++ = (BYTE)c;
                } while (--n);
            }
        } while (ilbm_width > x);
        bl += w;
        tr -= w;
        tl -= 3 * w;
        br += 3 * w;
    }
    return 0;
}

/* 0x00409710: BMHD: width, height, planes, compression */
int ilbm_read_bmhd(void)
{
    int size;

    ilbm_skip_id();
    ilbm_width = 0;
    ilbm_height = 0;
    ilbm_planes = 0;
    size = ilbm_even((int)ilbm_get_long());
    if ((unsigned)(ilbm_fill - ilbm_pos) < (unsigned)size && ilbm_refill())
        return 1;
    ilbm_width = ilbm_get_word();
    ilbm_height = ilbm_get_word();
    ilbm_pos += 4;                          /* x, y */
    ilbm_planes = ilbm_buffer[ilbm_pos++];
    ilbm_pos++;                             /* masking */
    ilbm_compression = ilbm_buffer[ilbm_pos++];
    size -= 11;
    if (size > 0)
        ilbm_pos += size;
    return 2;
}

/* 0x004097c0: skip a chunk */
int ilbm_skip_chunk(void)
{
    unsigned size;

    ilbm_skip_id();
    size = (unsigned)ilbm_even((int)ilbm_get_long());
    while ((unsigned)(ilbm_fill - ilbm_pos) < size) {
        size -= ilbm_fill - ilbm_pos;
        ilbm_pos = ilbm_fill;
        if (ilbm_refill())
            return 1;
    }
    ilbm_pos += size;
    return 2;
}

/* 0x00409820: CMAP: kept in ilbm_cmap as 6-bit components */
int ilbm_read_cmap(void)
{
    int n, i;

    ilbm_skip_id();
    n = ilbm_even((int)ilbm_get_long()) / 3;
    if (ilbm_refill())
        return 1;
    if (ilbm_cmap) {
        for (i = 0; i < 3 * n; i++)
            ilbm_buffer[i] >>= 2;
        memcpy(ilbm_cmap, ilbm_buffer, 3 * n);
    }
    ilbm_pos += 3 * n;
    return ilbm_refill() ? 1 : 2;
}

MATCH_PAD(ilbm_read_crng, 1)
/* 0x004098b0: CRNG: one colour-cycling range (up to 16; a range of one colour is dropped).
 * index 0 starts the list again. */
int ilbm_read_crng(int index, ColourCycles *cycles)
{
    ColourCycle *c;
    int flags, v;

    if (index == 0)
        cycles->count = 0;
    if (cycles->count == 16)
        return ilbm_skip_chunk();
    c = &cycles->cycle[cycles->count++];
    ilbm_skip_id();
    ilbm_even((int)ilbm_get_long());
    if (ilbm_refill())
        return 1;
    ilbm_get_word();                        /* pad */
    c->rate = (short)ilbm_get_word();
    flags = ilbm_get_word();
    v = ilbm_get_word();
    c->low = (BYTE)(v >> 8);
    c->high = (BYTE)v;
    c->acc = 0;
    c->active = 0;
    if (flags & 2) {                        /* reverse */
        BYTE t = c->high;
        c->high = c->low;
        c->low = t;
    }
    if (c->low == c->high)
        cycles->count--;
    return ilbm_refill() ? 1 : 2;
}

/* 0x00409970: load a picture into a new bitmap of max_w x max_h (or the picture's size when
 * max_w is 0), taking its palette and colour cycles. 0 when done (also when a chunk could not
 * be read), 1 when the file cannot be read or the picture is bigger than max_w x max_h, 2 when
 * the bitmap cannot be made. */
int ilbm_load(GBitmap *bmp, const char *name, int max_w, int max_h)
{
    OFSTRUCT of;
    int crng = 0;
    int mirrored, w, h, stride, r = 2;

    if (bmp == NULL)
        return 0;
    ilbm_fill = ILBM_BUFFER;
    ilbm_file = OpenFile(name, &of, OF_READ);
    if (ilbm_file == HFILE_ERROR)
        return 1;
    ilbm_unused = 3;
    ilbm_pos = ilbm_fill;
    if (ilbm_refill())
        return 1;
    if (memcmp(ilbm_buffer, "FORM", 4) != 0) {
        _lclose(ilbm_file);
        return 1;
    }
    ilbm_pos = 12;
    if (memcmp(ilbm_buffer + 12, "BMHD", 4) == 0)
        r = ilbm_read_bmhd();
    if (r == 1) {
        if (ilbm_file)
            _lclose(ilbm_file);
        return 1;
    }
    stride = ilbm_width;
    if (ilbm_width % 4)
        stride = ilbm_width - ilbm_width % 4 + 4;
    if (max_w) {
        if (stride > max_w || ilbm_height > max_h) {
            _lclose(ilbm_file);
            return 1;
        }
        mirrored = stride * 2 == max_w && ilbm_height * 2 == max_h;
        w = max_w;
        h = max_h;
    } else {
        mirrored = 0;
        w = stride;
        h = ilbm_height;
    }
    do {
        if (memcmp(ilbm_buffer + ilbm_pos, "CMAP", 4) == 0) {
            r = ilbm_read_cmap();
            board_set_palette(ilbm_cmap, 1);
        } else if (memcmp(ilbm_buffer + ilbm_pos, "CRNG", 4) == 0) {
            r = ilbm_read_crng(crng++, &board_cycles);
        } else if (memcmp(ilbm_buffer + ilbm_pos, "BODY", 4) == 0) {
            if (gdrv_create_bitmap(bmp, w, h) != 0) {
                _lclose(ilbm_file);
                return 2;
            }
            ilbm_bits = bmp->bits;
            r = mirrored ? ilbm_read_body_mirrored() : ilbm_read_body();
        } else {
            r = ilbm_skip_chunk();
        }
    } while (r == 2);
    _lclose(ilbm_file);
    return 0;
}

/* 0x00409c30: load a picture's BODY into an existing bitmap: as it is when its width or its
 * height matches, mirrored when it is half the bitmap each way, else not at all. Always 0. */
int ilbm_load_body(GBitmap *bmp, const char *name)
{
    OFSTRUCT of;
    int ret = 0, r = 2, stride;

    ilbm_fill = ILBM_BUFFER;
    ilbm_file = OpenFile(name, &of, OF_READ);
    ilbm_pos = ilbm_fill;
    if (ilbm_file == HFILE_ERROR || ilbm_refill() || memcmp(ilbm_buffer, "FORM", 4) != 0) {
        _lclose(ilbm_file);
        return 0;
    }
    ilbm_pos = 12;
    if (memcmp(ilbm_buffer + 12, "BMHD", 4) == 0)
        r = ilbm_read_bmhd();
    if (r == 1) {
        _lclose(ilbm_file);
        return 0;
    }
    stride = ilbm_width;
    if (ilbm_width % 4)
        stride = ilbm_width - ilbm_width % 4 + 4;
    ilbm_bits = bmp->bits;
    if (stride == bmp->width || ilbm_height == bmp->width) {
        /* BUG: the height is compared with the bitmap's width */
        do {
            if (memcmp(ilbm_buffer + ilbm_pos, "BODY", 4) == 0)
                r = ilbm_read_body();
            else
                r = ilbm_skip_chunk();
        } while (r == 2);
    } else if (stride * 2 == bmp->width && ilbm_height * 2 == bmp->height) {
        do {
            if (memcmp(ilbm_buffer + ilbm_pos, "BODY", 4) == 0)
                r = ilbm_read_body_mirrored();
            else
                r = ilbm_skip_chunk();
        } while (r == 2);
    } else
        ret = 0;
    _lclose(ilbm_file);
    return ret;
}

/* 0x00409dd0: load a picture's palette and colour cycles (up to its BODY) and give the
 * palette to the bitmap. Always 0. */
int ilbm_load_palette(GBitmap *bmp, const char *name)
{
    OFSTRUCT of;
    int r = 2, crng = 0;

    ilbm_fill = ILBM_BUFFER;
    ilbm_file = OpenFile(name, &of, OF_READ);
    ilbm_pos = ilbm_fill;
    if (ilbm_file == HFILE_ERROR || ilbm_refill() || memcmp(ilbm_buffer, "FORM", 4) != 0) {
        _lclose(ilbm_file);
        return 0;
    }
    ilbm_pos = 12;
    if (memcmp(ilbm_buffer + 12, "BMHD", 4) == 0)
        r = ilbm_read_bmhd();
    if (r == 1) {
        _lclose(ilbm_file);
        return 0;
    }
    do {
        if (memcmp(ilbm_buffer + ilbm_pos, "CMAP", 4) == 0) {
            r = ilbm_read_cmap();
            board_set_palette(ilbm_cmap, 0);
            gdrv_bitmap_palette_changed(bmp);
        } else if (memcmp(ilbm_buffer + ilbm_pos, "CRNG", 4) == 0) {
            r = ilbm_read_crng(crng++, &board_cycles);
        } else if (memcmp(ilbm_buffer + ilbm_pos, "BODY", 4) == 0) {
            break;
        } else {
            r = ilbm_skip_chunk();
        }
    } while (r == 2);
    _lclose(ilbm_file);
    return 0;
}
