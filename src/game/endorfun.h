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

#ifndef MATCH_PAD
#define MATCH_PAD(f, n)    /* the matching build's padding: see docs/MATCHING.md */
#endif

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

#pragma pack(push, 1)
typedef struct GBitmap {           /* 0x25 (gdrv_destroy_bitmap clears 0x25 bytes) */
    BITMAPINFOHEADER *dib;         /* +0x00 a DIB (type 2) */
    BYTE *bits_alias;              /* +0x04 */
    BYTE *bits;                    /* +0x08 rows bottom up */
    int width;                     /* +0x0c */
    int height;                    /* +0x10 */
    int stride;                    /* +0x14 */
    char type;                     /* +0x18 1 memory, 2 DIB */
    BYTE unused[12];               /* +0x19 never read or written */
} GBitmap;
#pragma pack(pop)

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
    WORD rate;                     /* +0 */
    WORD acc;                      /* +2 */
    BYTE low, high;                /* +4 */
    BYTE active;                   /* +6 */
} ColourCycle;

typedef struct ColourCycles {
    short count;
    ColourCycle cycle[16];
} ColourCycles;
#pragma pack(pop)

typedef struct CubePoints {        /* 0x120: the cube's corners; board_draw walks the three with one pointer */
    Vec3 points[8];                /* +0x00 in the cube's own space, rolled */
    Vec3 view[8];                  /* +0x60 transformed by the view */
    POINT3_I screen[8];            /* +0xc0 projected */
} CubePoints;

typedef struct CubeFace {          /* 0x14 */
    int point[4];                  /* +0x00 indexes into cube.points */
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
    short version;                 /* 5-8 */
    char levels;                   /* +6 */
    char bonus_levels;             /* +7 */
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
    char experience;               /* +0x5f the Game Experience, EXP_ */
    char difficulty;               /* +0x60 0..2: the list's order and colour */
    char description[160];         /* +0x61 */
} LevelSetInfo;
#pragma pack(pop)

/* The Game Experiences (LevelSetInfo.experience). Macros, not an enum: the matching build's
 * registers depend on how many names are declared before a function (docs/MATCHING.md). */
#define EXP_QUICKENING 0           /* against the clock: Best Times; a Challenge Level */
#define EXP_ABUNDANCE  1           /* for points: High Scores; a Bonus Level */
#define EXP_LONGEVITY  2           /* the levels go round until the game is lost */
#define EXP_ALL        3           /* Select New Game's filter: every experience */

#pragma pack(push, 1)
typedef struct GameEntry {         /* 0xd6: a level set found in ELVRL */
    struct GameEntry *next;        /* +0x00 */
    int kind;                      /* +0x04 the music mode it was found for */
    char experience;               /* +0x08 EXP_ */
    char difficulty;               /* +0x09 */
    char file[14];                 /* +0x0a */
    char title[30];                /* +0x18 */
    char description[160];         /* +0x36 */
} GameEntry;
#pragma pack(pop)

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

/* The game (game.c). The level records and the game state are read and written whole (the .ELV
 * level sets and the saved games), so they are packed as in the files. */
#pragma pack(push, 1)
typedef struct Square {            /* 0xa: one of the board's 11 x 11 squares */
    char kind;                     /* +0 SQ_ */
    char colour;                   /* +1 0..5, the cube's face colour it wants */
    short points;                  /* +2 */
    int time;                      /* +4 ms left, for the squares that go away */
    short count;                   /* +8 SQ_MULTIPLIER: the multiplier */
} Square;

enum {                             /* the blocks, by the manual's names */
    SQ_EMPTY = 0,
    SQ_CUBE = 1,                   /* under the Light Body (the cube) */
    SQ_SIMPLE = 2,                 /* Simple Block: points when the cube lands on it with that
                                    * colour on top */
    SQ_MULTIPLIER = 3,             /* Multiplier Block: points times count (2..9), for a while */
    SQ_GLOBAL = 4,                 /* Global Block: takes every block of its colour */
    SQ_TIMER = 5,                  /* Timer Block: adds seconds, slows the speeding up */
    SQ_LIFE_FORCE = 6,             /* Life Force: every level's goal; the level ends when the
                                    * last of its life_force_count is landed on */
    SQ_WALL = 7
};

typedef struct LifeForce {         /* 8: one of a level's Life Force */
    short points;                  /* +0 */
    short pos;                     /* +2 where it goes; -1 anywhere */
    char sound;                    /* +4 the variant of the effect when it is reached */
    char distance;                 /* +5 how far the next one is from it; -1 anywhere */
    short time;                    /* +6 tenths of a second before it moves (Bonus and
                                    * Challenge Levels only) */
} LifeForce;

typedef struct LevelSpecial {      /* 0xc: when a kind of Bonus Block comes */
    short on;                      /* +0 */
    short delay;                   /* +2 the first one after delay seconds ... */
    short min, max;                /* +4 ... plus min..max tenths, and again every min..max */
    short life_min, life_max;      /* +8 how long one stays, tenths */
} LevelSpecial;

