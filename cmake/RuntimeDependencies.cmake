# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(GLOBAL)

function(flint_stage_runtime_dependencies target)
  if(NOT WIN32)
    return()
  endif()

  get_target_property(target_type ${target} TYPE)

  if(NOT target_type MATCHES "^(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY)$")
    return()
  endif()
  set(runtime_dlls "$<TARGET_RUNTIME_DLLS:${target}>")

  if(MINGW)
    get_filename_component(compiler_bin_dir
            "${CMAKE_CXX_COMPILER}" DIRECTORY
    )
    set(compiler_runtimes "")


    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND NOT MSVC)
      set(compiler_runtimes
              libc++.dll
              libunwind.dll
      )
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
      set(compiler_runtimes
              libstdc++-6.dll
              libgcc_s_seh-1.dll
              libgcc_s_dw2-1.dll
              libgcc_s_sjlj-1.dll
              libwinpthread-1.dll
      )
    endif()

    foreach(runtime IN LISTS compiler_runtimes)
      if(EXISTS "${compiler_bin_dir}/${runtime}")
        list(APPEND runtime_dlls "${compiler_bin_dir}/${runtime}")
        message(STATUS "Staging runtime: ${runtime}")
      endif()
    endforeach()
  endif()

  add_custom_command(TARGET ${target} POST_BUILD
          COMMAND "${CMAKE_COMMAND}"
          "-DFLINT_RUNTIME_DLLS=${runtime_dlls}"
          "-DFLINT_RUNTIME_DESTINATION=$<TARGET_FILE_DIR:${target}>"
          -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CopyRuntimeDependencies.cmake"
          VERBATIM
  )
endfunction()
