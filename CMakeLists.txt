cmake_minimum_required(VERSION 3.16)
project(Endorfun C)

#   cmake -S . -B build
#   cmake --build build
#
# The decompiled game C (src/game) is a library, endorfun_game; the program, endorfun, adds the
# port's Win32 layer on SDL2 (src/sys). Without SDL2 only the library is built.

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
	src/game/ui.c
	src/game/wm_runtime.c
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

find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
	find_package(PkgConfig QUIET)
	if(PKG_CONFIG_FOUND)
		pkg_check_modules(SDL2 IMPORTED_TARGET sdl2)
	endif()
endif()

if(TARGET SDL2::SDL2 OR TARGET PkgConfig::SDL2)
	add_executable(endorfun
		src/sys/port_main.c
		src/sys/exe.c
		src/sys/w32_kernel.c
		src/sys/w32_gdi.c
		src/sys/w32_user.c
		src/sys/w32_dialog.c
		src/sys/w32_draw.c
		src/sys/w32_menu.c
		src/sys/font8x8.c
		src/sys/w32_mm.c
		src/sys/gen_exe_data.c
		src/sys/gen_pending.c)
	target_include_directories(endorfun PRIVATE src/game src/sys)
	if(TARGET SDL2::SDL2)
		if(TARGET SDL2::SDL2main)
			target_link_libraries(endorfun PRIVATE SDL2::SDL2main)
		endif()
		target_link_libraries(endorfun PRIVATE endorfun_game SDL2::SDL2)
	else()
		target_link_libraries(endorfun PRIVATE endorfun_game PkgConfig::SDL2)
	endif()
	if(NOT MSVC)
		target_compile_options(endorfun PRIVATE -Wall -Wno-unused)
		target_link_libraries(endorfun PRIVATE m)
		if(MINGW)
			target_link_options(endorfun PRIVATE -static-libgcc)
		endif()
	else()
		target_compile_definitions(endorfun PRIVATE _CRT_SECURE_NO_WARNINGS)
	endif()
else()
	message(STATUS "SDL2 not found: building only the game library")
endif()
