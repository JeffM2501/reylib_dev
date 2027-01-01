-- reylib build script, for premake 5.0.0-beta4 or newer
--
--   premake5 vs2022    build/reylib.sln
--   premake5 gmake2    build/Makefile
--
-- Add --imgui or --nuklear to also get these extras, see extras/README.md

local SDL_VERSION = "3.4.22"
local SDL_SHA256 = "8e2abf2c6a0d91593b1cc9af6da5368f916da7fc8defae1bb1921247ba30954b"
local SDL_ZIP = "SDL3-devel-" .. SDL_VERSION .. "-VC.zip"
local SDL_URL = "https://github.com/libsdl-org/SDL/releases/download/release-" .. SDL_VERSION .. "/" .. SDL_ZIP

newoption {
    trigger = "sdl3",
    value = "PATH",
    description = "Windows: use this SDL3 VC development package instead of downloading SDL " .. SDL_VERSION
}

newoption {
    trigger = "shared",
    description = "Build reylib as a shared library"
}

newoption {
    trigger = "imgui",
    description = "Also build the extra for Dear ImGui. Downloads it the first time"
}

newoption {
    trigger = "nuklear",
    description = "Also build the extra for Nuklear. Downloads it the first time"
}

local generating = _ACTION ~= nil and _ACTION ~= "clean" and not _OPTIONS["help"]
local isWindows = os.istarget("windows")

-- Windows uses the official SDL package, for both Visual Studio and MinGW. Other systems use their installed SDL3.
local function find_sdl()
    if _OPTIONS["sdl3"] then
        local dir = path.getabsolute(_OPTIONS["sdl3"], _WORKING_DIR)
        if generating and not os.isfile(dir .. "/include/SDL3/SDL.h") then
            error("--sdl3: there is no include/SDL3/SDL.h in " .. dir, 0)
        end
        return dir
    end

    local dir = path.getabsolute("external/SDL3-" .. SDL_VERSION)
    if not generating or os.isfile(dir .. "/include/SDL3/SDL.h") then
        return dir
    end

    local manual = "\nDownload " .. SDL_URL .. "\nand extract it into the external folder, or pass --sdl3=PATH."
    local zipFile = path.getabsolute("external/" .. SDL_ZIP)

    print("Downloading " .. SDL_URL)
    local result, code = http.download(SDL_URL, zipFile, {})
    if result ~= "OK" then
        os.remove(zipFile)
        error("Could not download SDL3: " .. tostring(result) .. " (" .. tostring(code) .. ")" .. manual, 0)
    end

    local hash = os.outputof('certutil -hashfile "' .. path.translate(zipFile, "\\") .. '" SHA256') or ""
    if not hash:lower():find(SDL_SHA256, 1, true) then
        os.remove(zipFile)
        error("The downloaded SDL3 package is not the expected file, so it was deleted." .. manual, 0)
    end

    zip.extract(zipFile, path.getabsolute("external"))
    os.remove(zipFile)

    if not os.isfile(dir .. "/include/SDL3/SDL.h") then
        error("Could not extract " .. SDL_ZIP .. manual, 0)
    end
    return dir
end

local sdlDir = isWindows and find_sdl() or nil

local function include_sdl()
    if sdlDir then
        includedirs { sdlDir .. "/include" }
    elseif generating then
        local flags, code = os.outputof("pkg-config --cflags sdl3")
        if code ~= 0 then
            error("SDL3 was not found. Install its development package and pkg-config.", 0)
        end
        if flags ~= "" then
            buildoptions { flags }
        end
    end
end

local function link_sdl()
    if sdlDir then
        links { "SDL3" }

        filter "platforms:x64"
            libdirs { sdlDir .. "/lib/x64" }
        filter "platforms:x86"
            libdirs { sdlDir .. "/lib/x86" }
        filter "platforms:ARM64"
            libdirs { sdlDir .. "/lib/arm64" }
        filter {}
    elseif generating then
        -- Linkers on Linux need the libraries after reylib, so they can not all go into linkoptions
        for option in os.outputof("pkg-config --libs sdl3"):gmatch("%S+") do
            local name = option:match("^%-l(.+)")
            if name then
                links { name }
            else
                linkoptions { option }
            end
        end
        links { "m" }
    end
end

