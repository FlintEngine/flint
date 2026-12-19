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

if(PROJECT_IS_TOP_LEVEL)
  add_custom_target(run
          COMMAND "$<TARGET_FILE:MinimalExample>"
          DEPENDS MinimalExample
          WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
          USES_TERMINAL
          VERBATIM
  )
elseif(WIN32 AND FLINT_BUILD_SHARED)
  add_custom_command(TARGET MinimalExample POST_BUILD
          COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_RUNTIME_DLLS:MinimalExample>
          $<TARGET_FILE_DIR:MinimalExample>
          COMMAND_EXPAND_LISTS
          VERBATIM
  )
endif()

if(WIN32 AND MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  get_filename_component(COMPILER_BIN_DIR
          "${CMAKE_CXX_COMPILER}" DIRECTORY
  )

  foreach(runtime IN ITEMS libc++.dll libunwind.dll)
    if(EXISTS "${COMPILER_BIN_DIR}/${runtime}")
      add_custom_command(TARGET MinimalExample POST_BUILD
              COMMAND ${CMAKE_COMMAND} -E copy_if_different
              "${COMPILER_BIN_DIR}/${runtime}"
              "$<TARGET_FILE_DIR:MinimalExample>"
              VERBATIM
      )
    endif()
  endforeach()
endif()
