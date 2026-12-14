cmake_minimum_required(VERSION 3.16)
project(Endorfun C)

#   cmake -S . -B build
#   cmake --build build
#
# For now this builds the decompiled game C as a library (endorfun_game), to keep it compiling
# on every compiler the port will use. The program itself (the Win32 layer on SDL2 in src/sys
# and main) comes next: see docs/PLAN.md.

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The game, one file per object file of ENDORF95.EXE, in the original's order
set(GAME_SOURCES
	src/game/polygon.c
	src/game/palutil.c
	src/game/board.c
	src/game/view3d.c
	src/game/math3d.c
	src/game/textsize.c
	src/game/matrix.c
	src/game/ilbm.c
	src/game/dib.c
	src/game/strings.c
	src/game/sound.c
	src/game/files.c
	src/game/game.c
	src/game/memory.c
	src/game/gdrv.c
	src/game/stubs.c
	src/game/window.c
	src/game/main.c)

add_library(endorfun_game STATIC ${GAME_SOURCES})
target_include_directories(endorfun_game PUBLIC src/game src/sys)
if(MSVC)
	target_compile_options(endorfun_game PRIVATE /W3 /wd4244 /wd4305 /wd4013)
	target_compile_definitions(endorfun_game PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	# The not yet decompiled functions are declared without prototypes (prototypes.h)
	target_compile_options(endorfun_game PRIVATE -Wall -Wno-unused -Wno-implicit-function-declaration
		-Wno-missing-braces -Wno-pointer-sign)
endif()
