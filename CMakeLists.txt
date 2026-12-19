# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

cmake_minimum_required(VERSION 3.25)

project(Flint LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake"
)

set(FLINT_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")

include(FlintConfig)
include(Dependencies)
include(CompilerOptions)
include(Platform)
include(Shaders)
include(Install)

# Determine library type.
if(FLINT_BUILD_SHARED)
  add_library(Flint SHARED)
else()
  add_library(Flint STATIC)
endif()

add_library(Flint::Flint ALIAS Flint)

# Collect engine sources.
file(GLOB_RECURSE FLINT_SOURCES CONFIGURE_DEPENDS
        "${FLINT_SOURCE_DIR}/src/*.cpp"
        "${FLINT_SOURCE_DIR}/src/*.h"
        "${FLINT_SOURCE_DIR}/include/*.h"
)

# Register sources.
target_sources(Flint PRIVATE
        ${FLINT_SOURCES}
        "${FLINT_TINYXML2_DIR}/tinyxml2.cpp"
        "${FLINT_TINYXML2_DIR}/tinyxml2.h"
)

# Suppress warnings from third-party source files.
set_source_files_properties(
        "${FLINT_TINYXML2_DIR}/tinyxml2.cpp"
        PROPERTIES
        COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/W0,-w>"
)

# Include directories.
target_include_directories(Flint
        PUBLIC
        $<BUILD_INTERFACE:${FLINT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
        "${FLINT_SOURCE_DIR}/src"
)

target_include_directories(Flint SYSTEM PRIVATE
        "${FLINT_TINYXML2_DIR}"
)

flint_configure_compiler(Flint)
flint_configure_platform(Flint)
flint_configure_shaders(Flint)

# Third-party dependencies.
target_link_libraries(Flint PUBLIC
        SDL3::SDL3
        SDL3_image::SDL3_image
        SDL3_ttf::SDL3_ttf
        SDL3_mixer::SDL3_mixer
        spdlog::spdlog
)


flint_stage_runtime_dependencies(Flint)

flint_configure_install(Flint)

option(FLINT_BUILD_EXAMPLES "Build Flint example applications" OFF)

if(FLINT_BUILD_EXAMPLES)
  add_subdirectory(examples/minimal)
endif()

if(FLINT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
