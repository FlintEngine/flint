# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)

option(FLINT_BUILD_TESTS
        "Build Flint's test suite"
        ${PROJECT_IS_TOP_LEVEL}
)

option(FLINT_WARNINGS_AS_ERRORS
        "Treat Flint compiler warnings as errors"
        OFF
)

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

get_property(FLINT_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(FLINT_MULTI_CONFIG)
  if(NOT CMAKE_BUILD_TYPE)
    message(FATAL_ERROR
            "Pass -DCMAKE_BUILD_TYPE=Debug or Release to select the Flint flavor."
    )
  endif()
  set(CMAKE_CONFIGURATION_TYPES "${CMAKE_BUILD_TYPE}" CACHE STRING
      "Flint builds one configuration per build tree" FORCE)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(FLINT_BUILD_SHARED ON)
  set(FLINT_ENABLE_CODE_HOT_RELOAD  ON)
  set(FLINT_ENABLE_GPU_TRACKER ON)
else()
  set(FLINT_BUILD_SHARED OFF)
  set(FLINT_ENABLE_CODE_HOT_RELOAD  OFF)
  set(FLINT_ENABLE_GPU_TRACKER OFF)
endif()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(PROJECT_IS_TOP_LEVEL)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
  set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()

message(STATUS "Flint configuration: ${CMAKE_BUILD_TYPE}")
message(STATUS "Flint shared library: ${FLINT_BUILD_SHARED}")
message(STATUS "Flint code hot reload: ${FLINT_ENABLE_CODE_HOT_RELOAD}")
message(STATUS "Flint GPU tracking: ${FLINT_ENABLE_GPU_TRACKER}")
message(STATUS "Flint tests: ${FLINT_BUILD_TESTS}")
