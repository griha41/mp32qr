cmake_minimum_required(VERSION 3.16)
project(mp32qr VERSION 1.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
find_package(ZLIB QUIET)
if(NOT ZLIB_FOUND)
    include(FetchContent)
    set(ZLIB_VER "1.3.1")
    set(ZLIB_ARCHIVE "madler/zlib/releases/download/v${ZLIB_VER}/zlib-${ZLIB_VER}.tar.gz")
    set(ZLIB_HOST "https://github.com")
    FetchContent_Declare(
        zlib
        URL "${ZLIB_HOST}/${ZLIB_ARCHIVE}"
        URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
    )
    set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(zlib)
    if(NOT TARGET ZLIB::ZLIB)
        add_library(ZLIB::ZLIB ALIAS zlibstatic)
        target_include_directories(zlibstatic PUBLIC
            "${zlib_SOURCE_DIR}"
            "${zlib_BINARY_DIR}"
        )
    endif()
endif()
add_executable(mp32qr mp32qr.cpp)
target_link_libraries(mp32qr PRIVATE ZLIB::ZLIB)
if(MSVC)
    target_compile_options(mp32qr PRIVATE /W4 /O2 /utf-8)
else()
    target_compile_options(mp32qr PRIVATE -Wall -Wextra -O3)
endif()
