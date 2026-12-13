# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.22)

project(zeroshare VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Human/display name reused by the launcher .desktop and the package filename.
set(APP_NAME "${PROJECT_NAME}")

# The bundled File Browser server binary is fetched (pinned + checksummed) into
# third_party/filebrowser so it can be packaged into the .deb.
set(ZS_FB_BINARY "${CMAKE_CURRENT_SOURCE_DIR}/third_party/filebrowser/filebrowser")
if(NOT EXISTS "${ZS_FB_BINARY}")
  message(STATUS "Fetching bundled filebrowser binary")
  execute_process(
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/scripts/fetch-filebrowser.sh"
    RESULT_VARIABLE _fb_rc)
  if(NOT _fb_rc EQUAL 0)
    message(FATAL_ERROR "Failed to fetch the filebrowser binary (scripts/fetch-filebrowser.sh)")
  endif()
endif()

add_executable(zeroshare
  src/main.cpp
  src/framebuffer.cpp
  src/render.cpp
  src/net.cpp
  src/filebrowser.cpp
  src/input.cpp
  src/config.cpp
  third_party/qrcodegen/qrcodegen.c
)

target_include_directories(zeroshare PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qrcodegen"
)

target_compile_definitions(zeroshare PRIVATE
  ZS_VERSION="${PROJECT_VERSION}"
  ZS_FB_BIN="/usr/lib/zeroshare/filebrowser"
)

target_compile_options(zeroshare PRIVATE -Wall -Wextra)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cm0-package.cmake")
