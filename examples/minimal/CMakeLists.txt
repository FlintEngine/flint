# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

cmake_minimum_required(VERSION 3.25)

project(MinimalExample LANGUAGES CXX)

if(NOT TARGET Flint::Flint)
  find_package(Flint CONFIG REQUIRED)
endif()

add_executable(MinimalExample
        src/main.cpp
)

target_link_libraries(MinimalExample PRIVATE Flint::Flint)

flint_stage_runtime_dependencies(MinimalExample)

if(PROJECT_IS_TOP_LEVEL)
  include(CTest)
  set(MINIMAL_BUILD_TESTS ${BUILD_TESTING})
else()
  set(MINIMAL_BUILD_TESTS ${FLINT_BUILD_TESTS})
endif()

if(MINIMAL_BUILD_TESTS)
  add_test(
          NAME MinimalExample.Validation
          COMMAND MinimalExample --validate
  )

  set_tests_properties(MinimalExample.Validation PROPERTIES
          TIMEOUT 30
          LABELS "application;graphics"
          WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  )
endif()
