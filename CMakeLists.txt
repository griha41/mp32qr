cmake_minimum_required(VERSION 3.16)
project(mp32qr VERSION 2.1 LANGUAGES C CXX)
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

#Add installation into the system: sudo cmake --install build
include(GNUInstallDirs)
if(UNIX AND NOT APPLE AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Default install prefix" FORCE)
endif()
install(TARGETS mp32qr RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
#Add unstallation from the system: sudo cmake --build build --target uninstall
if(NOT TARGET uninstall)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
        "if(NOT EXISTS \"${CMAKE_CURRENT_BINARY_DIR}/install_manifest.txt\")\n"
        "    message(FATAL_ERROR \"Cannot find install manifest: ${CMAKE_CURRENT_BINARY_DIR}/install_manifest.txt\")\n"
        "endif()\n"
        "file(READ \"${CMAKE_CURRENT_BINARY_DIR}/install_manifest.txt\" files)\n"
        "string(REGEX REPLACE \"\\n\" \";\" files \"\${files}\")\n"
        "foreach(file \${files})\n"
        "    message(STATUS \"Uninstalling \$ENV{DESTDIR}\${file}\")\n"
        "    if(IS_SYMLINK \"\$ENV{DESTDIR}\${file}\" OR EXISTS \"\$ENV{DESTDIR}\${file}\")\n"
        "        execute_process(\n"
        "            COMMAND \"${CMAKE_COMMAND}\" -E remove \"\$ENV{DESTDIR}\${file}\"\n"
        "            RESULT_VARIABLE rm_retval\n"
        "        )\n"
        "        if(NOT \"\${rm_retval}\" STREQUAL 0)\n"
        "            message(FATAL_ERROR \"Problem when removing \$ENV{DESTDIR}\${file}\")\n"
        "        endif()\n"
        "    else()\n"
        "        message(STATUS \"File \$ENV{DESTDIR}\${file} does not exist.\")\n"
        "    endif()\n"
        "endforeach()\n"
    )
    add_custom_target(uninstall
        COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
    )
endif()
