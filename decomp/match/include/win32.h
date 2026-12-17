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

/* MATCH_PAD(f, n): n dummy declarations before function f. cl 9.00 chooses registers by how
 * many symbols were declared before a function (not their names or types); the original had
 * other declarations than this C, and these stand in for them where a function needs it.
 * Written by decomp/tools/pad.py; see docs/MATCHING.md. Empty in the port (endorfun.h). */
#define MATCH_PAD(f, n) MATCH_PAD_##n(f)
#define MATCH_PAD_1(f) extern int f##_pad1;
#define MATCH_PAD_2(f) MATCH_PAD_1(f) extern int f##_pad2;
#define MATCH_PAD_3(f) MATCH_PAD_2(f) extern int f##_pad3;
#define MATCH_PAD_4(f) MATCH_PAD_3(f) extern int f##_pad4;
#define MATCH_PAD_5(f) MATCH_PAD_4(f) extern int f##_pad5;
#define MATCH_PAD_6(f) MATCH_PAD_5(f) extern int f##_pad6;
#define MATCH_PAD_7(f) MATCH_PAD_6(f) extern int f##_pad7;
#define MATCH_PAD_8(f) MATCH_PAD_7(f) extern int f##_pad8;
#define MATCH_PAD_9(f) MATCH_PAD_8(f) extern int f##_pad9;
#define MATCH_PAD_10(f) MATCH_PAD_9(f) extern int f##_pad10;
#define MATCH_PAD_11(f) MATCH_PAD_10(f) extern int f##_pad11;
#define MATCH_PAD_12(f) MATCH_PAD_11(f) extern int f##_pad12;
#define MATCH_PAD_13(f) MATCH_PAD_12(f) extern int f##_pad13;
#define MATCH_PAD_14(f) MATCH_PAD_13(f) extern int f##_pad14;
#define MATCH_PAD_15(f) MATCH_PAD_14(f) extern int f##_pad15;
#define MATCH_PAD_16(f) MATCH_PAD_15(f) extern int f##_pad16;
#define MATCH_PAD_17(f) MATCH_PAD_16(f) extern int f##_pad17;
#define MATCH_PAD_18(f) MATCH_PAD_17(f) extern int f##_pad18;
#define MATCH_PAD_19(f) MATCH_PAD_18(f) extern int f##_pad19;
#define MATCH_PAD_20(f) MATCH_PAD_19(f) extern int f##_pad20;
#define MATCH_PAD_21(f) MATCH_PAD_20(f) extern int f##_pad21;
#define MATCH_PAD_22(f) MATCH_PAD_21(f) extern int f##_pad22;
#define MATCH_PAD_23(f) MATCH_PAD_22(f) extern int f##_pad23;
#define MATCH_PAD_24(f) MATCH_PAD_23(f) extern int f##_pad24;
#define MATCH_PAD_25(f) MATCH_PAD_24(f) extern int f##_pad25;
#define MATCH_PAD_26(f) MATCH_PAD_25(f) extern int f##_pad26;
#define MATCH_PAD_27(f) MATCH_PAD_26(f) extern int f##_pad27;
#define MATCH_PAD_28(f) MATCH_PAD_27(f) extern int f##_pad28;
#define MATCH_PAD_29(f) MATCH_PAD_28(f) extern int f##_pad29;
#define MATCH_PAD_30(f) MATCH_PAD_29(f) extern int f##_pad30;
#define MATCH_PAD_31(f) MATCH_PAD_30(f) extern int f##_pad31;
#define MATCH_PAD_32(f) MATCH_PAD_31(f) extern int f##_pad32;
#define MATCH_PAD_33(f) MATCH_PAD_32(f) extern int f##_pad33;
#define MATCH_PAD_34(f) MATCH_PAD_33(f) extern int f##_pad34;
#define MATCH_PAD_35(f) MATCH_PAD_34(f) extern int f##_pad35;
#define MATCH_PAD_36(f) MATCH_PAD_35(f) extern int f##_pad36;
#define MATCH_PAD_37(f) MATCH_PAD_36(f) extern int f##_pad37;
#define MATCH_PAD_38(f) MATCH_PAD_37(f) extern int f##_pad38;
#define MATCH_PAD_39(f) MATCH_PAD_38(f) extern int f##_pad39;
#define MATCH_PAD_40(f) MATCH_PAD_39(f) extern int f##_pad40;
#define MATCH_PAD_41(f) MATCH_PAD_40(f) extern int f##_pad41;
#define MATCH_PAD_42(f) MATCH_PAD_41(f) extern int f##_pad42;
#define MATCH_PAD_43(f) MATCH_PAD_42(f) extern int f##_pad43;
#define MATCH_PAD_44(f) MATCH_PAD_43(f) extern int f##_pad44;
#define MATCH_PAD_45(f) MATCH_PAD_44(f) extern int f##_pad45;
#define MATCH_PAD_46(f) MATCH_PAD_45(f) extern int f##_pad46;
#define MATCH_PAD_47(f) MATCH_PAD_46(f) extern int f##_pad47;
#define MATCH_PAD_48(f) MATCH_PAD_47(f) extern int f##_pad48;
#define MATCH_PAD_49(f) MATCH_PAD_48(f) extern int f##_pad49;
#define MATCH_PAD_50(f) MATCH_PAD_49(f) extern int f##_pad50;
#define MATCH_PAD_51(f) MATCH_PAD_50(f) extern int f##_pad51;
#define MATCH_PAD_52(f) MATCH_PAD_51(f) extern int f##_pad52;
#define MATCH_PAD_53(f) MATCH_PAD_52(f) extern int f##_pad53;
#define MATCH_PAD_54(f) MATCH_PAD_53(f) extern int f##_pad54;
#define MATCH_PAD_55(f) MATCH_PAD_54(f) extern int f##_pad55;
#define MATCH_PAD_56(f) MATCH_PAD_55(f) extern int f##_pad56;
#define MATCH_PAD_57(f) MATCH_PAD_56(f) extern int f##_pad57;
#define MATCH_PAD_58(f) MATCH_PAD_57(f) extern int f##_pad58;
#define MATCH_PAD_59(f) MATCH_PAD_58(f) extern int f##_pad59;
#define MATCH_PAD_60(f) MATCH_PAD_59(f) extern int f##_pad60;
#define MATCH_PAD_61(f) MATCH_PAD_60(f) extern int f##_pad61;
#define MATCH_PAD_62(f) MATCH_PAD_61(f) extern int f##_pad62;
#define MATCH_PAD_63(f) MATCH_PAD_62(f) extern int f##_pad63;
#define MATCH_PAD_64(f) MATCH_PAD_63(f) extern int f##_pad64;

#endif
