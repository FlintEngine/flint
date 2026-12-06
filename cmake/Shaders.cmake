# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)

function(flint_configure_shaders target)

  if(WIN32)
    add_custom_target(FlintShaders
            COMMAND cmd.exe /c call
            "${FLINT_SOURCE_DIR}/scripts/generate-shaders.bat"
            WORKING_DIRECTORY "${FLINT_SOURCE_DIR}"
            COMMENT "Generating Flint shaders"
            VERBATIM
    )
  else()
    add_custom_target(FlintShaders
            COMMAND bash
            "${FLINT_SOURCE_DIR}/scripts/generate-shaders.sh"
            WORKING_DIRECTORY "${FLINT_SOURCE_DIR}"
            COMMENT "Generating Flint shaders"
            VERBATIM
    )
  endif()

  add_dependencies(${target} FlintShaders)

endfunction()
