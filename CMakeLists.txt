cmake_minimum_required(VERSION 3.16)
project(white-album-port C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Locate SDL2 (works with MSYS2, Linux apt, and local MinGW SDL2 dev packages)
if(DEFINED SDL2_ROOT)
    set(SDL2_INCLUDE_DIRS "${SDL2_ROOT}/include/SDL2")
    set(SDL2_LIBRARIES    "${SDL2_ROOT}/lib/libSDL2.dll.a")
else()
    find_package(SDL2 REQUIRED)
    if(TARGET SDL2::SDL2)
        set(SDL2_LIBRARIES SDL2::SDL2)
    endif()
endif()

set(WA_GAME_SOURCES
    src/pak.c
    src/gfx.c
    src/effects.c
    src/game_state.c
    src/title_op.c
    src/script.c
    src/eve.c
    src/scan.c
    src/x86_logic.c
    src/x86_logic_rt.c
    src/dayloop.c
    src/schedule.c
    src/mapsel.c
    src/demo_input.c
    src/panel.c
    src/ending.c
    src/extras.c
    src/sysui.c
)

set(WA_PORT_SOURCES
    port/exe_data.c
    port/disc.c
    port/audio.c
    port/font.c
    port/debug_menu.c
    port/platform_sdl.c
)

add_executable(white-album-port ${WA_GAME_SOURCES} ${WA_PORT_SOURCES})

target_compile_definitions(white-album-port PRIVATE WA_PORT)
target_include_directories(white-album-port PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/port"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    ${SDL2_INCLUDE_DIRS}
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(white-album-port PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_link_libraries(white-album-port PRIVATE ${SDL2_LIBRARIES})
if(WIN32)
    target_link_libraries(white-album-port PRIVATE gdi32)
endif()
if(NOT WIN32)
    target_link_libraries(white-album-port PRIVATE m)
endif()

# The whole exe recompiled (src/recomp): the program itself on a small Windows of SDL2
add_executable(white-album-recomp
    src/recomp/wa_exe.c
    src/recomp/rt.c
    src/recomp/win32.c
    src/recomp/overlay.c
    src/recomp/main.c
    port/exe_data.c
    port/disc.c
    port/audio.c
    port/font.c
)
target_include_directories(white-album-recomp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/port"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/recomp"
    ${SDL2_INCLUDE_DIRS}
)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(white-album-recomp PRIVATE -Wall -Wno-unused-parameter -Wno-unused-label -Wno-unused-variable)
    set_source_files_properties(src/recomp/wa_exe.c PROPERTIES COMPILE_OPTIONS "-O1;-w")
endif()
target_link_libraries(white-album-recomp PRIVATE ${SDL2_LIBRARIES})
if(WIN32)
    target_link_libraries(white-album-recomp PRIVATE gdi32)
else()
    target_link_libraries(white-album-recomp PRIVATE m)
endif()
