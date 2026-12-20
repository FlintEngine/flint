# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(Licenses)

function(flint_configure_install target)
  if(APPLE)
    set_target_properties(${target} PROPERTIES
            INSTALL_RPATH "@loader_path"
    )
  elseif(UNIX)
    set_target_properties(${target} PROPERTIES
            INSTALL_RPATH "$ORIGIN"
    )
  endif()

  install(TARGETS ${target}
          EXPORT FlintTargets
          RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
          LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
          ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  )

  install(
          DIRECTORY "${FLINT_SOURCE_DIR}/include/"
          DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
  )

  install(EXPORT FlintTargets
          FILE FlintTargets.cmake
          NAMESPACE Flint::
          DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/Flint"
  )

  install(
          FILES
          "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/RuntimeDependencies.cmake"
          "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CopyRuntimeDependencies.cmake"
          DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/Flint"
  )

  configure_package_config_file(
          "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/FlintConfig.cmake.in"
          "${CMAKE_CURRENT_BINARY_DIR}/FlintConfig.cmake"
          INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/Flint"
  )

  install(
          FILES "${CMAKE_CURRENT_BINARY_DIR}/FlintConfig.cmake"
          DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/Flint"
  )

  flint_configure_licenses()
endfunction()
