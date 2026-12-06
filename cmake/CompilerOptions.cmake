# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)

function(flint_configure_compiler target)
  target_compile_features(${target} PUBLIC cxx_std_20)

  set_target_properties(${target} PROPERTIES
          CXX_EXTENSIONS OFF
  )

  if(MSVC)
    target_compile_options(${target} PRIVATE
            /utf-8
            /W4
            /external:W0
    )
    if(FLINT_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
    if(FLINT_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()
