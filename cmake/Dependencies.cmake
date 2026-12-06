# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

include_guard(DIRECTORY)
include(FetchContent)

FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.12
        GIT_SHALLOW TRUE
        OVERRIDE_FIND_PACKAGE
        SYSTEM
)

FetchContent_Declare(
        SDL3_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-3.4.4
        GIT_SHALLOW TRUE
        GIT_SUBMODULES_RECURSE TRUE
        SYSTEM
)

FetchContent_Declare(
        SDL3_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-3.2.2
        GIT_SHALLOW TRUE
        GIT_SUBMODULES_RECURSE TRUE
        SYSTEM
)

FetchContent_Declare(
        SDL3_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-3.2.4
        GIT_SHALLOW TRUE
        SYSTEM
)

FetchContent_Declare(
        spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
        SYSTEM
)


set(FLINT_TINYXML2_VERSION "11.0.0")

set(FLINT_TINYXML2_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/_deps/tinyxml2-${FLINT_TINYXML2_VERSION}"
)

set(FLINT_TINYXML2_URL
        "https://raw.githubusercontent.com/leethomason/tinyxml2/${FLINT_TINYXML2_VERSION}"
)

file(MAKE_DIRECTORY "${FLINT_TINYXML2_DIR}")

foreach(FILE_NAME IN ITEMS tinyxml2.cpp tinyxml2.h)
    set(FILE_PATH "${FLINT_TINYXML2_DIR}/${FILE_NAME}")

    if(NOT EXISTS "${FILE_PATH}")
        message(STATUS "Downloading TinyXML2 ${FLINT_TINYXML2_VERSION}: ${FILE_NAME}")

        file(DOWNLOAD
                "${FLINT_TINYXML2_URL}/${FILE_NAME}"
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

function(flint_configure_dependencies)

    # SDL3
    set(SDL_SHARED ${FLINT_BUILD_SHARED})

    if(FLINT_BUILD_SHARED)
        set(SDL_STATIC OFF)
    else()
        set(SDL_STATIC ON)
    endif()

    set(SDL_TEST_LIBRARY OFF)
    set(SDL_TESTS OFF)
    set(SDL_EXAMPLES OFF)
    set(SDL_INSTALL OFF)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(SDL_X11_XSCRNSAVER OFF)
        set(SDL_X11_XTEST OFF)
    endif()

    FetchContent_MakeAvailable(SDL3)

    # SDL extension libraries
    set(BUILD_SHARED_LIBS ${FLINT_BUILD_SHARED})

    # SDL_image
    set(SDLIMAGE_AVIF OFF)
    set(SDLIMAGE_SAMPLES OFF)
    set(SDLIMAGE_TESTS OFF)
    set(SDLIMAGE_INSTALL OFF)

    if(WIN32)
        set(SDLIMAGE_VENDORED ON)
    endif()

    FetchContent_MakeAvailable(SDL3_image)

    # SDL_ttf
    set(SDLTTF_SAMPLES OFF)
    set(SDLTTF_INSTALL OFF)

    if(WIN32 OR APPLE)
        set(SDLTTF_VENDORED ON)
    endif()

    FetchContent_MakeAvailable(SDL3_ttf)

    # SDL_mixer
    set(SDLMIXER_VENDORED OFF)
    set(SDLMIXER_TESTS OFF)
    set(SDLMIXER_EXAMPLES OFF)
    set(SDLMIXER_INSTALL OFF)

    FetchContent_MakeAvailable(SDL3_mixer)

    # spdlog
    set(BUILD_SHARED_LIBS OFF)
    set(SPDLOG_BUILD_SHARED OFF)
    set(SPDLOG_BUILD_PIC ON)
    set(SPDLOG_BUILD_EXAMPLE OFF)
    set(SPDLOG_BUILD_TESTS OFF)
    set(SPDLOG_BUILD_BENCH OFF)
    set(SPDLOG_INSTALL OFF)
    set(SPDLOG_FMT_EXTERNAL OFF)

    FetchContent_MakeAvailable(spdlog)

endfunction()

flint_configure_dependencies()
