cmake_minimum_required(VERSION 3.20)
project(untitled LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(FLTK REQUIRED)
find_library(LIBXLSXWRITER_LIBRARY NAMES xlsxwriter REQUIRED)

add_executable(untitled
        main.cpp
        TextFile.h
        Word.h
)

target_compile_options(untitled PRIVATE -ffunction-sections -fdata-sections)

target_link_options(untitled PRIVATE -Wl,--gc-sections)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(untitled PRIVATE -Os)
    target_link_options(untitled PRIVATE -s)
endif()

target_link_libraries(untitled PRIVATE
        fltk
        fltk_gl
        fltk_forms
        fltk_images
        ${LIBXLSXWRITER_LIBRARY}
)
