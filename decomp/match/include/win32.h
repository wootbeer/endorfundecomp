/* win32.h for the matching build (decomp/tools/match.py): the game's C compiled by Visual
 * C++ 2.0 against its own SDK, as the original was. The port's src/sys/win32.h is not used. */
#ifndef WIN32_H
#define WIN32_H

/* the game C's few inline assembly blocks are compiled only here (the port uses C) */
#define MATCHING 1

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
/* The EXE calls winmm through its import table (call [__imp_...]), as a later SDK's
 * WINMMAPI (dllimport) gives; this SDK's mmsystem.h declares the functions APIENTRY alone. */
#undef APIENTRY
#define APIENTRY __declspec(dllimport) WINAPI
#include <mmsystem.h>
#undef APIENTRY
#define APIENTRY WINAPI
#include <commdlg.h>
#include <shellapi.h>

/* the fixed-size and pointer-sized types the port's header gives */
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef int intptr_t;
typedef unsigned int uintptr_t;
typedef int INT_PTR;
typedef unsigned int UINT_PTR;
typedef long LONG_PTR;
typedef unsigned long DWORD_PTR;

/* newer than this SDK */
#ifndef HELP_FINDER
#define HELP_FINDER 0x000B
#endif
#ifndef DIB_PAL_INDICES
#define DIB_PAL_INDICES 2
#endif

#endif
