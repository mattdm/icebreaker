# Set CMake compat
cmake_minimum_required(VERSION 3.18...4.0)

# Define the metadata
project(icebreaker
	VERSION 2.2.2
	DESCRIPTION "Trap the penguins by breaking the ice"
	HOMEPAGE_URL "http://www.mattdm.org/icebreaker/"
	LANGUAGES C)

# Set a default build type if none was specified
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	message(STATUS "Setting build type to 'RelWithDebInfo' as none was specified.")
	set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Choose the type of build." FORCE)
	# Set the possible values of build type for cmake-gui
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release"
		"MinSizeRel" "RelWithDebInfo")
endif()

set(CMAKE_C_STANDARD 90)

# Get last modification date
file(TIMESTAMP src/icebreaker.h VERDATE "%d %B %Y" UTC)

# TODO: Add pre-release stuff
set(VERSION ${PROJECT_VERSION})

# Get the dependency libraries
find_package(SDL2 2.0.5 CONFIG REQUIRED)
find_package(SDL2_mixer CONFIG QUIET)
if(NOT SDL2_mixer_FOUND)
	include(FindPkgConfig)
	pkg_search_module(SDL2_mixer SDL2_mixer REQUIRED QUIET IMPORTED_TARGET)
	add_library(SDL2_mixer::SDL2_mixer ALIAS PkgConfig::SDL2_mixer)
endif()

# Define the source files
add_executable(icebreaker WIN32
	src/globals.h
	src/icebreaker.c src/icebreaker.h
	src/benchmark.c src/benchmark.h
	src/cursor.c src/cursor.h
	src/delay.c src/delay.h
	src/dialog.c src/dialog.h
	src/event.c src/event.h
	src/fullscreen.c src/fullscreen.h
	src/grid.c src/grid.h
	src/hiscore.c src/hiscore.h
	src/intro.c src/intro.h
	src/laundry.c src/laundry.h
	src/level.c src/level.h
	src/line.c src/line.h
	src/lock.c src/lock.h
	src/menu.c src/menu.h
	src/misc.c src/misc.h
	src/options.c src/options.h
	src/penguin.c src/penguin.h
	src/sound.c src/sound.h
	src/status.c src/status.h
	src/text.c src/text.h
	src/themes.c src/themes.h
	src/titlebar.c src/titlebar.h
	src/transition.c src/transition.h
	$<$<PLATFORM_ID:Windows>:src/win32_compatibility.c src/win32_compatibility.h
	src/win32_resources.rc>)

# Define the compilation flags
target_compile_options(icebreaker PRIVATE -Wall -Werror)
if(WIN32)
	target_compile_definitions(icebreaker PRIVATE WIN32)
	target_compile_options(icebreaker PRIVATE -Wno-error=pointer-sign -fstack-protector)
endif()

# Link the dependencies
target_link_libraries(icebreaker PRIVATE SDL2::SDL2 SDL2_mixer::SDL2_mixer)

# Define the installation paths
if(WIN32 OR APPLE OR BEOS)
	set(DATAPREFIX "data" CACHE PATH "Data directory")
	set(HISCOREPREFIX "." CACHE PATH "Highscore directory")
	target_compile_definitions(icebreaker PRIVATE HISCOREPREFIX="${HISCOREPREFIX}")
elseif(UNIX)
	include(GNUInstallDirs)
	set(DATAPREFIX "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATAROOTDIR}/icebreaker" CACHE PATH "Data directory")
endif()
target_compile_definitions(icebreaker PRIVATE DATAPREFIX="${DATAPREFIX}")

# Installation

