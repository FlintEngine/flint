-- SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
-- SPDX-License-Identifier: MIT
local engine_root = path.getabsolute(_SCRIPT_DIR)
if not output_dir then
    output_dir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"
end

local is_standalone = path.getabsolute(_MAIN_SCRIPT_DIR):lower() == engine_root:lower()

if is_standalone then
    newoption {
        trigger = "xcode-config",
        value = "CONFIG",
        description = "Configuration to generate for Xcode",
        allowed = {
            { "Debug", "Shared Flint with hot reload" },
            { "Release", "Static Flint without hot reload" },
        },
    }

    local xcode_config = nil
    if _ACTION == "xcode4" then
        xcode_config = _OPTIONS["xcode-config"] or "Debug"
    end

    workspace "Flint"
        configurations(xcode_config and { xcode_config } or { "Debug", "Release" })
        startproject "FlintTests"
        filter "system:macosx"
            architecture "ARM64"
        filter "system:not macosx"
            architecture "x64"
        filter {}
end

-- Absolute paths — used by gcc/clang/msvc on Linux, Windows, macOS command line
local vendor_includes = {
    engine_root .. "/vendor/sdl/include",
    engine_root .. "/vendor/sdl_image/include",
    engine_root .. "/vendor/sdl_ttf/include",
    engine_root .. "/vendor/sdl_mixer/include",
    engine_root .. "/vendor/spdlog/include",
    engine_root .. "/vendor/tinyxml"
}

-- Workspace-relative paths — required by Xcode so it can resolve
-- includes relative to the .xcworkspace location
local vendor_includes_xcode = {
    "%{wks.location}/engine/vendor/sdl/include",
    "%{wks.location}/engine/vendor/sdl_image/include",
    "%{wks.location}/engine/vendor/sdl_ttf/include",
    "%{wks.location}/engine/vendor/sdl_mixer/include",
    "%{wks.location}/engine/vendor/spdlog/include",
    "%{wks.location}/engine/vendor/tinyxml",
}

-- Expose to the game premake so it can reference vendors without
-- hardcoding engine-internal paths
flint_vendor_includes       = vendor_includes
flint_vendor_includes_xcode = vendor_includes_xcode
flint_engine_root           = engine_root

project "Flint"
    kind "StaticLib"
    language "C++"
    defines { "FLINT_TESTS" }

    targetdir ("%{wks.location}/bin/" .. output_dir)
    objdir    ("%{wks.location}/bin-intermediates/" .. output_dir .. "/%{prj.name}")

    files {
        engine_root .. "/include/**.h",
        engine_root .. "/src/**.h",
        engine_root .. "/src/**.cpp",
        engine_root .. "/src/generated/**.h",
        engine_root .. "/vendor/tinyxml/tinyxml2.cpp",
    }

    includedirs {
        engine_root .. "/include",
        engine_root .. "/src",
    }
    externalincludedirs(vendor_includes)
    flags { "MultiProcessorCompile" }

    filter { "system:windows" }
        cppdialect "c++20"
        buildoptions { "/utf-8" }
        prebuildcommands {
            'call "' .. engine_root .. '/scripts/generate-shaders.bat"'
        }

    filter { "system:linux" }
        cppdialect "c++20"
        buildoptions { "-Wall", "-Wextra", "-pedantic" }
        prebuildcommands {
            'chmod +x "' .. engine_root .. '/scripts/generate-shaders.sh"',
            '"' .. engine_root .. '/scripts/generate-shaders.sh"',
        }

    filter { "system:macosx" }
        cppdialect "c++20"
        buildoptions { "-std=c++20" }
        prebuildcommands {
            'chmod +x "' .. engine_root .. '/scripts/generate-shaders.sh"',
            '"' .. engine_root .. '/scripts/generate-shaders.sh"',
        }
        xcodebuildsettings {
            ["ALWAYS_SEARCH_USER_PATHS"] = "NO",
            ["MACOSX_DEPLOYMENT_TARGET"] = "14.6",
            ["ARCHS"] = "arm64 x86_64",
            ["ONLY_ACTIVE_ARCH"] = "NO",
        }
        externalincludedirs(vendor_includes_xcode)

    filter { "configurations:Debug" }
        kind "SharedLib"

        defines {
            "FLINT_DEBUG",
            "FLINT_ENABLE_GPU_TRACKER",
            "FLINT_ENABLE_CODE_HOT_RELOAD"
        }

        symbols "On"
        optimize "Off"

        libdirs {
            engine_root .. "/vendor/sdl/build/Debug",
            engine_root .. "/vendor/sdl_image/build/Debug",
            engine_root .. "/vendor/sdl_ttf/build/Debug",
            engine_root .. "/vendor/sdl_mixer/build/Debug",
            engine_root .. "/vendor/spdlog/build/Debug",
        }

        links {
            "SDL3",
            "SDL3_image",
            "SDL3_ttf",
            "SDL3_mixer",
            "spdlogd",
        }

    filter { "system:linux or macosx", "configurations:Debug" }
        linkoptions {
            "-Wl,-rpath," .. engine_root .. "/vendor/sdl/build/Debug",
            "-Wl,-rpath," .. engine_root .. "/vendor/sdl_image/build/Debug",
            "-Wl,-rpath," .. engine_root .. "/vendor/sdl_ttf/build/Debug",
            "-Wl,-rpath," .. engine_root .. "/vendor/sdl_mixer/build/Debug",
        }

    filter { "system:windows", "configurations:Debug" }
        defines { "FLINT_EXPORTS" }
        editandcontinue "Off"

        postbuildcommands {
          '{COPYFILE} "' .. engine_root .. '/vendor/sdl/build/Debug/SDL3.dll" "%{cfg.targetdir}"',
          '{COPYFILE} "' .. engine_root .. '/vendor/sdl_image/build/Debug/SDL3_image.dll" "%{cfg.targetdir}"',
          '{COPYFILE} "' .. engine_root .. '/vendor/sdl_ttf/build/Debug/SDL3_ttf.dll" "%{cfg.targetdir}"',
          '{COPYFILE} "' .. engine_root .. '/vendor/sdl_mixer/build/Debug/SDL3_mixer.dll" "%{cfg.targetdir}"',
        }

    filter { "configurations:Release" }
        defines { "NDEBUG", "SDL_STATIC" }
        optimize "On"

    filter {}