-- All programs are in the same folder, so this only has to happen once
local function copy_sdl()
    if sdlDir then
        filter "platforms:x64"
            postbuildcommands { '{COPYFILE} "' .. sdlDir .. '/lib/x64/SDL3.dll" "%{cfg.targetdir}"' }
        filter "platforms:x86"
            postbuildcommands { '{COPYFILE} "' .. sdlDir .. '/lib/x86/SDL3.dll" "%{cfg.targetdir}"' }
        filter "platforms:ARM64"
            postbuildcommands { '{COPYFILE} "' .. sdlDir .. '/lib/arm64/SDL3.dll" "%{cfg.targetdir}"' }
        filter {}
    end
end

-- The libraries for the extras are not part of reylib. They are only downloaded when the option with their name is used.
-- The addresses have the commit in them, so that they always give the same files.
local EXTRA_LIBRARIES =
{
    imgui =
    {
        folder = "external/imgui-1.93.1-docking",
        check = "imgui.h",
        url = "https://github.com/ocornut/imgui/archive/144727fad6ded3055d388dadc4072c9c25ee1891.zip",
        zipFolder = "external/imgui-144727fad6ded3055d388dadc4072c9c25ee1891"
    },
    nuklear =
    {
        folder = "external/nuklear-4.13.4",
        check = "nuklear.h",
        url = "https://raw.githubusercontent.com/Immediate-Mode-UI/Nuklear/f101764f7a2ec99e0db7895d148069eda96cce2b/nuklear.h"
    }
}

-- Returns the folder of the library, or nil if this extra is not wanted
local function find_extra_library(name)
    if not _OPTIONS[name] then
        return nil
    end

    local library = EXTRA_LIBRARIES[name]
    local dir = path.getabsolute(library.folder)
    if os.isfile(dir .. "/" .. library.check) then
        return dir
    end
    if not generating then
        return nil
    end

    local function fail(message)
        local goal = library.zipFolder and "extract it, and rename its folder to " or "put it into "
        error(message .. "\nDownload " .. library.url .. "\n" .. goal .. library.folder, 0)
    end

    -- Only gets its real name when it is complete
    local download = path.getabsolute("external/" .. name .. "-download")
    print("Downloading " .. library.url)
    local result, code = http.download(library.url, download, {})
    if result ~= "OK" then
        os.remove(download)
        fail("Could not download " .. name .. ": " .. tostring(result) .. " (" .. tostring(code) .. ")")
    end

    if library.zipFolder then
        zip.extract(download, path.getabsolute("external"))
        os.remove(download)
        os.rename(path.getabsolute(library.zipFolder), dir)
    else
        os.mkdir(dir)
        os.rename(download, dir .. "/" .. library.check)
    end

    if not os.isfile(dir .. "/" .. library.check) then
        fail("Could not unpack " .. name)
    end
    return dir
end

-- Everything a program that uses reylib needs
local function reylib_program()
    kind "ConsoleApp"
    includedirs { "include", "external" } -- external has the stb and dr libraries, for the reylib_io headers
    links { "reylib" }
    link_sdl()

    if _OPTIONS["shared"] then
        defines { "REYLIB_USE_SHARED" }
    end
end

workspace "reylib"
    location "build"
    configurations { "Debug", "Release" }

    if _ACTION and _ACTION:startswith("vs") then
        platforms { "x64", "x86", "ARM64" }
    elseif os.hostarch() == "ARM64" then
        platforms { "ARM64" }
    else
        platforms { "x64" }
    end

    cdialect "C17"
    cppdialect "C++17"

    -- premake 5.0.0 no longer has flags, and the betas before it do not all have the new name
    if multiprocessorcompile then
        multiprocessorcompile "On"
    else
        flags { "MultiProcessorCompile" }
    end

    targetdir "bin/%{cfg.platform}/%{cfg.buildcfg}"
    objdir "build/obj/%{prj.name}"

    filter "platforms:x64"
        architecture "x86_64"
    filter "platforms:x86"
        architecture "x86"
    filter "platforms:ARM64"
        architecture "ARM64"

    filter "configurations:Debug"
        defines { "_DEBUG" }
        symbols "On"
    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "On"

    filter "system:windows"
        defines { "_CRT_SECURE_NO_WARNINGS" }
    filter {}

project "reylib"
    language "C"
    files { "include/**.h", "src/**.h", "src/**.c" }
    includedirs { "include", "src" }
    include_sdl()

    -- Listed for editing only, tools/compile_shaders.py and tools/make_shader.py compile them
    if _ACTION and _ACTION:startswith("vs") then
        files { "include/*.hlsl", "src/shaders/*.hlsl", "src/shaders/*.metal" }
        filter "files:**.hlsl or **.metal"
            buildaction "None"
        filter {}
    end

    if _OPTIONS["shared"] then
        kind "SharedLib"
        defines { "REYLIB_BUILD_SHARED" }
        link_sdl()
    else
        kind "StaticLib"
    end
    copy_sdl()

