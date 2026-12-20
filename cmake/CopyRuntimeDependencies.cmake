# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

cmake_minimum_required(VERSION 3.25)

foreach(runtime IN LISTS FLINT_RUNTIME_DLLS)
  if(runtime STREQUAL "")
    continue()
  endif()

  get_filename_component(filename "${runtime}" NAME)

  set(destination
          "${FLINT_RUNTIME_DESTINATION}/${filename}"
  )

  if(NOT "${runtime}" STREQUAL "${destination}")
    file(COPY_FILE
            "${runtime}"
            "${destination}"
            ONLY_IF_DIFFERENT
    )
  endif()
endforeach()