function flint_link_vendor_release()
    filter { "system:windows", "configurations:Release" }
        libdirs {
            engine_root .. "/vendor/sdl/build/Release",
            engine_root .. "/vendor/sdl_ttf/build/Release",
            engine_root .. "/vendor/sdl_ttf/build/external/freetype/Release",
            engine_root .. "/vendor/sdl_ttf/build/external/harfbuzz/Release",
            engine_root .. "/vendor/sdl_ttf/build/external/plutosvg/Release",
            engine_root .. "/vendor/sdl_ttf/build/external/plutovg/Release",
            engine_root .. "/vendor/sdl_image/build/Release",
            engine_root .. "/vendor/sdl_mixer/build/Release",
            engine_root .. "/vendor/spdlog/build/Release",
        }
        links {
            "SDL3-static", "SDL3_image-static", "SDL3_ttf-static", "SDL3_mixer-static",
            "spdlog", "freetype", "harfbuzz", "plutosvg", "plutovg",
            "winmm", "opengl32", "gdi32", "version", "imm32", "setupapi",
            "cfgmgr32", "user32", "ole32", "oleaut32", "shell32", "advapi32",
            "Rpcrt4", "Usp10",
        }
    filter { "system:linux", "configurations:Release" }
        libdirs {
            engine_root .. "/vendor/sdl/build/Release",
            engine_root .. "/vendor/sdl_image/build/Release",
            engine_root .. "/vendor/sdl_ttf/build/Release",
            engine_root .. "/vendor/sdl_ttf/build/Release/external/freetype",
            engine_root .. "/vendor/sdl_ttf/build/Release/external/harfbuzz",
            engine_root .. "/vendor/sdl_mixer/build/Release",
            engine_root .. "/vendor/spdlog/build/Release",
        }
        links {
            "SDL3_image", "SDL3_ttf", "SDL3_mixer", "SDL3",
            "spdlog", "freetype", "harfbuzz",
            "pthread", "dl",
            "X11", "Xrandr", "Xcursor", "Xrender", "Xext",
            "Xfixes", "Xi", "Xinerama", "GL", "udev",
        }
    filter { "system:macosx", "configurations:Release" }
        libdirs {
            engine_root .. "/vendor/sdl/build/Release",
            engine_root .. "/vendor/sdl_image/build/Release",
            engine_root .. "/vendor/sdl_ttf/build/Release",
            engine_root .. "/vendor/sdl_ttf/build/Release/external/freetype",
            engine_root .. "/vendor/sdl_ttf/build/Release/external/harfbuzz",
            engine_root .. "/vendor/sdl_ttf/build/Release/external/plutosvg",
            engine_root .. "/vendor/sdl_ttf/build/Release/external/plutovg",
            engine_root .. "/vendor/sdl_mixer/build/Release",
            engine_root .. "/vendor/spdlog/build/Release",
        }
        links {
            "SDL3_image", "SDL3_ttf", "SDL3_mixer", "SDL3",
            "spdlog", "freetype", "harfbuzz", "plutosvg", "plutovg",
            "Metal.framework", "MetalKit.framework", "QuartzCore.framework",
            "UniformTypeIdentifiers.framework", "AVFoundation.framework",
            "CoreMedia.framework", "CoreHaptics.framework",
            "CoreFoundation.framework", "CoreGraphics.framework",
            "CoreServices.framework", "Cocoa.framework",
            "AudioToolbox.framework", "CoreVideo.framework",
            "ForceFeedback.framework", "CoreAudio.framework",
            "IOKit.framework", "ApplicationServices.framework",
            "Carbon.framework", "GameController.framework",
        }
    filter {}
end
project "FlintTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++20"
    defines { "FLINT_TESTS" }
    targetdir ("%{wks.location}/bin/" .. output_dir)
    objdir    ("%{wks.location}/bin-intermediates/" .. output_dir .. "/%{prj.name}")
    files { engine_root .. "/tests/**.cpp" }
    removefiles { engine_root .. "/tests/sdk/**" }
    includedirs {
        engine_root .. "/include",
        engine_root .. "/src",
        engine_root .. "/vendor/doctest",
    }
    externalincludedirs(vendor_includes)
    links { "Flint" }
    flags { "MultiProcessorCompile" }
    filter { "system:windows", "configurations:Debug" }
        defines { "FLINT_SHARED" }
    filter { "system:windows" }
        buildoptions { "/utf-8" }
    filter { "system:linux" }
        buildoptions { "-Wall", "-Wextra", "-pedantic" }
    filter { "configurations:Debug" }
        defines { "FLINT_DEBUG" }
        symbols "On"
        optimize "Off"
    filter { "configurations:Release" }
        defines { "NDEBUG", "SDL_STATIC" }
        symbols "On"
        optimize "On"
    flint_link_vendor_release()