group "examples"

project "basic_window"
    language "C"
    files { "examples/basic/*.c" }
    reylib_program()
    debugdir "%{cfg.targetdir}"
    postbuildcommands { '{COPYDIR} "' .. path.getabsolute("examples/basic/resources") .. '" "%{cfg.targetdir}/resources"' }

project "basic_3d"
    language "C"
    files { "examples/basic_3d/*.c" }
    reylib_program()
    debugdir "%{cfg.targetdir}"

project "model_viewer"
    language "C"
    files { "examples/model_viewer/*.c" }
    reylib_program()
    debugdir "%{cfg.targetdir}"

-- In the folder with the same name, as a solution can not have both next to each other
group "examples/shaders"

project "shaders"
    language "C"
    files { "examples/shaders/shaders.c", "examples/shaders/water.h", "examples/shaders/dissolve.h", "examples/shaders/old_screen.h" }
    reylib_program()
    debugdir "%{cfg.targetdir}"

-- Every .c file in these folders is a program of its own, called for example core_input_keys.
-- To add one, put the file there and run premake again.
for _, category in ipairs { "core", "shapes", "textures", "text", "models", "shaders", "audio" } do
    group("examples/" .. category)

    local sources = os.matchfiles("examples/" .. category .. "/*.c")
    table.sort(sources)
    for _, source in ipairs(sources) do
        -- This one is above
        if source ~= "examples/shaders/shaders.c" then
            project(category .. "_" .. path.getbasename(source))
                language "C"
                files { source, "examples/examples.h" }

                -- The headers next to it that it uses, and the shaders they are made from
                for name in io.readfile(source):gmatch('#include "([%w_]+)%.h"') do
                    local file = "examples/" .. category .. "/" .. name
                    if os.isfile(file .. ".h") then
                        files { file .. ".h" }
                    end
                    if os.isfile(file .. ".hlsl") and _ACTION and _ACTION:startswith("vs") then
                        files { file .. ".hlsl" }
                    end
                end
                filter "files:**.hlsl"
                    buildaction "None"
                filter {}

                includedirs { "examples" }
                if io.readfile(source):find('#include "SDL3/', 1, true) then
                    include_sdl()   -- For its threads
                end
                reylib_program()
                debugdir "%{cfg.targetdir}"
                dependson { "basic_window" }    -- It copies the resources
        end
    end
end

-- A library of its own, called for example reylib_imgui, that programs link to besides reylib
local function reylib_extra(name, libraryDir)
    project("reylib_" .. name)
        kind "StaticLib"
        files { "extras/" .. name .. "/*.h", "extras/" .. name .. "/*.c", "extras/" .. name .. "/*.cpp" }
        includedirs { "include", "extras/" .. name, libraryDir }

        if _OPTIONS["shared"] then
            defines { "REYLIB_USE_SHARED" }
        end
end

-- The example of an extra, called for example imgui_example
local function reylib_extra_example(name, libraryDir)
    project(name .. "_example")
        files { "extras/" .. name .. "/example/*" }
        includedirs { "extras/" .. name, libraryDir }
        links { "reylib_" .. name }     -- Has to come before reylib, for linkers on Linux
        reylib_program()
        debugdir "%{cfg.targetdir}"
end

group "extras"

local imguiDir = find_extra_library("imgui")
if imguiDir then
    reylib_extra("imgui", imguiDir)
        language "C++"
        files { imguiDir .. "/*.h", imguiDir .. "/*.cpp" }
    reylib_extra_example("imgui", imguiDir)
        language "C++"
end

local nuklearDir = find_extra_library("nuklear")
if nuklearDir then
    reylib_extra("nuklear", nuklearDir)
        language "C"
        files { nuklearDir .. "/nuklear.h" }
    reylib_extra_example("nuklear", nuklearDir)
        language "C"
end

group "tests"

project "api_test"
    language "C++"
    files { "tests/api_test.cpp" }
    include_sdl()
    reylib_program()
    debugdir "%{cfg.targetdir}"

project "math_test"
    language "C++"
    files { "tests/math_test.cpp" }
    reylib_program()
    debugdir "%{cfg.targetdir}"

group ""