file(GLOB GAMEDATA LIST_DIRECTORIES false
	data/*.bmp data/*.ibt data/*.wav)

if(UNIX)
	install(TARGETS icebreaker
		RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

	# Manual page
	configure_file(icebreaker.man.in icebreaker.6 @ONLY)
	install(FILES ${CMAKE_CURRENT_BINARY_DIR}/icebreaker.6
		DESTINATION ${CMAKE_INSTALL_MANDIR})

	# Desktop entry
	install(FILES icebreaker.desktop
		DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
	install(FILES icebreaker_128.png RENAME icebreaker.png
		DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/pixmaps)
	install(FILES icebreaker_128.png RENAME icebreaker.png
		DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/128x128/apps)

	# Game data / Themes
	install(FILES ${GAMEDATA} DESTINATION ${DATAPREFIX})
endif()

# Packaging
set(CPACK_SOURCE_GENERATOR "") # disable CPack source package, using github
if(UNIX)
	# rpm
	# TODO: CMake can build rpms: https://cmake.org/cmake/help/v3.18/cpack_gen/rpm.html

	# tar.xz (from git checkout)
	set(TARBALL_BASENAME "${PROJECT_NAME}-${PROJECT_VERSION}")
	add_custom_target(package_tarball
		COMMAND ${CMAKE_COMMAND} -E rm -f -- ${CMAKE_CURRENT_BINARY_DIR}/${TARBALL_BASENAME}.tar
			${CMAKE_CURRENT_BINARY_DIR}/${TARBALL_BASENAME}.tar.xz
		COMMAND git archive --worktree-attributes --prefix=${TARBALL_BASENAME}/
			-o ${CMAKE_CURRENT_BINARY_DIR}/${TARBALL_BASENAME}.tar HEAD
		COMMAND xz -v -z -6 -T 0 ${CMAKE_CURRENT_BINARY_DIR}/${TARBALL_BASENAME}.tar
		BYPRODUCTS ${TARBALL_BASENAME}.tar.xz
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		COMMENT "Generating source distribution tarball with git"
		VERBATIM)

	set(CPACK_GENERATOR RPM)
elseif(WIN32)
	set(CMAKE_INSTALL_BINDIR "dist")
	install(TARGETS icebreaker
		RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

	install(FILES ${GAMEDATA} DESTINATION "dist/data")

	# Copy .dll files to the target folder (SDL.dll SDL_mixer.dll libgcc_s_dw2-1.dll
	#   libvorbisfile-3.dll libvorbis-0.dll libogg-0.dll libssp-0.dll libwinpthread-1.dll)
	add_custom_command(TARGET icebreaker POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			$<TARGET_RUNTIME_DLLS:icebreaker> $<TARGET_FILE_DIR:icebreaker>
		COMMAND_EXPAND_LISTS)
	if(${CMAKE_VERSION} VERSION_GREATER_EQUAL 3.21)
		install(FILES $<TARGET_RUNTIME_DLLS:icebreaker> TYPE BIN)
	else()
		message(WARNING "You need at least CMake 3.21 to ship the needed DLLs.")
	endif()

	# nsis
	configure_file(icebreaker.nsi.in icebreaker.nsi @ONLY)
	configure_file(icebreaker_16c.ico COPYONLY)
	#$(MAKENSIS) -NOCD -INPUTCHARSET UTF8 icebreaker.nsi
	# TODO: CMake can build NSIS
	#   migrate to template (https://gitlab.kitware.com/cmake/community/-/wikis/doc/cpack/NSISAdvancedTips)
	#   or use standard options (https://cmake.org/cmake/help/v3.18/cpack_gen/nsis.html)

	# zip
	configure_file(ChangeLog dist/ChangeLog @ONLY NEWLINE_STYLE WIN32)
	configure_file(LICENSE  dist/LICENSE @ONLY NEWLINE_STYLE WIN32)
	configure_file(README dist/README @ONLY NEWLINE_STYLE WIN32)
	configure_file(README.SDL dist/README.SDL @ONLY NEWLINE_STYLE WIN32)
	configure_file(README.themes dist/README.themes @ONLY NEWLINE_STYLE WIN32)
	configure_file(TODO dist/TODO @ONLY NEWLINE_STYLE WIN32)

	set(CPACK_GENERATOR ZIP NSIS)
endif()

include(CPack)
