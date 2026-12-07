# SPDX-License-Identifier: GPL-3.0-only
# CMake cross-compilation toolchain for ARM64 Linux SBCs (Raspberry Pi 5, RK3588, etc.)
# Usage:
#   cmake -S platform -B build/linux-arm64-sbc \
#     -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/aarch64-linux-gnu.cmake \
#     -DFELUCCA_SBC_PI5=ON

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(FL_TARGET_TRIPLE "aarch64-linux-gnu" CACHE STRING "Cross-compiler target triple")

if(NOT CMAKE_C_COMPILER)
    set(CMAKE_C_COMPILER "${FL_TARGET_TRIPLE}-gcc")
endif()
if(NOT CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER "${FL_TARGET_TRIPLE}-g++")
endif()
if(NOT CMAKE_AR)
    find_program(CMAKE_AR "${FL_TARGET_TRIPLE}-ar")
endif()
if(NOT CMAKE_RANLIB)
    find_program(CMAKE_RANLIB "${FL_TARGET_TRIPLE}-ranlib")
endif()

option(FELUCCA_SBC_PI5 "Optimize for Raspberry Pi 5 (Cortex-A76)" OFF)

set(_FL_ARM64_FLAGS "-O3 -march=armv8-a+simd")
if(FELUCCA_SBC_PI5)
    set(_FL_ARM64_FLAGS "${_FL_ARM64_FLAGS} -mcpu=cortex-a76 -DFELUCCA_SBC_PI5=1")
endif()

set(CMAKE_C_FLAGS_INIT   "${_FL_ARM64_FLAGS}")
set(CMAKE_CXX_FLAGS_INIT "${_FL_ARM64_FLAGS}")

if(DEFINED ENV{AARCH64_SYSROOT} AND NOT "$ENV{AARCH64_SYSROOT}" STREQUAL "")
    set(CMAKE_SYSROOT "$ENV{AARCH64_SYSROOT}")
    set(CMAKE_FIND_ROOT_PATH "$ENV{AARCH64_SYSROOT}")
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
