/* endorfun.h: types, data and functions of the game (src/game).
 *
 * Offsets in the comments are those of the original structures. Structures read from or
 * written to files have fixed-size fields; the others hold pointers and so differ in size
 * on 64-bit systems, which does not matter to the game.
 *
 * The prototypes at the end are made by decomp/tools/symbols.py protos from the C files.
 */
#ifndef ENDORFUN_H
#define ENDORFUN_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "win32.h"

/* --- the 3D library ------------------------------------------------------------------------ */

typedef struct Vec3 {
    float x, y, z;
} Vec3;

typedef struct Matrix {            /* row major, column vectors */
    float m[4][4];
} Matrix;

typedef struct RECT_I {            /* polygon.c's clip rectangle */
    int x, y, w, h;
} RECT_I;

typedef struct POINT3_I {          /* a projected point: screen x, y and view z */
    int x, y;
    float z;
} POINT3_I;

#define POLY_MAX_ROWS 480

typedef struct PolyEdge {          /* 0x1c: a scan line's two ends */
    int count;                     /* +0x00 ends seen (0-2) */
    int x0, u0, v0;                /* +0x04 */
    int x1, u1, v1;                /* +0x10 */
} PolyEdge;

typedef struct Texture {           /* 64 x 64 pixels */
    int x, y;                      /* +0x00 size */
    int bits_per_pixel;            /* +0x08 */
    int mode;                      /* +0x0c 0 solid, 1 0 shows the background, 2 0 is zero_color */
    BYTE *bits;                    /* +0x10 */
    BYTE *background;              /* +0x14 */
    BYTE zero_color;               /* +0x18 */
} Texture;

/* --- gdrv ---------------------------------------------------------------------------------- */

typedef struct GBitmap {           /* 0x25 */
    BITMAPINFOHEADER *dib;         /* +0x00 a DIB (type 2) */
    BYTE *bits_alias;              /* +0x04 */
    BYTE *bits;                    /* +0x08 rows bottom up */
    int width;                     /* +0x0c */
    int height;                    /* +0x10 */
    int stride;                    /* +0x14 */
    char type;                     /* +0x18 1 memory, 2 DIB */
} GBitmap;

typedef struct GdrvLogPalette {
    WORD version;
    WORD count;
    PALETTEENTRY entry[256];
} GdrvLogPalette;

/* --- the board ----------------------------------------------------------------------------- */

typedef struct BoardView {         /* 0x14, ENDORFUN.BVW's EBVW chunk */
    float rot_x, rot_y, rot_z;     /* radians */
    float fov;                     /* degrees */
    float distance;
} BoardView;

typedef struct BoardSquare {       /* 0x64 */
    int colour;                    /* +0x00 */
    Vec3 top[4];                   /* +0x04 the whole square */
    Vec3 inner[4];                 /* +0x34 the part drawn when the squares are not solid */
} BoardSquare;

#pragma pack(push, 1)
typedef struct ColourCycle {       /* 7: an ILBM CRNG range */
    short rate;                    /* +0 */
    short acc;                     /* +2 */
    BYTE low, high;                /* +4 */
    BYTE active;                   /* +6 */
} ColourCycle;

typedef struct ColourCycles {
    short count;
    ColourCycle cycle[16];
} ColourCycles;
#pragma pack(pop)

typedef struct CubeFace {          /* 0x14 */
    int point[4];                  /* +0x00 indexes into cube_points */
    int colour;                    /* +0x10 */
} CubeFace;

typedef struct CubeColourSet {     /* 0x28: the cube's colours, face[2] on top */
    int face[6];                   /* +0x00 */
    int next[4];                   /* +0x18 the set after a roll left, right, up, down */
} CubeColourSet;

typedef struct BoardFitPoint {     /* 0x10 */
    int row, col;
    float angle_x, angle_y;
} BoardFitPoint;

/* --- files --------------------------------------------------------------------------------- */

#pragma pack(push, 1)
typedef struct ElvHeader {         /* 8: an .ELV file */
    char id[4];                    /* "ELVD" */
    WORD version;                  /* 5-8 */
    BYTE levels;                   /* +6 */
    BYTE bonus_levels;             /* +7 */
} ElvHeader;

typedef struct ElvChunk {          /* 6: .ELV, .ESG, .EHS and .BVW chunks */
    char id[4];
    WORD size;
} ElvChunk;

typedef ElvChunk BvwChunk;

typedef struct SgHeader {          /* 6: .ESG and .EHS files */
    char id[4];                    /* "ESVG", "EHSC" */
    WORD version;
} SgHeader;

typedef struct LevelSetInfo {      /* 0x101: the LVTL chunk */
    char title[30];                /* +0x00 */
    char win_picture[13];          /* +0x1e */
    char lose_picture[13];         /* +0x2b */
    char win_loop[13];             /* +0x38 */
    char lose_loop[13];            /* +0x45 */
    char texture[13];              /* +0x52 */
    char flag_a;                   /* +0x5f */
    char flag_b;                   /* +0x60 */
    char description[160];         /* +0x61 */
} LevelSetInfo;
#pragma pack(pop)

typedef struct GameEntry {         /* 0xd6: a level set found in ELVRL */
    struct GameEntry *next;        /* +0x00 */
    int kind;                      /* +0x04 */
    char flag_a;                   /* +0x08 */
    char flag_b;                   /* +0x09 */
    char file[14];                 /* +0x0a */
    char title[30];                /* +0x18 */
    char description[160];         /* +0x36 */
} GameEntry;

/* --- sound ------------------------------------------------------------------------------- */

typedef struct SoundEffect {
    const char *name;      /* +0 */
    int preload;           /* +4: load into memory with sound_load_effects */
    void *data;            /* +8: the whole WAV file, or NULL */
} SoundEffect;

/* --- data from the program ----------------------------------------------------------------- */

/* Tables of initialised data that are not written out here (the repository holds nothing
 * taken from the game) are filled at start-up from the player's own ENDORF95.EXE by the
 * port's exe_data_load(); EXE_DATA marks them with their address. */
#define EXE_DATA(addr)

/* main.c (not decompiled yet) */
extern HINSTANCE main_hinstance;     /* 0x00435f98 */
extern HWND main_hwnd;               /* 0x00435f9c */

#include "prototypes.h"

#endif
