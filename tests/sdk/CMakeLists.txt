# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

cmake_minimum_required(VERSION 3.25)

project(FlintSDKValidation LANGUAGES CXX)

find_package(Flint CONFIG REQUIRED)

add_executable(FlintSDKValidation main.cpp)

target_link_libraries(FlintSDKValidation PRIVATE
        Flint::Flint
)

flint_stage_runtime_dependencies(FlintSDKValidation)

include(CTest)

if(BUILD_TESTING)
  add_test(
          NAME FlintSDK.Validation
          COMMAND FlintSDKValidation
  )

  set_tests_properties(FlintSDK.Validation PROPERTIES
          TIMEOUT 30
          LABELS "sdk"
  )
endif()

message(STATUS "Flint package: ${Flint_DIR}")
