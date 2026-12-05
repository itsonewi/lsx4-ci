# SPDX-FileCopyrightText: Copyright 2024-2026 LSX4 Project
# SPDX-License-Identifier: GPL-2.0-or-later
#
# iOS application entry point for LSX4.
#
# This is deliberately independent of the Android/NDK CMake project in the
# repository root: that project hard-fails without the Android toolchain and
# builds a JNI shared library, which cannot be packaged as an .ipa.
#
# Configure with the iOS platform variables:
#   cmake -S ios -B build-ios -G Ninja \
#     -DCMAKE_SYSTEM_NAME=iOS \
#     -DCMAKE_OSX_SYSROOT=iphoneos \
#     -DCMAKE_OSX_ARCHITECTURES=arm64 \
#     -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 \
#     -DCMAKE_BUILD_TYPE=Release
#
# The build produces LSX4.app which scripts/package-ios-ipa.sh turns into an
# unsigned .ipa.

cmake_minimum_required(VERSION 3.24)

project(lsx4_ios LANGUAGES C CXX OBJC OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    message(FATAL_ERROR
        "The LSX4 iOS shell requires the iOS platform; configure with "
        "-DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos "
        "-DCMAKE_OSX_ARCHITECTURES=arm64")
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(LSX4_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

if(NOT DEFINED LSX4_IOS_BUILD_REVISION)
    set(LSX4_IOS_BUILD_REVISION "local" CACHE STRING "Revision string embedded in the app")
endif()
if(NOT DEFINED LSX4_IOS_BUILD_NUMBER)
    set(LSX4_IOS_BUILD_NUMBER "1" CACHE STRING "CFBundleVersion value")
endif()
if(NOT DEFINED LSX4_IOS_MARKETING_VERSION)
    set(LSX4_IOS_MARKETING_VERSION "1.0" CACHE STRING "CFBundleShortVersionString value")
endif()
if(NOT DEFINED LSX4_IOS_DEPLOYMENT_TARGET)
    set(LSX4_IOS_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum iOS version")
endif()

option(LSX4_IOS_BUILD_CORE
       "Compile the shared Funnel ARM renderer core into the app (experimental)" OFF)

add_executable(LSX4 shell/main.mm)

target_compile_definitions(LSX4 PRIVATE
    LSX4_IOS_BUILD_REVISION="${LSX4_IOS_BUILD_REVISION}"
    LSX4_IOS_MARKETING_VERSION="${LSX4_IOS_MARKETING_VERSION}"
    LSX4_IOS_DEPLOYMENT_TARGET="${LSX4_IOS_DEPLOYMENT_TARGET}")

target_link_libraries(LSX4 PRIVATE
    "-framework UIKit"
    "-framework Foundation"
    "-framework QuartzCore"
    "-framework CoreGraphics")

set_target_properties(LSX4 PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/shell/Info.plist.in"
    MACOSX_BUNDLE_GUI_IDENTIFIER "app.lsx4.ios"
    MACOSX_BUNDLE_BUNDLE_NAME "LSX4"
    MACOSX_BUNDLE_BUNDLE_VERSION "${LSX4_IOS_BUILD_NUMBER}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${LSX4_IOS_MARKETING_VERSION}"
    MACOSX_BUNDLE_EXECUTABLE_NAME "LSX4"
    XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "${LSX4_IOS_DEPLOYMENT_TARGET}"
    XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
    XCODE_ATTRIBUTE_ENABLE_BITCODE "NO"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2")

# ---------------------------------------------------------------------------
# LSX4AppleRuntime.framework — the iOS-facing C surface recovered from the
# shipped build (see runtime/required-symbols.txt).
# ---------------------------------------------------------------------------
add_library(LSX4Runtime SHARED runtime/src/lsx4_apple_runtime.c)
target_include_directories(LSX4Runtime PUBLIC "${CMAKE_CURRENT_LIST_DIR}/runtime/include")
target_compile_features(LSX4Runtime PRIVATE c_std_11)

target_link_libraries(LSX4 PRIVATE LSX4Runtime)
target_include_directories(LSX4 PRIVATE "${CMAKE_CURRENT_LIST_DIR}/runtime/include")

set_target_properties(LSX4Runtime PROPERTIES
    FRAMEWORK TRUE
    MACOSX_FRAMEWORK_IDENTIFIER "app.lsx4.runtime"
    MACOSX_FRAMEWORK_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/runtime/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_NAME "LSX4Runtime"
    MACOSX_BUNDLE_EXECUTABLE_NAME "LSX4Runtime"
    MACOSX_BUNDLE_BUNDLE_VERSION "${LSX4_IOS_BUILD_NUMBER}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${LSX4_IOS_MARKETING_VERSION}"
    INSTALL_NAME_DIR "@executable_path/Frameworks"
    XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO")

set_target_properties(LSX4 PROPERTIES INSTALL_RPATH "@executable_path/Frameworks")

add_custom_command(TARGET LSX4 POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory
            "$<TARGET_BUNDLE_DIR:LSX4>/Frameworks"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "$<TARGET_BUNDLE_DIR:LSX4Runtime>"
            "$<TARGET_BUNDLE_DIR:LSX4>/Frameworks/LSX4Runtime.framework"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_LIST_DIR}/resources"
            "$<TARGET_BUNDLE_DIR:LSX4>"
    COMMENT "Embedding LSX4Runtime.framework and runtime resources"
    VERBATIM)

# The renderer core is the same Funnel ARM tree the Android runtime links. It is
# opt-in because a few guest-library translation units still resolve Android
# bionic APIs, so the first iOS bring-up has to shrink the set until it links.
if(LSX4_IOS_BUILD_CORE)
    set(LSX4_FUNNEL_SRC "${LSX4_ROOT}/funnel-arm/src")
    file(GLOB_RECURSE core_sources CONFIGURE_DEPENDS
        "${LSX4_FUNNEL_SRC}/shader_recompiler/*.cpp")
    list(LENGTH core_sources core_source_count)
    message(STATUS "LSX4 iOS core profile: ${core_source_count} shader_recompiler sources")

    add_library(lsx4_ios_core STATIC ${core_sources})
    target_include_directories(lsx4_ios_core PUBLIC
        "${LSX4_FUNNEL_SRC}"
        "${LSX4_ROOT}/externals/fmt/include"
        "${LSX4_ROOT}/externals/vulkan-headers/include"
        "${LSX4_ROOT}/externals/robin-map/include"
        "${LSX4_ROOT}/externals/xxhash"
        "${LSX4_ROOT}/externals/boost")
    target_compile_features(lsx4_ios_core PUBLIC cxx_std_20)
    target_link_libraries(LSX4 PRIVATE lsx4_ios_core)
    target_compile_definitions(LSX4 PRIVATE LSX4_IOS_HAS_CORE=1)
endif()
