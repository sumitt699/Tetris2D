cmake_minimum_required(VERSION 3.16)
project(Tetris2D C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(raylib CONFIG QUIET)
if(NOT raylib_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)
endif()

add_executable(Tetris2D src/main.c)
if(TARGET raylib)
    target_link_libraries(Tetris2D PRIVATE raylib)
elseif(TARGET raylib::raylib)
    target_link_libraries(Tetris2D PRIVATE raylib::raylib)
else()
    target_link_libraries(Tetris2D PRIVATE PkgConfig::RAYLIB)
endif()

if(APPLE)
    target_link_libraries(Tetris2D PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL" "-framework CoreVideo")
endif()
