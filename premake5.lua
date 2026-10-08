-- SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
-- SPDX-License-Identifier: MIT
local engine_root = path.getabsolute(".")
if not output_dir then
    output_dir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"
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

    filter { "system:windows", "configurations:Debug" }
        editandcontinue "Off"

        prelinkcommands {
            'call "' .. engine_root .. '/scripts/generate-exports.bat" ' ..
            '"%{cfg.objdir}" ' ..
            '"%{cfg.objdir}\\Flint.exports.def" ' ..
            '"$(VCToolsInstallDir)bin\\Hostx64\\x64\\dumpbin.exe"'
        }

        linkoptions {
            '/DEF:"%{cfg.objdir}/Flint.exports.def"'
        }
    filter { "configurations:Release" }
        defines { "NDEBUG", "SDL_STATIC" }
        optimize "On"

    filter {}
