# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)

include(GNUInstallDirs)
include(FetchContent)

function(flint_configure_licenses)
  set(license_dir "${CMAKE_INSTALL_DATADIR}/licenses/Flint")

  install(FILES
          "${FLINT_SOURCE_DIR}/LICENSE"
          "${FLINT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
          DESTINATION "${license_dir}"
  )

  install(DIRECTORY "${FLINT_SOURCE_DIR}/LICENSES/"
          DESTINATION "${license_dir}"
  )

  FetchContent_GetProperties(spdlog SOURCE_DIR spdlog_source_dir)

  install(FILES "${spdlog_source_dir}/LICENSE"
          DESTINATION "${license_dir}/spdlog"
  )

  install(FILES "${spdlog_source_dir}/include/spdlog/fmt/bundled/fmt.license.rst"
          DESTINATION "${license_dir}/fmt"
  )

  install(FILES "${FLINT_TINYXML2_DIR}/LICENSE.txt"
          DESTINATION "${license_dir}/tinyxml2"
  )

  file(READ "${FLINT_SOURCE_DIR}/LICENSES/OFL-1.1.txt" noto_ofl)
  set(noto_license "${CMAKE_CURRENT_BINARY_DIR}/NotoSans-LICENSE.txt")
  file(WRITE "${noto_license}"
          "Copyright 2022 The Noto Project Authors (https://github.com/notofonts/latin-greek-cyrillic)\n\n"
          "${noto_ofl}"
  )

  install(FILES "${noto_license}"
          DESTINATION "${license_dir}/NotoSans"
          RENAME LICENSE.txt
  )

  FetchContent_GetProperties(SDL3 SOURCE_DIR sdl3_source_dir)

  install(FILES "${sdl3_source_dir}/LICENSE.txt"
          DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/SDL3"
  )

  FetchContent_GetProperties(SDL3_ttf SOURCE_DIR sdl_ttf_source_dir)

  if(TARGET freetype)
    get_target_property(freetype_source_dir freetype SOURCE_DIR)
    if(freetype_source_dir STREQUAL "${sdl_ttf_source_dir}/external/freetype")
      install(FILES
              "${freetype_source_dir}/LICENSE.TXT"
              "${freetype_source_dir}/docs/FTL.TXT"
              "${freetype_source_dir}/docs/GPLv2.TXT"
              DESTINATION "${license_dir}/FreeType"
      )
    endif()
  endif()

  if(TARGET harfbuzz)
    get_target_property(harfbuzz_source_dir harfbuzz SOURCE_DIR)
    if(harfbuzz_source_dir STREQUAL "${sdl_ttf_source_dir}/external/harfbuzz")
      install(FILES "${harfbuzz_source_dir}/COPYING"
              DESTINATION "${license_dir}/HarfBuzz"
      )
    endif()
  endif()

  if(TARGET plutosvg)
    get_target_property(plutosvg_source_dir plutosvg SOURCE_DIR)
    if(plutosvg_source_dir STREQUAL "${sdl_ttf_source_dir}/external/plutosvg")
      install(FILES "${plutosvg_source_dir}/LICENSE"
              DESTINATION "${license_dir}/PlutoSVG"
      )
    endif()
  endif()

  if(TARGET plutovg)
    get_target_property(plutovg_source_dir plutovg SOURCE_DIR)
    if(plutovg_source_dir STREQUAL "${sdl_ttf_source_dir}/external/plutovg")
      install(FILES "${plutovg_source_dir}/LICENSE"
              DESTINATION "${license_dir}/PlutoVG"
      )
    endif()
  endif()
endfunction()
