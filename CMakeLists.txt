cmake_minimum_required(VERSION 3.16)
project(white-album C)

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

set(WA_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/port" ${SDL2_INCLUDE_DIRS})

# ---- white-album: the game from its source (decomp/), on a small Windows of SDL2 (src/port) ----
# The game: C of 1998, so an old standard and no warnings. What it needs from the compiler:
#   char is signed; int arithmetic wraps; pointers of any kind may meet; locals it reads before
#   setting them hold 0. The hooks at both ends of each function tell the port's menus where the
#   game is (rc_stack), except in the files that only draw.
file(GLOB WA_GAME CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/decomp/*.c")
list(FILTER WA_GAME EXCLUDE REGEX "/check\\.c$")
add_library(wa-game OBJECT ${WA_GAME} src/port/vars.c)
set_target_properties(wa-game PROPERTIES C_STANDARD 90 C_EXTENSIONS ON)
target_compile_definitions(wa-game PRIVATE WA_PORT WA_C ADDR=intptr_t)
target_include_directories(wa-game PRIVATE src/port/win32 src/port ${WA_INCLUDES})
set(WA_GAME_FLAGS -include stdint.h -w -fpermissive -fms-extensions -fno-common -fsigned-char -fwrapv
    -fno-strict-aliasing -fno-aggressive-loop-optimizations -ftrivial-auto-var-init=zero)
target_compile_options(wa-game PRIVATE ${WA_GAME_FLAGS} -finstrument-functions
    "-finstrument-functions-exclude-file-list=screen.c,input.c,clip.c,lz.c,sys.c,font.c,palette.c,line.c")
set_source_files_properties(src/port/vars.c PROPERTIES COMPILE_OPTIONS "-std=gnu11")

add_executable(white-album
    $<TARGET_OBJECTS:wa-game>
    src/port/win32.c
    src/port/overlay.c
    src/port/debug.c
    src/port/history.c
    src/port/main.c
    port/disc.c
    port/audio.c
    port/font.c
)
target_include_directories(white-album PRIVATE src/port ${WA_INCLUDES})
# port/font.c is for the system's own windows.h, where there is one
set_property(SOURCE src/port/win32.c src/port/overlay.c src/port/debug.c src/port/history.c src/port/main.c
    PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/src/port/win32")
target_compile_options(white-album PRIVATE -w -fsigned-char -fms-extensions -fno-strict-aliasing)
target_compile_definitions(white-album PRIVATE WA_PORT WA_C ADDR=intptr_t)
target_link_libraries(white-album PRIVATE ${SDL2_LIBRARIES} m)

# ---- white-album-recomp: the exe translated instruction by instruction (src/recomp), which the
# other one is compared with ----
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
target_include_directories(white-album-recomp PRIVATE src/recomp ${WA_INCLUDES})
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(white-album-recomp PRIVATE -Wall -Wno-unused-parameter -Wno-unused-label -Wno-unused-variable)
    set_source_files_properties(src/recomp/wa_exe.c PROPERTIES COMPILE_OPTIONS "-O1;-w")
endif()
target_link_libraries(white-album-recomp PRIVATE ${SDL2_LIBRARIES})
if(WIN32)
    target_link_libraries(white-album PRIVATE gdi32)
    target_link_libraries(white-album-recomp PRIVATE gdi32)
else()
    target_link_libraries(white-album-recomp PRIVATE m)
endif()
