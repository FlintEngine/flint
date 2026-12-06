# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)

function(flint_configure_platform target)
  target_compile_definitions(${target} PUBLIC
          $<$<CONFIG:Debug>:FLINT_DEBUG>
  )

  if(FLINT_ENABLE_CODE_HOT_RELOAD)
    target_compile_definitions(${target} PUBLIC
            FLINT_ENABLE_CODE_HOT_RELOAD
    )
  endif()

  if(FLINT_ENABLE_GPU_TRACKER)
    target_compile_definitions(${target} PUBLIC
            FLINT_ENABLE_GPU_TRACKER
    )
  endif()

  if(FLINT_BUILD_TESTS)
    target_compile_definitions(${target} PRIVATE
            FLINT_TESTS
    )
  endif()

  if(WIN32 AND FLINT_BUILD_SHARED)
    target_compile_definitions(${target}
            PRIVATE FLINT_EXPORTS
            INTERFACE FLINT_SHARED
    )
  endif()

  if(CMAKE_DL_LIBS)
    target_link_libraries(${target} PRIVATE
            ${CMAKE_DL_LIBS}
    )
  endif()

  find_package(Threads REQUIRED)

  target_link_libraries(${target} PRIVATE
          Threads::Threads
  )
endfunction()

function(flint_stage_runtime_dependencies target)
  if(WIN32 AND FLINT_BUILD_SHARED)
    add_custom_command(
            TARGET ${target}
            POST_BUILD

            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:${target}>
            $<TARGET_FILE_DIR:${target}>

            COMMAND_EXPAND_LISTS
            VERBATIM
    )
  endif()
endfunction()
