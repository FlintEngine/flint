# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

# doctest
set(FLINT_DOCTEST_VERSION "2.5.0")

set(FLINT_DOCTEST_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/_deps/doctest-${FLINT_DOCTEST_VERSION}"
)

set(FLINT_DOCTEST_URL
        "https://raw.githubusercontent.com/doctest/doctest/v${FLINT_DOCTEST_VERSION}"
)

file(MAKE_DIRECTORY "${FLINT_DOCTEST_DIR}")

foreach(FILE_NAME IN ITEMS doctest.h LICENSE.txt)

  if(FILE_NAME STREQUAL "doctest.h")
    set(FILE_URL "${FLINT_DOCTEST_URL}/doctest/doctest.h")
  else()
    set(FILE_URL "${FLINT_DOCTEST_URL}/LICENSE.txt")
  endif()

  set(FILE_PATH "${FLINT_DOCTEST_DIR}/${FILE_NAME}")

  if(NOT EXISTS "${FILE_PATH}")
    message(STATUS "Downloading doctest ${FLINT_DOCTEST_VERSION}: ${FILE_NAME}")

    file(DOWNLOAD
            "${FILE_URL}"
            "${FILE_PATH}.tmp"
            TLS_VERIFY ON
            STATUS DOWNLOAD_STATUS
    )

    list(GET DOWNLOAD_STATUS 0 STATUS_CODE)
    list(GET DOWNLOAD_STATUS 1 STATUS_MESSAGE)

    if(NOT STATUS_CODE EQUAL 0)
      file(REMOVE "${FILE_PATH}.tmp")
      message(FATAL_ERROR
              "Failed to download ${FILE_NAME}: ${STATUS_MESSAGE}"
      )
    endif()

    file(RENAME "${FILE_PATH}.tmp" "${FILE_PATH}")
  endif()

endforeach()

# Collect test sources.
file(GLOB_RECURSE FLINT_TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

file(GLOB_RECURSE FLINT_SDK_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/sdk/*.cpp"
)

list(REMOVE_ITEM FLINT_TEST_SOURCES ${FLINT_SDK_SOURCES})

# Create test executable.
add_executable(FlintTests ${FLINT_TEST_SOURCES})

target_compile_definitions(FlintTests PRIVATE
        FLINT_TESTS
)

target_include_directories(FlintTests PRIVATE
        "${FLINT_SOURCE_DIR}/src"
)

target_include_directories(FlintTests SYSTEM PRIVATE
        "${FLINT_DOCTEST_DIR}"
        "${FLINT_TINYXML2_DIR}"
)

target_link_libraries(FlintTests PRIVATE
        Flint::Flint
)

flint_configure_compiler(FlintTests)
flint_stage_runtime_dependencies(FlintTests)

# Register with CTest.
add_test(
        NAME FlintTests
        COMMAND FlintTests
)

set_tests_properties(FlintTests PROPERTIES
        TIMEOUT 60
        LABELS "unit"
)
