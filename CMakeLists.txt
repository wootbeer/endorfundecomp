cmake_minimum_required(VERSION 3.16)
project(Endorfun C)
if(ANDROID)
	# SDL2 has some C++ (hidapi)
	enable_language(CXX)
endif()

#   cmake -S . -B build
#   cmake --build build
#
# The decompiled game C (src/game) is a library, endorfun_game; the program, endorfun, adds the
# port's Win32 layer on SDL2 (src/sys). Without SDL2 only the library is built.

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(ENDORFUN_FETCH_SDL2 "Download and build SDL2 if it isn't found (always on Android)" OFF)
option(ENDORFUN_ORIGINAL "Play as the original did: leave out the port's changes to the game's behaviour" OFF)

# Android 15 devices can use 16 KB pages, and Google Play requires support for them
if(ANDROID)
	set(CMAKE_POSITION_INDEPENDENT_CODE ON)
	set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,-z,max-page-size=16384")
endif()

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
if(ENDORFUN_ORIGINAL)
	target_compile_definitions(endorfun_game PRIVATE ENDORFUN_ORIGINAL)
endif()
if(MSVC)
	target_compile_options(endorfun_game PRIVATE /W3 /wd4244 /wd4305 /wd4013)
	target_compile_definitions(endorfun_game PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
	# The not yet decompiled functions are declared without prototypes (prototypes.h)
	target_compile_options(endorfun_game PRIVATE -Wall -Wno-unused -Wno-implicit-function-declaration
		-Wno-missing-braces -Wno-pointer-sign)
endif()

if(NOT ANDROID)
	find_package(SDL2 CONFIG QUIET)
	if(NOT SDL2_FOUND AND NOT ENDORFUN_FETCH_SDL2)
		find_package(PkgConfig QUIET)
		if(PKG_CONFIG_FOUND)
			pkg_check_modules(SDL2 IMPORTED_TARGET sdl2)
		endif()
	endif()
endif()
if(ANDROID OR (ENDORFUN_FETCH_SDL2 AND NOT TARGET SDL2::SDL2 AND NOT TARGET PkgConfig::SDL2))
	message(STATUS "Fetching SDL2 release-2.32.10")
	include(FetchContent)
	if(ANDROID)
		# SDL's Java part loads libSDL2.so and libmain.so
		set(SDL_SHARED ON CACHE BOOL "" FORCE)
		set(SDL_STATIC OFF CACHE BOOL "" FORCE)
	else()
		set(SDL_SHARED OFF CACHE BOOL "" FORCE)
		set(SDL_STATIC ON CACHE BOOL "" FORCE)
	endif()
	set(SDL_TEST OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(SDL2
		GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
		GIT_TAG release-2.32.10
		GIT_SHALLOW TRUE)
	FetchContent_MakeAvailable(SDL2)
	if(TARGET SDL2-static AND NOT TARGET SDL2::SDL2)
		add_library(SDL2::SDL2 ALIAS SDL2-static)
	endif()
endif()

set(PORT_SOURCES
		src/sys/port_main.c
		src/sys/exe.c
		src/sys/w32_kernel.c
		src/sys/w32_gdi.c
		src/sys/w32_user.c
		src/sys/w32_dialog.c
		src/sys/w32_filedlg.c
		src/sys/w32_draw.c
		src/sys/w32_menu.c
		src/sys/font8x8.c
		src/sys/w32_mm.c
		src/sys/gen_exe_data.c
		src/sys/gen_pending.c)

if(TARGET SDL2::SDL2 OR TARGET PkgConfig::SDL2)
	if(ANDROID)
		# the game is libmain.so, started by SDL's activity (android/)
		add_library(endorfun SHARED ${PORT_SOURCES})
		set_target_properties(endorfun PROPERTIES OUTPUT_NAME main)
	else()
		add_executable(endorfun ${PORT_SOURCES})
	endif()
	target_include_directories(endorfun PRIVATE src/game src/sys)
	file(STRINGS VERSION ENDORFUN_VERSION LIMIT_COUNT 1)
	target_compile_definitions(endorfun PRIVATE ENDORFUN_VERSION="${ENDORFUN_VERSION}")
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
