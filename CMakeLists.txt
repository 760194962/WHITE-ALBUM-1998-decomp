cmake_minimum_required(VERSION 3.16)
project(white-album-recomp C)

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