typedef struct Level {             /* 0x1cf: an .ELV file's LVDS (and LVBN) record */
    char solid;                    /* +0x00 squares drawn without gaps */
    char continued;                /* +0x01 goes on from the level before when its time is up */
    short time;                    /* +0x02 seconds */
    short roll_ms;                 /* +0x04 */
    short start;                   /* +0x06 the cube's square; -1 anywhere */
    short new_min, new_max;        /* +0x08 a new square every min..max tenths */
    short points;                  /* +0x0c a square's points */
    short keep_percent;            /* +0x0e of the squares left from the level before */
    short ramp_delay;              /* +0x10 seconds before the squares come faster */
    short ramp_time;               /* +0x12 seconds to get to ... */
    short ramp_fastest;            /* +0x14 ... a new square every ramp_fastest tenths */
    LevelSpecial multiplier;       /* +0x16 SQ_MULTIPLIER */
    LevelSpecial global;           /* +0x22 SQ_GLOBAL */
    LevelSpecial timer;            /* +0x2e SQ_TIMER */
    short bonus_on;                /* +0x3a a Bonus or Challenge Level can follow */
    short bonus_needed;            /* +0x3c points/10 (Abundance), else the seconds to finish in */
    short bonus_level;             /* +0x3e which LVBN record */
    short view;                    /* +0x40 */
    char background[13];           /* +0x42 */
    char palette[13];              /* +0x4f */
    char texture[13];              /* +0x5c */
    char loop[13];                 /* +0x69 music */
    short cd_track;                /* +0x76 */
    char message[40];              /* +0x78 */
    BYTE walls[61];                /* +0xa0 four bits a square */
    short life_force_count;        /* +0xdd */
    LifeForce life_forces[30];     /* +0xdf */
} Level;

typedef struct GameState {         /* 0x79b at 0x0042bce0: what a saved game holds */
    short state;                   /* +0x000 GS_ */
    char title[30];                /* +0x002 the level set's */
    short frame_a, frame_b;        /* +0x020 the cube's (cube_get_frames) */
    short lost;                    /* +0x024 */
    short in_bonus;                /* +0x026 in the Bonus Level (Abundance) or the Challenge
                                    * Level (Quickening) */
    short music_mode;              /* +0x028 0 CD, 1 loops */
    short level;                   /* +0x02a */
    short levels_played;           /* +0x02c */
    short level_count;             /* +0x02e not counting the continued ones */
    int score;                     /* +0x030 */
    int level_points;              /* +0x034 */
    short seconds;                 /* +0x038 played */
    short time_left;               /* +0x03a */
    short level_time;              /* +0x03c */
    short bonus_countdown;         /* +0x03e */
    int second_timer;              /* +0x040 ms */
    int new_square_timer;          /* +0x044 ms */
    int unused48;                  /* +0x048 */
    short square_points;           /* +0x04c */
    short ramp_on;                 /* +0x04e */
    short ramp_time;               /* +0x050 */
    short ramp_fastest;            /* +0x052 */
    int ramp_delay;                /* +0x054 ms */
    int ramp_ms;                   /* +0x058 */
    short timed[120];              /* +0x05c the squares that go away; -1 free */
    short timed_count;             /* +0x14c */
    int special_timer[3];          /* +0x14e SQ_MULTIPLIER (in a Bonus or Challenge
                                    * Level the Life Force's move), SQ_GLOBAL, SQ_TIMER */
    int paused_at;                 /* +0x15a ms into the tick */
    int cd_pos;                    /* +0x15e */
    short life_force_left;         /* +0x162 on the Status Bar */
    short cube_pos;                /* +0x164 */
    short life_force_pos;          /* +0x166 */
    short ui[3];                   /* +0x168 kept for the windows (game_get_ui_a..c) */
    Square squares[121];           /* +0x16e */
    short unused628;               /* +0x628 */
    short cube_top;                /* +0x62a */
    short cube_set;                /* +0x62c */
    short saved_valid;             /* +0x62e */
    char saved_kinds[121];         /* +0x630 the board before a Bonus Level */
    short life_force_count;        /* +0x6a9 */
    LifeForce life_forces[30];     /* +0x6ab */
} GameState;

typedef struct HighScore {         /* 0x1a */
    char name[20];                 /* +0x00 */
    int value;                     /* +0x14 points, or seconds */
    short levels;                  /* +0x18 */
} HighScore;

typedef struct HighScores {        /* 0x106: an .EHS file's HISC chunk */
    short count;
    HighScore entry[10];
} HighScores;

typedef struct CubeRoll {          /* 0xa: the cube's colours after a roll */
    short top;
    short next[4];                 /* the set after rolling left, right, up, down */
} CubeRoll;
#pragma pack(pop)

enum { GS_IDLE = 0, GS_STARTING = 1, GS_PLAYING = 2, GS_PAUSED = 3, GS_INACTIVE = 4 };

#include "prototypes.h"

/* The menu commands (the names are those of the resources' IDM_ symbols) */
enum {
    IDM_SelectNewGame = 4000,
    IDM_ReplayGame,
    IDM_ResumeGame,
    IDM_SaveGame,
    IDM_SaveGameAs,
    IDM_PlaySavedGame,
    IDM_Exit,
    IDM_Music,
    IDM_SoundEffects,
    IDM_NoSound,
    IDM_ColorAnimation,
    IDM_TexturedCube,
    IDM_ShowGameStatus,
    IDM_SaveGameAlert,
    IDM_QuickPlayButtons,
    IDM_ShowBestTimes,
    IDM_ShowHighScores,
    IDM_SetMouseSensitivity,
    IDM_SetKeyboardControl,
    IDM_Contents,
    IDM_AboutEndorfun,
    /* the level editor's, not in the game's menu */
    IDM_SetLightBodyStart,
    IDM_SetLifeForcePosition,
    IDM_ResetBoard,
    IDM_OpenLevelDefs,
    IDM_Save,
    IDM_SaveAs,
    IDM_Close,
    IDM_CopyLevel,
    IDM_PasteLevel,
    IDM_SetupBoardViews,
    IDM_EditExperienceSettings,
    IDM_EditBonusLevels,
    IDM_EditGameLevels,
    IDM_Save4034,
    IDM_Restore,
    IDM_Close4036
};

#endif
