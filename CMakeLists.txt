cmake_minimum_required(VERSION 3.16)
project(sswi VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
pkg_check_modules(LAYER_SHELL REQUIRED gtk-layer-shell-0)
pkg_check_modules(APPINDICATOR REQUIRED ayatana-appindicator3-0.1)
pkg_check_modules(CAIRO REQUIRED cairo)

include_directories(
    include
    ${GTK3_INCLUDE_DIRS}
    ${LAYER_SHELL_INCLUDE_DIRS}
    ${APPINDICATOR_INCLUDE_DIRS}
    ${CAIRO_INCLUDE_DIRS}
)

set(SOURCES
    src/main.c
    src/config.c
    src/ipc.c
    src/layer.c
    src/tray.c
    src/season.c
    src/utils.c
    src/seasons/winter/winter.c
    src/seasons/spring/spring.c
    src/seasons/summer/summer.c
    src/seasons/autumn/autumn.c
)

add_executable(sswi ${SOURCES})

target_compile_options(sswi PRIVATE -O3 -march=native -pipe -Wall -Wextra -Wno-unused-parameter)

target_link_libraries(sswi PRIVATE
    ${GTK3_LIBRARIES}
    ${LAYER_SHELL_LIBRARIES}
    ${APPINDICATOR_LIBRARIES}
    ${CAIRO_LIBRARIES}
    m
)

target_link_directories(sswi PRIVATE
    ${GTK3_LIBRARY_DIRS}
    ${LAYER_SHELL_LIBRARY_DIRS}
    ${APPINDICATOR_LIBRARY_DIRS}
    ${CAIRO_LIBRARY_DIRS}
)

install(TARGETS sswi DESTINATION bin)
