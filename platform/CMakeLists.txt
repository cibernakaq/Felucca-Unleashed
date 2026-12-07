# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.20)
project(FrankenLuccaPlatform VERSION 2.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(FELUCCA_SBC_PI5 "Enable Raspberry Pi 5 (Cortex-A76) tuning flags on ARM64 Linux" OFF)

# ---------- Portable Multi-Core Worker Pool (Android + Linux SBC + Win32) ----------
add_library(fl_mc_posix STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/fl_mc_posix.c"
)
target_include_directories(fl_mc_posix PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    target_compile_options(fl_mc_posix PRIVATE /W4 /WX)
else()
    target_compile_options(fl_mc_posix PRIVATE -Wall -Wextra -Werror)
endif()
if(WIN32)
    target_compile_definitions(fl_mc_posix PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(UNIX AND NOT ANDROID)
    find_package(Threads REQUIRED)
    target_link_libraries(fl_mc_posix PUBLIC Threads::Threads)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_libraries(fl_mc_posix PUBLIC ${CMAKE_DL_LIBS})
    endif()
elseif(ANDROID)
    target_link_libraries(fl_mc_posix PUBLIC ${CMAKE_DL_LIBS})
endif()

if(FELUCCA_SBC_PI5 AND CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64|ARM64" AND NOT MSVC)
    target_compile_options(fl_mc_posix PRIVATE -mcpu=cortex-a76)
endif()

# ---------- SBC Reference Runner Skeleton (headless + 480x360 fb1 hook) ----------
add_executable(fl_sbc_stub
    "${CMAKE_CURRENT_SOURCE_DIR}/sbc_host_stub.c"
)
target_link_libraries(fl_sbc_stub PRIVATE fl_mc_posix)

if(MSVC)
    target_compile_options(fl_sbc_stub PRIVATE /W4 /WX)
else()
    target_compile_options(fl_sbc_stub PRIVATE -Wall -Wextra -Werror)
endif()
if(WIN32)
    target_compile_definitions(fl_sbc_stub PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(UNIX AND NOT ANDROID)
    target_link_libraries(fl_sbc_stub PRIVATE ${CMAKE_DL_LIBS})
endif()

# ---------- CTest Smoke Test ----------
enable_testing()
add_test(
    NAME fl_sbc_stub_self_test
    COMMAND fl_sbc_stub --self-test
)
