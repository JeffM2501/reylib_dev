# reylib for AI agents

reylib is a C17 library for games, built on SDL3 and its GPU API. It was inspired by raylib but is **not compatible with it**.

## Before you write code that uses reylib

- **Do not guess from raylib.** Names, parameters, defaults and member names differ, and some differences compile without a warning. Read [docs/RAYLIB_TO_REYLIB.md](docs/RAYLIB_TO_REYLIB.md) first.
- **The `rl` prefix is not rlgl.** There is no OpenGL and no immediate mode.
- **Look up every function that you have not seen in this repository:**
  - Search for its name in `docs/api.json`. Every line there is one function or type, with its signature, comment and examples.
  - `docs/API.md` has the same as the headers, one section for each. It is long, so read only the section you need.
- **Copy from an example.** `examples` has small programs for almost everything, sorted into `core`, `shapes`, `textures`, `text`, `models`, `shaders` and `audio`. The [README](README.md) explains each area.
- **Loaders are optional headers.** `rlLoadTexture`, `rlLoadSound` and others need `#define REYLIB_IO_IMAGE_IMPLEMENTATION` or similar in exactly one source file. An unresolved `rlLoad...` function usually means that this is missing.

## Where things are

| Path | What |
| --- | --- |
| `include/reylib*.h` | The public API, one header for each area. `reylib.h` includes all but the optional `reylib_io_*.h`. |
| `src/` | The library. `reylib_gpu.c` is the only file that draws with SDL_GPU, `platforms/sdl` has the window and events. |
| `src/shaders/` | The built-in shaders. `reylib_shaders_2d.h` is generated. |
| `examples/` | One program for each `.c` file. `examples.h` has helpers that are not part of reylib. |
| `extras/` | Backends for Dear ImGui and Nuklear |
| `tests/` | `api_test.cpp` for everything, `math_test.cpp` for `reylib_math.h` |
| `tools/` | Python scripts that make generated files |
| `premake5.lua` | The build. There is no CMake. |
| `build/`, `bin/` | Generated, never edit or commit them |
| `external/` | Libraries of others, do not edit them |
| `PARITY_REPORT.md` | What is there compared with raylib, how it works inside, and known limits |

## Build and test

Run these in the root folder. If `premake5` is not in the PATH it may be in the root folder, then use `./premake5`. Do not use the `.bat` files, they wait for a key when something fails.

**Linux and macOS** need SDL3, pkg-config and premake 5:
```
premake5 gmake
make -C build -j8 api_test math_test
cd bin/x64/Debug && ./math_test && ./api_test
```
On a Mac with Apple Silicon the folder is `bin/ARM64/Debug`.

**Windows with MinGW-W64**, SDL3 is downloaded the first time:
```
premake5 gmake
make -C build SHELL=CMD config=debug_x64 -j8 api_test math_test
```

**Windows with Visual Studio**, in a developer prompt. Use `vs2022` or `vs2026`:
```
premake5 vs2022
msbuild build/api_test.vcxproj -p:Configuration=Debug -p:Platform=x64 -m -v:m
msbuild build/math_test.vcxproj -p:Configuration=Debug -p:Platform=x64 -m -v:m
```

- Programs are in `bin/<platform>/<configuration>`. Both tests print `FAIL` for what went wrong and return the number of failures.
- `api_test` opens a window and needs a GPU or a software driver. Without a screen use `SDL_AUDIO_DRIVER=dummy xvfb-run -a ./api_test`, as `.github/workflows/linux.yml` does.
- To build one example use its folder and name, such as `make -C build core_input_keys`. Examples run until their window is closed, so do not start them directly. See below.
- After adding or removing a source file or an example, run premake again.

## Look at the result

A program that compiles can still draw the wrong thing. After you change or add an example, run it and look at the picture:
```
python tools/run_example.py core_input_keys --frames 90 --screenshot moved.png --input "10 down Right; 60 up Right; 89 shot before_end.png"
```
- It needs the example to be built, and shows no window. Without `--screenshot` the picture is in `build/captures`.
- `--input` plays keys, mouse and typed text, and takes more screenshots. `examples/capture.h` lists the commands.
- Every frame is 1/60 of a second for the program, so a run can be repeated. A few pixels can still differ in 3D.
- After a change to the library, `--all` runs every example that is built and reports the ones that fail. It takes about a minute, and does not know if a picture is right.
- In your own game, include `examples/capture.h` as it says at its top, and give the path of the program instead of a name.
- Without a screen, put `xvfb-run -a` in front.

## Design rules

- All drawing goes through SDL_GPU. No SDL_Renderer, no OpenGL.
- Functions begin with `rl`, types and constants with `RL...`. Do not rename things to match raylib, or to avoid conflicts with it.
- **The core reads no files.** Loaders are single headers called `reylib_io_*.h` that fill in structures of the core. Use `reylib_io_image.h` as the pattern, allocate with `rlMemAlloc` and open files with `rlIoOpenFile`.
- The function with all options comes first. A `Simple` version for beginners can be added to it.
- Small structures are passed by value, large ones as `const T*` with a thin C++ overload that takes `const T&`.
- Structures have no C++ constructors, because MSVC would then return them differently than C does.
- Gamepads, audio and text input are off until the program turns them on.
- Failure is a `NULL` member or `false`, never a crash. Functions are safe to call with something that failed to load.

## Style

- Follow the code around it: 4 spaces, braces on their own line, `RL_API` in front of public functions, members with a capital letter.
- Comments are short and plain English, and say what someone has to know to use it: units, ranges, who frees it, what happens on failure.
- It has to compile as C17 and its headers also as C++, with MSVC, GCC and Clang. Avoid compiler extensions.

## When you change something

- **A public header or an example:** run `python tools/make_api_index.py`. CI fails if `docs/API.md` or `docs/api.json` is out of date. Never edit these two by hand.
- **A new or renamed function:** add a check to `tests/api_test.cpp`, and update the README, `docs/RAYLIB_TO_REYLIB.md` and the checklist in `PARITY_REPORT.md` where they mention it.
- **A new example:** put one `.c` file into a folder of `examples`. It should show one thing, need no files, and say in the window what the keys do.
- **A built-in shader in `src/shaders`:** run `python tools/compile_shaders.py path/to/dxc`. `reylib_2d.hlsl` and `reylib_2d.metal` have to do the same.
- **A shader of an example or test:** run `python tools/make_shader.py name.hlsl name.h`.
- Say what you could not build or test, for example the other systems.
