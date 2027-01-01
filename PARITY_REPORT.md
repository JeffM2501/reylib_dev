# reylib review and raylib parity report

First reviewed 2026-12-30 at commit `c831297`, against raylib **6.2** (`raylib.h`, 619 functions; `raymath.h`, 146 functions). Updated the same day after the move to SDL_GPU, the build and API fixes, the move of file loading out of the core, the maths header, mouse input, the 2D camera, 2D shapes, collision, fonts, text, antialiasing, render targets, blend modes, scissor and audio, and on 2026-12-31 after text input, the clipboard, gamepads, window control, colours, texture options, nine-patches, screenshots, the frame rate limit, the 3D camera, 3D shapes, ray collision, billboards, meshes, materials, light, models, animations and custom shaders.

## Summary

- **Build:** premake generates everything from a fresh copy, including the SDL download.
- **API:** the bugs found in the review are fixed, and the headers work from C and C++.
- **Parity:** 376 of 619 raylib functions have a working equivalent, and 243 are missing.
- **Renderer:** entirely SDL_GPU, for 2D and 3D, with custom shaders.
- **Prefix:** `rl` stays. reylib replaces raylib and will never be linked with it.

## 1. Build system

`premake5.lua` builds the library, 182 examples and the tests. On Windows it downloads the official SDL 3.4.22 package, checks its SHA-256 and copies `SDL3.dll` to the folder of the programs.

| Target | Status |
|---|---|
| MSVC x64, Debug and Release | Builds, API test passes |
| MSVC Win32, Debug | Builds, API test passes |
| MSVC x64 with `--shared` | Builds, API test passes |
| MinGW x64, Debug | Builds, API test passes on D3D12 and Vulkan |
| MSVC ARM64 | Configured, not built: the ARM64 tools were not installed |
| macOS 15 on Apple Silicon, Debug | Builds, API test passes with Metal, on a virtual Mac of GitHub |
| Ubuntu 24.04 x64, Debug, Release, shared, GCC and Clang | Builds without warnings, API test passes with Vulkan on X11, with Mesa's software driver |
| Ubuntu 24.04 x64, Wayland | Draws the same picture. 6 window and clipboard checks fail without a real desktop, because Wayland does not support them or the test computer has no keyboard |

GitHub Actions runs the macOS and Linux (X11, Debug) builds and their tests after every push, see `.github/workflows`. Still open: the same for Windows.

## 2. API

### Fixed

- **C++:** `reylib.h` could not be included. The shared structures no longer have constructors, because MSVC then returns them differently from C and C++ callers read garbage. The test checks this at compile time.
- **Images:** `rlNewImage` images crashed when destroyed, loaded ones leaked, a failed load returned the previous image, colours were wrong without alpha, and gray + alpha files did not load.
- **Drawing:** transparency, source rectangles and negative scale work.
- **Keyboard:** the event list, logical key release and key conversion were stubs or empty. `RLKey_MOD_*` is now an enum, and `RLKey_MOD_CTRL` and similar match either side as documented.
- **Startup:** `rlInitApp` returns false on failure, applies its flags (`RLWF_*`) and no longer overflows on long names.
- **Timing and mouse:** time has nanosecond resolution, and mouse movement adds up over a frame.

### Renamed

| Old | New |
|---|---|
| `rlClearBackgroud` | `rlClearBackground` |
| `rlDestoryImage`, `rlDestoryTexture` | `rlDestroyImage`, `rlDestroyTexture` |
| `rlIsKeyModiferDown` | `rlIsKeyModifierDown` |
| `FrameCallback` | `RLFrameCallback` |

### Different from raylib on purpose

`center` in the `AtTransform` functions only sets the point to rotate around. In raylib the origin also moves the texture. This is documented in `reylib_drawing.h`.

### Against the design rules

| Rule | Status |
|---|---|
| File IO in single-header libraries | **Met.** The core has no file code. Images load through `reylib_io_image.h`, fonts through `reylib_io_font.h`, audio through `reylib_io_audio.h`, models through `reylib_io_model.h`, shaders through `reylib_io_shader.h`. |
| Loaders fill in core structures | **Met for images, fonts and audio.** `RLImage`, `RLFont` and `RLWave` are plain data, so loaders do not need SDL. `RLTexture` has the mip count. |
| Gamepads off by default | **Met.** Only video is initialised, and `rlInitGamepads` turns gamepads on. The test checks this. |
| Pass by const reference | **Met for large structures.** Fonts and matrices use the pattern below, small structures are by value. |
| C++ operators | **Met.** `reylib_operators.h` has free functions for vectors, quaternions, matrices, rectangles and colours, so the structures stay plain. |
| Everything prefixed | **Functions and types: met.** The colour macros (`RED`, `WHITE`) and `CLITERAL` are not. |

**Const reference pattern:** keep small structs (colour, vector, rectangle) by value, which is typically as fast. For large ones (mesh, material, model, font), take `const T*` in C and add thin C++ inline overloads taking `const T&`.

## 3. Parity with raylib

| Area | Total | Done | Missing | Notes |
|---|---:|---:|---:|---|
| Window and cursor | 55 | 52 | 3 | Left: clipboard images, monitor size in millimetres (SDL has none) |
| Drawing modes and VR | 19 | 15 | 4 | Left: custom blending and VR |
| Shaders and screen-space | 18 | 17 | 1 | Left: the places of vertex attributes, which are fixed |
| Timing, random, misc | 20 | 10 | 10 | Left: random numbers, logging, custom frame control |
| Files, compression, automation | 60 | 0 | 60 | IO header; many could be skipped |
| Input and gestures | 47 | 31 | 16 | Left: touch, gestures, mouse offset and scale, exit key |
| Camera | 2 | 2 | 0 | |
| 2D shapes, splines, collision | 75 | 71 | 4 | Left: eased line, shapes texture |
| Images (CPU) | 88 | 84 | 4 | Left: raw files, images as code, images from the bytes of a text, sizes that are powers of two |
| Textures | 20 | 18 | 2 | Left: cubemaps, render targets with a depth texture |
| Colour | 17 | 17 | 0 | |
| Text and fonts | 59 | 20 | 39 | 26 of the missing are string helpers |
| 3D shapes, models, meshes | 73 | 62 | 11 | Left: materials with several textures, a few ready-made meshes, wireframes |
| Audio | 66 | 50 | 16 | Left: saving and editing waves, effects, pushed streams |
| **Total** | **619** | **449** | **170** | |

`raymath` is separate from these counts. `reylib_math.h` covers 132 of its 146 functions. The other 14 are left out on purpose: the zero, one and identity functions are constants, `RLMatrix` is already a float array and `&v.X` works for a vector, and four quaternion functions that do not produce rotations have no equivalent (`QuaternionAddValue`, `QuaternionSubtractValue`, `QuaternionDivide`, `QuaternionTransform`).

It differs from `raymath` in three ways. `rlMatrixMultiply(a, b)` applies `b` first, projections map depth to 0 to 1 as SDL_GPU needs, and `rlMatrixRotateXYZ` rotates around X first (`raymath` calls that `MatrixRotateZYX`).

**Missing types:** none besides the ones for VR and automation. Also missing: the enum for log levels.

### The renderer

`src/reylib_gpu.c` owns the SDL_GPU device and one batch, which holds 2D and 3D. Drawing calls record triangles, neighbouring draws with the same texture, blend mode and scissor are merged, and `rlEndFrame` uploads and draws them all. New 2D shapes only need to produce triangles for `rlGpuDrawTriangles`.

- **Drawing to images** uses the same functions as drawing to the window, so there are no `ImageDraw` versions of them. Splines, rounded rectangles, cameras, blend modes and scissors work too. The pictures match those of the GPU without antialiasing, except for single pixels.
- **Backends:** D3D12 and Vulkan passed the same 174 pixel checks, 29 of which compare a shape with its formula. Metal passes the API test, which also compares many pictures.
- **Antialiasing:** edges are smoothed with 4x multisampling where the GPU supports it, unless the app starts with `RLWF_NO_ANTIALIASING`. It does not smooth the inside of textures.
- **Render targets:** the frame is a list of passes in the order they were recorded, so targets can be switched and reused at any point. Nothing has to be flipped. Unlike in raylib they can be multisampled, with a sample count for each target (`rlCreateRenderTargetMultisampled`).
- **Alpha** is premultiplied inside the renderer: textures when they are created, vertex colours in the shader. New texture code must do the same. Custom shaders do not have to, `reylib_shader.hlsl` does it for them.
- **Vsync** is on unless the app starts with `RLWF_NO_VSYNC`. `rlSetWindowFlags` can change it later.
- **Shaders** are precompiled into `src/shaders/reylib_shaders_2d.h`. After editing one, run `tools/compile_shaders.py`.
- **Reading back:** a screenshot draws what was recorded so far to a texture, and the frame goes on from that texture. `rlUpdateTexture` does the same if the texture was already drawn in this frame, so every draw shows the pixels it had at that moment.
- **Hidden windows:** Windows slows an app down to 64 frames per second when its window is hidden and its opacity was changed. That is not the frame rate limit of reylib.

### Custom shaders

- **Compiled before the program runs:** SDL_GPU takes compiled shaders, so raylib's GLSL files can not be used. They are written in HLSL, and `tools/make_shader.py` turns one into a C header or a `.rlshader` file. Programs do not need the tool or the compiler.
- **One function:** `PixelMain` says what the color of a pixel is, and `VertexMain` can move vertices. `reylib_shader.hlsl` takes care of shapes, text, meshes, bones and light, so the same shader works for all of them. In raylib a shader has to do that itself.
- **Values are set by name**, without looking up their place first. The tool puts the names in the compiled shader. Every draw keeps the values it was recorded with.
- **Checked** by drawing one of everything with a shader that changes nothing. On D3D12 and Vulkan the picture is the same, except for differences of 1 of 255. About 99,000 damaged files were loaded under AddressSanitizer without an error.
- **Metal:** SPIRV-Cross translates the shaders, and the tool numbers the buffers the way SDL wants them. On a virtual Mac, a shader that changes nothing gives exactly the same picture, and the shader example looks the same as on Windows except for 138 of 700,000 pixels.
- **Limits:** 4096 bytes of values and 7 textures for each shader, and textures only in `PixelMain`. Materials have no shader of their own, use `rlBeginShader` around the mesh.

### 3D

- **Camera:** `rlBeginCamera3D` gives the batch a view matrix. All drawing functions work inside of it, 2D ones on the plane where Z is 0.
- **Depth:** a depth texture is only created when 3D is used, for the window and for each render target. It is kept for the whole frame, also across render targets and screenshots, and cleared with `rlClearBackground` or `rlClearDepth`.
- **Transparent things** also write their depth, the same as in raylib, so they have to be drawn last and from far to near.
- **Shapes** are sent as triangles every frame, which suits a few hundred of them. For more, use meshes.
- **Meshes** stay in GPU memory, one buffer for vertices and one for indices. The data (`RLMeshData`) and the mesh (`RLMesh`) are separate like `RLImage` and `RLTexture`, so the CPU copy can be freed. In raylib one structure holds both.
- **Instances:** drawing a mesh only records its transform and color. The same mesh with the same texture several times in a row is one draw call, also with `rlDrawMesh`. On the test computer 1000 spheres took 2.8 ms per frame as shapes, and 10000 took 2.1 ms as meshes.
- **Materials** have one texture, a color, a shininess and a light of their own. `SetMaterialTexture` stays open until models need the other kinds of textures, such as normal maps.
- **Lines** are thin rectangles that face the camera, so they can have any thickness. They are moved a little towards the camera, so that outlines and grids do not flicker on a surface.
- **Empty pixels** of textures and text do not count as drawn in 3D, so billboards do not hide what is behind their transparent parts. Solid shapes skip this check. raylib needs a custom shader for it.
- **Ray collision** hits triangles from both sides, and the normal always points to where the ray comes from. In raylib it depends on the order of the corners.
- **Models** are a list of parts, each with a mesh, a material and a place. `reylib_io_model.h` fills them in from glTF (with cgltf) and OBJ. Transparent parts are put last.
- **Models were compared with Blender:** a scene exported from Blender 5.3 as glTF, GLB and OBJ has every corner where Blender has it, also for mirrored objects and a bent character. About 145,000 damaged files were loaded under AddressSanitizer without an error.
- **Animations** bend the meshes on the GPU. All bones of a frame are in one storage buffer, so a crowd in different poses is one draw call for each part. raylib needs one for every character.
- **Animations were compared with Blender:** with every frame sampled, all corners at 6 moments are within 0.000003 units of where Blender has them. What the GPU draws is the same as when the CPU bends the mesh, except for up to 3 pixels at edges.
- **Threads:** assets can be loaded in any thread, and threads can collect meshes and models in an `RLMeshList` that the main thread draws. raylib can only load data in threads, not textures and meshes. On the test computer, moving and recording 3000 characters took 2.9 ms in the main thread, and 1.1 ms with 8 threads. The test compares the pictures with and without lists, and loads in 4 threads while it draws.
- **Limits of animations:** 4 bones for each vertex, and no animations that change the shape of a mesh without bones. Smooth keys that Blender exports without sampling follow the glTF curve, which is not quite the one in Blender.
- **Not read from glTF:** cameras, lights, normal maps and other extra textures, and files with Draco or Meshopt compression.
- **Limits in the camera:** the near and far plane belong to `RLCamera3D`, raylib has them as a global setting.
- **Light** is built in: suns, lamps and spots, calculated for every pixel, up to 16 for each mesh. raylib only has it as an example with a custom shader, so it does not count as a function here. Shapes have no normals and keep plain colors. There are no shadows.
- **Light is checked** against a separate calculation on the CPU, on stretched, turned and mirrored balls with both kinds of cameras. The largest difference is 1 of 255.
- **Checked with rays:** the test follows a ray through every pixel of eight views, and compares what it meets with what was drawn.

### Audio

`src/reylib_audio.c` gives every playing sound and music its own SDL audio stream. SDL's audio thread asks for samples when it needs them, and SDL resamples and mixes. It is off until `rlInitAudio`.

- **Voices:** playing a sound returns a handle to that playback, so there are no sound aliases. Up to 64 play at once.
- **Music** is decoded on the audio thread, so there is no `UpdateMusicStream`. Files are kept in memory, the audio thread never waits for the disk.
- **Sources:** `RLAudioSource` is the only link between the core and the decoders. Synthesizers can use it too.

### Window control

- **Flags:** `rlSetWindowFlags` changes the same `RLWF_` flags that start the app, while it runs. Antialiasing and high DPI are the exceptions.
- **Changes apply right away,** so `rlGetWindowSize` is correct on the next line. The resized and moved flags follow with the next frame.
- **Fullscreen** never changes the resolution of the monitor. A render target gives a fixed game resolution instead.
- **Tested with one monitor** at 100% scale on Windows. Several monitors and high DPI have not been tried.

### Text input and gamepads

- **Text** is off until `rlStartTextInput`, because it can open an on-screen keyboard. `rlEditText` is a simple text field, `rlGetTextInput` gives the typed text itself. There is no equivalent yet of a text field with a movable cursor.
- **Gamepads** are off until `rlInitGamepads`, which can take about a quarter of a second. Up to 8 can be used, connected at any time. Buttons are named after their place.
- **Only tested with simulated gamepads** and simulated typing, not with a real gamepad or an input method.
- **Other joysticks**, such as wheels and flight sticks, only work with a mapping from `rlAddGamepadMappings`. Their own axes and buttons can not be read directly yet.

### Suggested order

1. **Foundation:** ~~fix the build and the API bugs, make `RLImage` public, move file loading out of core~~ (done).
2. **Renderer:** ~~SDL_GPU device and 2D batcher, blend modes, scissor, render targets, target FPS~~ (done).
3. **Maths and input:** ~~`raymath` equivalent, C++ operators, 2D camera, mouse~~ (done), ~~text input, opt-in gamepads, window control~~ (done).
4. **2D content:** ~~shapes, collision, fonts and text, colour, texture options~~ (done). Most 2D raylib games can be ported from here.
5. **Audio:** ~~sounds, music, WAV, MP3 and OGG loading~~ (done), then saving WAV files and effects.
6. **3D:** ~~camera, depth, shapes, ray collision, billboards, meshes and simple materials, light, models, animation, custom shaders~~ (done).
7. **Remainder:** ~~CPU image editing, splines~~ (done), gestures.

### File IO headers

Paths are UTF-8 on every system. New loaders should open files with `rlIoOpenFile` from `reylib_io_open.h`, because `fopen` on Windows can not open paths with letters from other languages.

| Header | Fills in | Candidate libraries |
|---|---|---|
| `reylib_io_file.h` | raw bytes and text | SDL_IOStream |
| `reylib_io_image.h` | `RLImage` | stb_image (done). `reylib_io_image_save.h` saves it with stb_image_write (done) |
| `reylib_io_model.h` | `RLModelData`, `RLModel` | cgltf (done), and its own OBJ reader (done) |
| `reylib_io_font.h` | `RLFont` | stb_truetype (done), BMFont parser |
| `reylib_io_audio.h` | `RLWave`, `RLSound`, `RLMusic` | dr_wav, dr_mp3, stb_vorbis (done) |
| `reylib_io_shader.h` | `RLShaderData`, `RLShader` | its own format (done) |

`reylib_io_image.h` is the pattern for the others: declarations always, code only where `REYLIB_IO_xxx_IMPLEMENTATION` is defined, and private copies of the libraries it uses. Loaders allocate through `rlMemAlloc`, so the core can free what they produce. Offer from-memory versions too.

### Examples

There are 178 examples in the same categories as those of raylib: core 38, shapes 38, textures 30, text 14, models 25, shaders 25 and audio 8. They show the same features, but the code, pictures and sounds are new. Several have another name, and a few raylib examples that are almost the same became one.

These raylib examples have no counterpart:

| Not there | Why |
| --- | --- |
| Touch gestures, VR, dropped files, automation events, custom logging, compute hash, directory files | reylib has no functions for it. `mouse_gestures` and `input_recording` show a part of it with their own code. |
| Asking before the window closes | A close request can not be cancelled |
| SDF fonts | Fonts are always loaded as pixels |
| XM and MOD music, VOX, IQM and M3D models | There is no loader. Music is WAV, MP3 and OGG, models are GLTF, GLB and OBJ. |
| Compute shaders, deferred rendering, writing the depth in a shader, lightmaps | Shaders have one color target, and vertices one texture coordinate |
| Reloading shaders while the program runs | Shaders are compiled before, with `tools/make_shader.py` |
| Examples for rlgl, raygui and other libraries | They are not about raylib itself |

### Reasonable to leave out

- VR simulator, input automation recording, and export-as-C-code functions.
- Most string helpers, hashing, Base64 and compression.
- Pairs such as `DrawCircle`/`DrawCircleV` that differ only in taking x, y or a vector. C++ overloads can cover these.

## Appendix: function checklist

### Window-related (46 done, 3 missing)

- [x] `InitWindow` -> `rlInitApp / rlInitAppSimple`
- [x] `CloseWindow` -> `rlShutdown`
- [x] `WindowShouldClose` -> `rlWantExit`
- [x] `IsWindowReady` -> `rlIsWindowReady`
- [x] `IsWindowFullscreen` -> `rlIsWindowFullscreen`
- [x] `IsWindowHidden` -> `rlIsWindowHidden`
- [x] `IsWindowMinimized` -> `rlIsWindowMinimized`
- [x] `IsWindowMaximized` -> `rlIsWindowMaximized`
- [x] `IsWindowFocused` -> `rlIsWindowFocused`
- [x] `IsWindowResized` -> `rlWasWindowResized`
- [x] `IsWindowState` -> `rlGetWindowFlags`
- [x] `SetWindowState` -> `rlSetWindowFlags`
- [x] `ClearWindowState` -> `rlSetWindowFlags`
- [x] `ToggleFullscreen` -> `rlToggleFullscreen (keeps the resolution of the desktop on purpose)`
- [x] `ToggleBorderlessWindowed` -> `rlToggleFullscreen`
- [x] `MaximizeWindow` -> `rlMaximizeWindow`
- [x] `MinimizeWindow` -> `rlMinimizeWindow`
- [x] `RestoreWindow` -> `rlRestoreWindow`
- [x] `SetWindowIcon` -> `rlSetWindowIcon`
- [x] `SetWindowIcons` -> `rlSetWindowIcons`
- [x] `SetWindowTitle` -> `rlSetWindowTitle`
- [x] `SetWindowPosition` -> `rlSetWindowPosition`
- [x] `SetWindowMonitor` -> `rlSetWindowMonitor`
- [x] `SetWindowMinSize` -> `rlSetWindowSizeLimits`
- [x] `SetWindowMaxSize` -> `rlSetWindowSizeLimits`
- [x] `SetWindowSize` -> `rlSetWindowSize`
- [x] `SetWindowOpacity` -> `rlSetWindowOpacity`
- [x] `SetWindowFocused` -> `rlFocusWindow`
- [x] `GetWindowHandle` -> `rlGetWindowHandle (the SDL_Window)`
- [x] `GetScreenWidth` -> `rlGetWindowSize`
- [x] `GetScreenHeight` -> `rlGetWindowSize`
- [x] `GetRenderWidth` -> `rlGetWindowPixelSize`
- [x] `GetRenderHeight` -> `rlGetWindowPixelSize`
- [x] `GetMonitorCount` -> `rlGetMonitorCount`
- [x] `GetCurrentMonitor` -> `rlGetWindowMonitor`
- [x] `GetMonitorPosition` -> `rlGetMonitor`
- [x] `GetMonitorWidth` -> `rlGetMonitor`
- [x] `GetMonitorHeight` -> `rlGetMonitor`
- [x] `GetMonitorRefreshRate` -> `rlGetMonitor`
- [x] `GetWindowPosition` -> `rlGetWindowPosition`
- [x] `GetWindowScaleDPI` -> `rlGetWindowScale`
- [x] `GetMonitorName` -> `rlGetMonitor`
- [x] `SetClipboardText` -> `rlSetClipboardText`
- [x] `GetClipboardText` -> `rlGetClipboardText`
- [x] `EnableEventWaiting` -> `rlSetEventWaiting`
- [x] `DisableEventWaiting` -> `rlSetEventWaiting`
- [ ] Missing: `GetMonitorPhysicalWidth`, `GetMonitorPhysicalHeight`, `GetClipboardImage`

### Cursor-related (6 done, 0 missing)

- [x] `ShowCursor` -> `rlShowCursor`
- [x] `HideCursor` -> `rlHideCursor`
- [x] `IsCursorHidden` -> `rlIsCursorHidden`
- [x] `EnableCursor` -> `rlUnlockCursor`
- [x] `DisableCursor` -> `rlLockCursor`
- [x] `IsCursorOnScreen` -> `rlIsCursorInWindow`

### Drawing-related (15 done, 2 missing)

- [x] `ClearBackground` -> `rlClearBackground`
- [x] `BeginDrawing` -> `rlBeginFrame`
- [x] `EndDrawing` -> `rlEndFrame`
- [x] `BeginMode2D` -> `rlBeginCamera2D`
- [x] `EndMode2D` -> `rlEndCamera2D`
- [x] `BeginMode3D` -> `rlBeginCamera3D`
- [x] `EndMode3D` -> `rlEndCamera3D`
- [x] `BeginTextureMode` -> `rlBeginRenderTarget`
- [x] `EndTextureMode` -> `rlEndRenderTarget`
- [x] `BeginShaderMode` -> `rlBeginShader`
- [x] `EndShaderMode` -> `rlEndShader`
- [x] `BeginBlendMode` -> `rlBeginBlendMode`
- [x] `EndBlendMode` -> `rlEndBlendMode`
- [x] `BeginScissorMode` -> `rlBeginScissor`
- [x] `EndScissorMode` -> `rlEndScissor`
- [ ] Missing: `BeginVrStereoMode`, `EndVrStereoMode`

### VR stereo config (0 done, 2 missing)

- [ ] Missing: `LoadVrStereoConfig`, `UnloadVrStereoConfig`

### Shader management (9 done, 1 missing)

- [x] `LoadShader` -> `rlLoadShader (reylib_io_shader.h)`
- [x] `LoadShaderFromMemory` -> `rlLoadShaderFromData`
- [x] `IsShaderValid` -> `RLShader.Shader`
- [x] `GetShaderLocation` -> `not needed, values are set by their name`
- [x] `SetShaderValue` -> `rlSetShaderFloat, rlSetShaderVector3F and others`
- [x] `SetShaderValueV` -> `rlSetShaderValues`
- [x] `SetShaderValueMatrix` -> `rlSetShaderMatrix`
- [x] `SetShaderValueTexture` -> `rlSetShaderTexture`
- [x] `UnloadShader` -> `rlDestroyShader`
- [ ] Missing: `GetShaderLocationAttrib`

### Screen-space-related (8 done, 0 missing)

- [x] `GetScreenToWorldRay` -> `rlGetScreenToWorldRay`
- [x] `GetScreenToWorldRayEx` -> `rlGetViewToWorldRay`
- [x] `GetWorldToScreen` -> `rlGetWorldToScreen3D`
- [x] `GetWorldToScreenEx` -> `rlGetWorldToView3D`
- [x] `GetWorldToScreen2D` -> `rlGetWorldToScreen2D`
- [x] `GetScreenToWorld2D` -> `rlGetScreenToWorld2D`
- [x] `GetCameraMatrix` -> `rlGetCameraViewMatrix3D`
- [x] `GetCameraMatrix2D` -> `rlGetCameraMatrix2D`

### Timing-related (4 done, 0 missing)

- [x] `SetTargetFPS` -> `rlSetTargetFPS`
- [x] `GetFrameTime` -> `rlGetFrameTime`
- [x] `GetTime` -> `rlGetTime`
- [x] `GetFPS` -> `rlGetFPS`

### Custom frame control (1 done, 2 missing)

- [x] `WaitTime` -> `rlWaitTime`
- [ ] Missing: `SwapScreenBuffer`, `PollInputEvents`

### Random values generation (0 done, 4 missing)

- [ ] Missing: `SetRandomSeed`, `GetRandomValue`, `LoadRandomSequence`, `UnloadRandomSequence`

### Misc. (5 done, 4 missing)

- [x] `TakeScreenshot` -> `rlTakeScreenshot with rlSaveImage`
- [x] `SetConfigFlags` -> `the flags parameter of rlInitApp`
- [x] `MemAlloc` -> `rlMemAlloc`
- [x] `MemRealloc` -> `rlMemRealloc`
- [x] `MemFree` -> `rlMemFree`
- [ ] Missing: `OpenURL`, `SetTraceLogLevel`, `TraceLog`, `SetTraceLogCallback`

### File system management (0 done, 60 missing)

- [ ] Missing: `LoadFileData`, `UnloadFileData`, `SaveFileData`, `ExportDataAsCode`, `LoadFileText`, `UnloadFileText`, `SaveFileText`, `SetLoadFileDataCallback`, `SetSaveFileDataCallback`, `SetLoadFileTextCallback`, `SetSaveFileTextCallback`, `FileRename`, `FileRemove`, `FileCopy`, `FileMove`, `FileTextReplace`, `FileTextFindIndex`, `FileExists`, `DirectoryExists`, `IsFileExtension`, `IsFileHidden`, `GetFileLength`, `GetFileModTime`, `GetFileExtension`, `GetFileName`, `GetFileNameWithoutExt`, `GetDirectoryPath`, `GetPrevDirectoryPath`, `GetWorkingDirectory`, `GetApplicationDirectory`, `MakeDirectory`, `ChangeDirectory`, `IsPathFile`, `IsPathDirectory`, `IsPathAbsolute`, `IsFileNameValid`, `LoadDirectoryFiles`, `LoadDirectoryFilesEx`, `UnloadDirectoryFiles`, `IsFileDropped`, `LoadDroppedFiles`, `UnloadDroppedFiles`, `GetDirectoryFileCount`, `GetDirectoryFileCountEx`, `CompressData`, `DecompressData`, `EncodeDataBase64`, `DecodeDataBase64`, `ComputeCRC32`, `ComputeMD5`, `ComputeSHA1`, `ComputeSHA256`, `LoadAutomationEventList`, `UnloadAutomationEventList`, `ExportAutomationEventList`, `SetAutomationEventList`, `SetAutomationEventBaseFrame`, `StartAutomationEventRecording`, `StopAutomationEventRecording`, `PlayAutomationEvent`

### Input: keyboard (8 done, 1 missing)

- [x] `IsKeyPressed` -> `rlIsPhysicalKeyPressed / rlIsLogicalKeyPressed`
- [x] `IsKeyPressedRepeat` -> `rlIsPhysicalKeyRepeated / rlIsLogicalKeyRepeated`
- [x] `IsKeyDown` -> `rlIsPhysicalKeyDown / rlIsLogicalKeyDown`
- [x] `IsKeyReleased` -> `rlIsPhysicalKeyReleased / rlIsLogicalKeyReleased`
- [x] `IsKeyUp` -> `rlIsPhysicalKeyUp / rlIsLogicalKeyUp`
- [x] `GetKeyPressed` -> `rlGetKeyDownEventListItem`
- [x] `GetCharPressed` -> `rlGetTextInput with rlGetNextCodepoint, or rlEditText`
- [x] `GetKeyName` -> `rlGetKeyName`
- [ ] Missing: `SetExitKey`

### Input: gamepads (11 done, 0 missing)

- [x] `IsGamepadAvailable` -> `rlIsGamepadAvailable`
- [x] `GetGamepadName` -> `rlGetGamepadName`
- [x] `IsGamepadButtonPressed` -> `rlIsGamepadButtonPressed`
- [x] `IsGamepadButtonDown` -> `rlIsGamepadButtonDown`
- [x] `IsGamepadButtonReleased` -> `rlIsGamepadButtonReleased`
- [x] `IsGamepadButtonUp` -> `rlIsGamepadButtonUp`
- [x] `GetGamepadButtonPressed` -> `rlGetGamepadButtonPressed`
- [x] `GetGamepadAxisCount` -> `RLGA_MAX, always 6`
- [x] `GetGamepadAxisMovement` -> `rlGetGamepadAxis / rlGetGamepadStick`
- [x] `SetGamepadMappings` -> `rlAddGamepadMappings`
- [x] `SetGamepadVibration` -> `rlSetGamepadVibration`

### Input: mouse (12 done, 2 missing)

- [x] `IsMouseButtonPressed` -> `rlIsMouseButtonPressed`
- [x] `IsMouseButtonDown` -> `rlIsMouseButtonDown`
- [x] `IsMouseButtonReleased` -> `rlIsMouseButtonReleased`
- [x] `IsMouseButtonUp` -> `rlIsMouseButtonUp`
- [x] `GetMouseX` -> `rlGetMousePosition`
- [x] `GetMouseY` -> `rlGetMousePosition`
- [x] `GetMousePosition` -> `rlGetMousePosition`
- [x] `GetMouseDelta` -> `rlGetMouseDelta`
- [x] `SetMousePosition` -> `rlSetMousePosition`
- [x] `GetMouseWheelMove` -> `rlGetMouseWheelMove`
- [x] `GetMouseWheelMoveV` -> `rlGetMouseWheelMove`
- [x] `SetMouseCursor` -> `rlSetMouseCursor`
- [ ] Missing: `SetMouseOffset`, `SetMouseScale`

### Input: touch (0 done, 5 missing)

- [ ] Missing: `GetTouchX`, `GetTouchY`, `GetTouchPosition`, `GetTouchPointId`, `GetTouchPointCount`

### Gestures and Touch Handling (0 done, 8 missing)

- [ ] Missing: `SetGesturesEnabled`, `IsGestureDetected`, `GetGestureDetected`, `GetGestureHoldDuration`, `GetGestureDragVector`, `GetGestureDragAngle`, `GetGesturePinchVector`, `GetGesturePinchAngle`

### Camera System (2 done, 0 missing)

- [x] `UpdateCamera` -> `rlMoveCamera3D, rlTurnCamera3D and rlOrbitCamera3D`
- [x] `UpdateCameraPro` -> `rlMoveCamera3D and rlTurnCamera3D`

### Basic Shapes Drawing (0 done, 3 missing)

- [ ] Missing: `SetShapesTexture`, `GetShapesTexture`, `GetShapesTextureRectangle`

### Basic shapes drawing (45 done, 1 missing)

- [x] `DrawPixel` -> `rlDrawPixel`
- [x] `DrawPixelV` -> `rlDrawPixel`
- [x] `DrawLine` -> `rlDrawLine`
- [x] `DrawLineV` -> `rlDrawLine`
- [x] `DrawLineEx` -> `rlDrawLine`
- [x] `DrawLineStrip` -> `rlDrawLineStrip`
- [x] `DrawLineDashed` -> `rlDrawLineDashed`
- [x] `DrawTriangle` -> `rlDrawTriangle`
- [x] `DrawTriangleGradient` -> `rlDrawTriangleGradient`
- [x] `DrawTriangleLines` -> `rlDrawTriangleOutline`
- [x] `DrawTriangleLinesEx` -> `rlDrawTriangleOutline`
- [x] `DrawTriangleFan` -> `rlDrawTriangleFan`
- [x] `DrawTriangleStrip` -> `rlDrawTriangleStrip`
- [x] `DrawRectangle` -> `rlDrawRectangle`
- [x] `DrawRectangleV` -> `rlDrawRectangle`
- [x] `DrawRectangleRec` -> `rlDrawRectangle`
- [x] `DrawRectanglePro` -> `rlDrawRectangleRotated (pivot differs on purpose)`
- [x] `DrawRectangleGradientV` -> `rlDrawRectangleGradient`
- [x] `DrawRectangleGradientH` -> `rlDrawRectangleGradient`
- [x] `DrawRectangleGradientEx` -> `rlDrawRectangleGradient`
- [x] `DrawRectangleLines` -> `rlDrawRectangleOutline`
- [x] `DrawRectangleLinesEx` -> `rlDrawRectangleOutline`
- [x] `DrawRectangleRounded` -> `rlDrawRectangleRounded`
- [x] `DrawRectangleRoundedLines` -> `rlDrawRectangleRoundedOutline`
- [x] `DrawRectangleRoundedLinesEx` -> `rlDrawRectangleRoundedOutline`
- [x] `DrawPoly` -> `rlDrawPolygon`
- [x] `DrawPolyLines` -> `rlDrawPolygonOutline`
- [x] `DrawPolyLinesEx` -> `rlDrawPolygonOutline`
- [x] `DrawCircle` -> `rlDrawCircle`
- [x] `DrawCircleV` -> `rlDrawCircle`
- [x] `DrawCircleGradient` -> `rlDrawCircleGradient`
- [x] `DrawCircleSector` -> `rlDrawCircleSector`
- [x] `DrawCircleSectorLines` -> `rlDrawCircleSectorOutline`
- [x] `DrawCircleSectorLinesEx` -> `rlDrawCircleSectorOutline`
- [x] `DrawCircleLines` -> `rlDrawCircleOutline`
- [x] `DrawCircleLinesV` -> `rlDrawCircleOutline`
- [x] `DrawCircleLinesEx` -> `rlDrawCircleOutline`
- [x] `DrawEllipse` -> `rlDrawEllipse`
- [x] `DrawEllipseV` -> `rlDrawEllipse`
- [x] `DrawEllipseLines` -> `rlDrawEllipseOutline`
- [x] `DrawEllipseLinesV` -> `rlDrawEllipseOutline`
- [x] `DrawEllipseLinesEx` -> `rlDrawEllipseOutline`
- [x] `DrawRing` -> `rlDrawRing`
- [x] `DrawRingLines` -> `rlDrawRingOutline`
- [x] `DrawRingLinesEx` -> `rlDrawRingOutline`
- [ ] Missing: `DrawLineBezier`

### Splines drawing (10 done, 0 missing)

- [x] `DrawSplineLinear` -> `rlDrawLineStrip`
- [x] `DrawSplineBasis` -> `rlDrawSplineBasis`
- [x] `DrawSplineCatmullRom` -> `rlDrawSplineCatmullRom`
- [x] `DrawSplineBezierQuadratic` -> `rlDrawSplineBezierQuadratic`
- [x] `DrawSplineBezierCubic` -> `rlDrawSplineBezierCubic`
- [x] `DrawSplineSegmentLinear` -> `rlDrawLineStrip`
- [x] `DrawSplineSegmentBasis` -> `rlDrawSplineBasis`
- [x] `DrawSplineSegmentCatmullRom` -> `rlDrawSplineCatmullRom`
- [x] `DrawSplineSegmentBezierQuadratic` -> `rlDrawSplineBezierQuadratic`
- [x] `DrawSplineSegmentBezierCubic` -> `rlDrawSplineBezierCubic`

### Spline segment point evaluation (5 done, 0 missing)

- [x] `GetSplinePointLinear` -> `rlVector2FLerp`
- [x] `GetSplinePointBasis` -> `rlGetSplinePointBasis`
- [x] `GetSplinePointCatmullRom` -> `rlGetSplinePointCatmullRom`
- [x] `GetSplinePointBezierQuadratic` -> `rlGetSplinePointBezierQuadratic`
- [x] `GetSplinePointBezierCubic` -> `rlGetSplinePointBezierCubic`

### Basic shapes collision detection (11 done, 0 missing)

- [x] `CheckCollisionRecs` -> `rlCheckCollisionRectangles`
- [x] `CheckCollisionCircles` -> `rlCheckCollisionCircles`
- [x] `CheckCollisionCircleRec` -> `rlCheckCollisionCircleRectangle`
- [x] `CheckCollisionCircleLine` -> `rlCheckCollisionCircleLine`
- [x] `CheckCollisionPointRec` -> `rlCheckCollisionPointRectangle`
- [x] `CheckCollisionPointCircle` -> `rlCheckCollisionPointCircle`
- [x] `CheckCollisionPointTriangle` -> `rlCheckCollisionPointTriangle`
- [x] `CheckCollisionPointLine` -> `rlCheckCollisionPointLine`
- [x] `CheckCollisionPointPoly` -> `rlCheckCollisionPointPolygon`
- [x] `CheckCollisionLines` -> `rlCheckCollisionLines`
- [x] `GetCollisionRec` -> `rlGetCollisionRectangle`

### Image loading (10 done, 2 missing)

- [x] `LoadImage` -> `rlLoadImageFile (reylib_io_image.h)`
- [x] `LoadImageFromMemory` -> `rlLoadImageFromMemory (reylib_io_image.h)`
- [x] `LoadImageFromTexture` -> `rlLoadImageFromTexture`
- [x] `LoadImageFromScreen` -> `rlTakeScreenshot`
- [x] `IsImageValid` -> `RLImage.Pixels`
- [x] `UnloadImage` -> `rlDestroyImage`
- [x] `ExportImage` -> `rlSaveImage (reylib_io_image_save.h)`
- [x] `LoadImageAnim` -> `rlLoadImageAnimation (reylib_io_image.h)`
- [x] `LoadImageAnimFromMemory` -> `rlLoadImageAnimationFromMemory (reylib_io_image.h)`
- [x] `ExportImageToMemory` -> `rlSaveImageToMemory (reylib_io_image_save.h)`
- [ ] Missing: `LoadImageRaw`, `ExportImageAsCode`

### Image generation (8 done, 1 missing)

- [x] `GenImageColor` -> `rlNewImage`
- [x] `GenImageGradientLinear` -> `rlNewImageGradient`
- [x] `GenImageGradientRadial` -> `rlNewImageGradientRadial`
- [x] `GenImageGradientSquare` -> `rlNewImageGradientSquare`
- [x] `GenImageChecked` -> `rlNewImageChecked`
- [x] `GenImageWhiteNoise` -> `rlNewImageWhiteNoise`
- [x] `GenImagePerlinNoise` -> `rlNewImagePerlinNoise`
- [x] `GenImageCellular` -> `rlNewImageCellular`
- [ ] Missing: `GenImageText`

### Image manipulation (35 done, 1 missing)

- [x] `GetImageColor` -> `rlGetImagePixel`
- [x] `ImageCopy` -> `rlCopyImage`
- [x] `ImageFromImage` -> `rlCopyImageArea`
- [x] `ImageFromChannel` -> `rlCopyImageChannel`
- [x] `ImageText` -> `rlNewImageText`
- [x] `ImageTextEx` -> `rlNewImageText`
- [x] `ImageFormat` -> `rlConvertImage`
- [x] `ImageCrop` -> `rlCropImage`
- [x] `ImageAlphaCrop` -> `rlCropImageBorder`
- [x] `ImageAlphaClear` -> `rlReplaceImageTransparency`
- [x] `ImageAlphaMask` -> `rlMaskImage`
- [x] `ImageAlphaPremultiply` -> `rlPremultiplyImage`
- [x] `ImageBlurGaussian` -> `rlBlurImage`
- [x] `ImageKernelConvolution` -> `rlFilterImage`
- [x] `ImageResize` -> `rlResizeImage`
- [x] `ImageResizeNN` -> `rlResizeImageNearest`
- [x] `ImageResizeCanvas` -> `rlResizeImageCanvas`
- [x] `ImageMipmaps` -> `rlLoadTextureFromImageWithMipmaps`
- [x] `ImageDither` -> `rlDitherImage`
- [x] `ImageFlipVertical` -> `rlFlipImageVertical`
- [x] `ImageFlipHorizontal` -> `rlFlipImageHorizontal`
- [x] `ImageRotate` -> `rlRotateImage`
- [x] `ImageRotateCW` -> `rlRotateImageRight`
- [x] `ImageRotateCCW` -> `rlRotateImageLeft`
- [x] `ImageColorTint` -> `rlTintImage`
- [x] `ImageColorInvert` -> `rlInvertImage`
- [x] `ImageColorGrayscale` -> `rlConvertImage with RLPF_GRAY8`
- [x] `ImageColorContrast` -> `rlContrastImage`
- [x] `ImageColorBrightness` -> `rlBrightenImage`
- [x] `ImageColorReplace` -> `rlReplaceImageColor`
- [x] `LoadImageColors` -> `rlConvertImage with RLPF_RGBA8, then RLImage.Pixels`
- [x] `LoadImagePalette` -> `rlGetImagePalette`
- [x] `UnloadImageColors` -> `rlDestroyImage`
- [x] `UnloadImagePalette` -> `not needed, rlGetImagePalette fills an array of the program`
- [x] `GetImageAlphaBorder` -> `rlGetImageVisibleArea`
- [ ] Missing: `ImageToPOT`

### Image drawing (CPU) (31 done, 0 missing)

- [x] `ImageDrawPixel` -> `rlSetImagePixel`
- [x] `ImageDrawPixelV` -> `rlSetImagePixel`
All of these are the normal drawing functions between `rlBeginImage` and `rlEndImage`, images with `rlMakeImageTexture`:

- [x] `ImageClearBackground`, `ImageDrawLine`, `ImageDrawLineV`, `ImageDrawLineEx`, `ImageDrawLineStrip`, `ImageDrawTriangle`, `ImageDrawTriangleGradient`, `ImageDrawTriangleLines`, `ImageDrawTriangleFan`, `ImageDrawTriangleStrip`, `ImageDrawRectangle`, `ImageDrawRectangleV`, `ImageDrawRectangleRec`, `ImageDrawRectanglePro`, `ImageDrawRectangleLines`, `ImageDrawRectangleLinesEx`, `ImageDrawRectangleGradientEx`, `ImageDrawCircle`, `ImageDrawCircleV`, `ImageDrawCircleLines`, `ImageDrawCircleLinesV`, `ImageDrawCircleGradient`, `ImageDrawImage`, `ImageDrawImageEx`, `ImageDrawImageRec`, `ImageDrawImagePro`, `ImageDrawText`, `ImageDrawTextEx`, `ImageDrawTextPro`

### Texture loading (9 done, 2 missing)

- [x] `LoadTexture` -> `rlLoadTexture (reylib_io_image.h)`
- [x] `LoadTextureFromImage` -> `rlLoadTextureFromImage`
- [x] `LoadRenderTexture` -> `rlCreateRenderTarget`
- [x] `IsTextureValid` -> `RLTexture.Texture`
- [x] `UnloadTexture` -> `rlDestroyTexture`
- [x] `IsRenderTextureValid` -> `RLRenderTarget.Target`
- [x] `UnloadRenderTexture` -> `rlDestroyRenderTarget`
- [x] `UpdateTexture` -> `rlUpdateTexture`
- [x] `UpdateTextureRec` -> `rlUpdateTextureArea`
- [ ] Missing: `LoadTextureCubemap`, `LoadRenderTextureEx`

### Texture configuration (3 done, 0 missing)

- [x] `GenTextureMipmaps` -> `rlLoadTextureFromImageWithMipmaps`
- [x] `SetTextureFilter` -> `RLTexture.Filter`
- [x] `SetTextureWrap` -> `RLTexture.Wrap`

### Texture drawing (6 done, 0 missing)

- [x] `DrawTexture` -> `rlDrawTextureAtPosition`
- [x] `DrawTextureV` -> `rlDrawTextureAtPosition`
- [x] `DrawTextureEx` -> `rlDrawTextureAtTransform (pivot differs on purpose)`
- [x] `DrawTextureRec` -> `rlDrawTextureRectAtPosition`
- [x] `DrawTexturePro` -> `rlDrawTextureRectAtTransform (pivot differs on purpose)`
- [x] `DrawTextureNPatch` -> `rlDrawTextureNinePatch`

### Color/pixel related (17 done, 0 missing)

- [x] `ColorIsEqual` -> `== in C++, compare rlColorToInt in C`
- [x] `Fade` -> `rlColorAlpha`
- [x] `ColorToInt` -> `rlColorToInt`
- [x] `ColorNormalize` -> `rlColorToVector`
- [x] `ColorFromNormalized` -> `rlColorFromVector`
- [x] `ColorToHSV` -> `rlColorToHSV`
- [x] `ColorFromHSV` -> `rlColorFromHSV`
- [x] `ColorTint` -> `rlColorTint`
- [x] `ColorBrightness` -> `rlColorBrightness`
- [x] `ColorContrast` -> `rlColorContrast`
- [x] `ColorAlpha` -> `rlColorAlpha`
- [x] `ColorAlphaBlend` -> `rlColorAlphaBlend`
- [x] `ColorLerp` -> `rlColorLerp`
- [x] `GetColor` -> `rlColorFromInt`
- [x] `GetPixelColor` -> `rlGetImagePixel`
- [x] `SetPixelColor` -> `rlSetImagePixel`
- [x] `GetPixelDataSize` -> `rlGetPixelFormatSize`

### Font loading/unloading (5 done, 6 missing)

- [x] `GetFontDefault` -> `rlGetDefaultFont`
- [x] `LoadFont` -> `rlLoadFont (reylib_io_font.h)`
- [x] `LoadFontEx` -> `rlLoadFontCodepoints (reylib_io_font.h)`
- [x] `LoadFontFromMemory` -> `rlLoadFontFromMemory (reylib_io_font.h)`
- [x] `UnloadFont` -> `rlDestroyFont`
- [ ] Missing: `LoadFontFromImage`, `IsFontValid`, `LoadFontData`, `GenImageFontAtlas`, `UnloadFontData`, `ExportFontAsCode`

### Text drawing (5 done, 1 missing)

- [x] `DrawFPS` -> `rlDrawFPS`
- [x] `DrawText` -> `rlDrawText`
- [x] `DrawTextEx` -> `rlDrawText`
- [x] `DrawTextPro` -> `rlDrawTextRotated (pivot differs on purpose)`
- [x] `DrawTextCodepoint` -> `rlDrawCodepoint`
- [ ] Missing: `DrawTextCodepoints`

### Text font info (6 done, 1 missing)

- [x] `SetTextLineSpacing` -> `RLFont.LineHeight`
- [x] `MeasureText` -> `rlMeasureText`
- [x] `MeasureTextEx` -> `rlMeasureText`
- [x] `GetGlyphIndex` -> `rlGetGlyph`
- [x] `GetGlyphInfo` -> `rlGetGlyph`
- [x] `GetGlyphAtlasRec` -> `rlGetGlyph`
- [ ] Missing: `MeasureTextCodepoints`

### Text codepoints management (4 done, 5 missing)

- [x] `GetCodepointCount` -> `rlGetCodepointCount`
- [x] `GetCodepoint` -> `rlGetNextCodepoint`
- [x] `GetCodepointNext` -> `rlGetNextCodepoint`
- [x] `CodepointToUTF8` -> `rlCodepointToUTF8`
- [ ] Missing: `LoadUTF8`, `UnloadUTF8`, `LoadCodepoints`, `UnloadCodepoints`, `GetCodepointPrevious`

### Text strings (0 done, 26 missing)

- [ ] Missing: `LoadTextLines`, `UnloadTextLines`, `TextCopy`, `TextIsEqual`, `TextLength`, `TextFormat`, `TextSubtext`, `TextRemoveSpaces`, `GetTextBetween`, `TextReplace`, `TextReplaceAlloc`, `TextReplaceBetween`, `TextReplaceBetweenAlloc`, `TextInsert`, `TextInsertAlloc`, `TextJoin`, `TextSplit`, `TextAppend`, `TextFindIndex`, `TextToUpper`, `TextToLower`, `TextToPascal`, `TextToSnake`, `TextToCamel`, `TextToInteger`, `TextToFloat`

### Basic geometric 3D shapes drawing (21 done, 0 missing)

- [x] `DrawLine3D` -> `rlDrawLine3D`
- [x] `DrawPoint3D` -> `rlDrawPoint3D`
- [x] `DrawCircle3D` -> `rlDrawCircleOutline3D`
- [x] `DrawTriangle3D` -> `rlDrawTriangle3D`
- [x] `DrawTriangleStrip3D` -> `rlDrawTriangleStrip3D`
- [x] `DrawCube` -> `rlDrawCube`
- [x] `DrawCubeV` -> `rlDrawCube`
- [x] `DrawCubeWires` -> `rlDrawCubeOutline`
- [x] `DrawCubeWiresV` -> `rlDrawCubeOutline`
- [x] `DrawSphere` -> `rlDrawSphere`
- [x] `DrawSphereEx` -> `rlDrawSphere`
- [x] `DrawSphereWires` -> `rlDrawSphereOutline`
- [x] `DrawCylinder` -> `rlDrawCylinder`
- [x] `DrawCylinderEx` -> `rlDrawCylinder`
- [x] `DrawCylinderWires` -> `rlDrawCylinderOutline`
- [x] `DrawCylinderWiresEx` -> `rlDrawCylinderOutline`
- [x] `DrawCapsule` -> `rlDrawCapsule`
- [x] `DrawCapsuleWires` -> `rlDrawCapsuleOutline`
- [x] `DrawPlane` -> `rlDrawPlane`
- [x] `DrawRay` -> `rlDrawRay`
- [x] `DrawGrid` -> `rlDrawGrid`

### Model management (4 done, 1 missing)

- [x] `LoadModel` -> `rlLoadModel (reylib_io_model.h)`
- [x] `IsModelValid` -> `RLModel.Parts`
- [x] `UnloadModel` -> `rlDestroyModel`
- [x] `GetModelBoundingBox` -> `RLModel.Bounds`
- [ ] Missing: `LoadModelFromMesh`

### Model drawing (6 done, 2 missing)

- [x] `DrawModel` -> `rlDrawModel`
- [x] `DrawModelEx` -> `rlDrawModel`
- [x] `DrawBoundingBox` -> `rlDrawBoundingBox`
- [x] `DrawBillboard` -> `rlDrawBillboardRotated with the Y axis as up, rlDrawBillboard always faces the camera`
- [x] `DrawBillboardRec` -> `rlDrawBillboardRect`
- [x] `DrawBillboardPro` -> `rlDrawBillboardRotated`
- [ ] Missing: `DrawModelWires`, `DrawModelWiresEx`

### Mesh management (6 done, 3 missing)

- [x] `UploadMesh` -> `rlLoadMeshFromData`
- [x] `UpdateMeshBuffer` -> `rlUpdateMesh`
- [x] `UnloadMesh` -> `rlDestroyMesh`
- [x] `DrawMesh` -> `rlDrawMesh`
- [x] `DrawMeshInstanced` -> `rlDrawMeshInstanced`
- [x] `GetMeshBoundingBox` -> `RLMesh.Bounds`
- [ ] Missing: `GenMeshTangents`, `ExportMesh`, `ExportMeshAsCode`

### Mesh generation (7 done, 4 missing)

- [x] `GenMeshPlane` -> `rlNewMeshDataPlane`
- [x] `GenMeshCube` -> `rlNewMeshDataCube`
- [x] `GenMeshSphere` -> `rlNewMeshDataSphere`
- [x] `GenMeshCylinder` -> `rlNewMeshDataCylinder`
- [x] `GenMeshCone` -> `rlNewMeshDataCylinder`
- [x] `GenMeshTorus` -> `rlNewMeshDataTorus`
- [x] `GenMeshHeightmap` -> `rlNewMeshDataHeightmap`
- [ ] Missing: `GenMeshPoly`, `GenMeshHemiSphere`, `GenMeshKnot`, `GenMeshCubicmap`

### Material loading/unloading (5 done, 1 missing)

- [x] `LoadMaterials` -> `rlLoadModelData (reylib_io_model.h)`
- [x] `LoadMaterialDefault` -> `RLMaterialDefault`
- [x] `IsMaterialValid` -> `not needed, every material is`
- [x] `UnloadMaterial` -> `not needed, destroy its texture`
- [x] `SetModelMeshMaterial` -> `RLModelPart.Material`
- [ ] Missing: `SetMaterialTexture`

### Model animations loading/unloading (5 done, 0 missing)

- [x] `LoadModelAnimations` -> `rlLoadModel (reylib_io_model.h), rlAddModelAnimations`
- [x] `UpdateModelAnimation` -> `rlAnimatePose`
- [x] `UpdateModelAnimationEx` -> `rlBlendPose`
- [x] `UnloadModelAnimations` -> `rlDestroyModel`
- [x] `IsModelAnimationValid` -> `rlAddModelAnimations`

### Collision detection (8 done, 0 missing)

- [x] `CheckCollisionSpheres` -> `rlCheckCollisionSpheres`
- [x] `CheckCollisionBoxes` -> `rlCheckCollisionBoxes`
- [x] `CheckCollisionBoxSphere` -> `rlCheckCollisionSphereBox`
- [x] `GetRayCollisionSphere` -> `rlGetRayCollisionSphere`
- [x] `GetRayCollisionBox` -> `rlGetRayCollisionBox`
- [x] `GetRayCollisionMesh` -> `rlGetRayCollisionMesh`
- [x] `GetRayCollisionTriangle` -> `rlGetRayCollisionTriangle`
- [x] `GetRayCollisionQuad` -> `rlGetRayCollisionQuad`

### Audio device management (5 done, 0 missing)

- [x] `InitAudioDevice` -> `rlInitAudio`
- [x] `CloseAudioDevice` -> `rlShutdownAudio`
- [x] `IsAudioDeviceReady` -> `rlIsAudioReady`
- [x] `SetMasterVolume` -> `rlSetMasterVolume`
- [x] `GetMasterVolume` -> `rlGetMasterVolume`

### Wave/Sound loading/unloading (8 done, 5 missing)

- [x] `LoadWave` -> `rlLoadWave (reylib_io_audio.h)`
- [x] `LoadWaveFromMemory` -> `rlLoadWaveFromMemory (reylib_io_audio.h)`
- [x] `LoadSound` -> `rlLoadSound (reylib_io_audio.h)`
- [x] `LoadSoundFromWave` -> `rlLoadSoundFromWave`
- [x] `LoadSoundAlias` -> `not needed, sounds can overlap`
- [x] `UnloadWave` -> `rlDestroyWave`
- [x] `UnloadSound` -> `rlDestroySound`
- [x] `UnloadSoundAlias` -> `not needed`
- [ ] Missing: `IsWaveValid`, `IsSoundValid`, `UpdateSound`, `ExportWave`, `ExportWaveAsCode`

### Wave/Sound management (11 done, 2 missing)

- [x] `PlaySound` -> `rlPlaySound`
- [x] `StopSound` -> `rlStopSound`
- [x] `PauseSound` -> `rlPauseVoice`
- [x] `ResumeSound` -> `rlResumeVoice`
- [x] `IsSoundPlaying` -> `rlIsSoundPlaying`
- [x] `SetSoundVolume` -> `rlSetVoiceVolume`
- [x] `SetSoundPitch` -> `rlSetVoicePitch`
- [x] `SetSoundPan` -> `rlSetVoicePan`
- [x] `WaveCopy` -> `rlCopyWave`
- [x] `LoadWaveSamples` -> `RLWave.Samples`
- [x] `UnloadWaveSamples` -> `not needed`
- [ ] Missing: `WaveCrop`, `WaveFormat`

### Music management (15 done, 1 missing)

- [x] `LoadMusicStream` -> `rlLoadMusic (reylib_io_audio.h)`
- [x] `LoadMusicStreamFromMemory` -> `rlLoadMusicFromMemory (reylib_io_audio.h)`
- [x] `UnloadMusicStream` -> `rlDestroyMusic`
- [x] `PlayMusicStream` -> `rlPlayMusic`
- [x] `IsMusicStreamPlaying` -> `rlIsMusicPlaying`
- [x] `UpdateMusicStream` -> `not needed`
- [x] `StopMusicStream` -> `rlStopMusic`
- [x] `PauseMusicStream` -> `rlPauseMusic`
- [x] `ResumeMusicStream` -> `rlResumeMusic`
- [x] `SeekMusicStream` -> `rlSeekMusic`
- [x] `SetMusicVolume` -> `rlSetMusicVolume`
- [x] `SetMusicPitch` -> `rlSetMusicPitch`
- [x] `SetMusicPan` -> `rlSetMusicPan`
- [x] `GetMusicTimeLength` -> `RLMusic.Length`
- [x] `GetMusicTimePlayed` -> `rlGetMusicTime`
- [ ] Missing: `IsMusicValid`

### AudioStream management (11 done, 8 missing)

- [x] `LoadAudioStream` -> `rlLoadMusicFromSource`
- [x] `UnloadAudioStream` -> `rlDestroyMusic`
- [x] `PlayAudioStream` -> `rlPlayMusic`
- [x] `PauseAudioStream` -> `rlPauseMusic`
- [x] `ResumeAudioStream` -> `rlResumeMusic`
- [x] `IsAudioStreamPlaying` -> `rlIsMusicPlaying`
- [x] `StopAudioStream` -> `rlStopMusic`
- [x] `SetAudioStreamVolume` -> `rlSetMusicVolume`
- [x] `SetAudioStreamPitch` -> `rlSetMusicPitch`
- [x] `SetAudioStreamPan` -> `rlSetMusicPan`
- [x] `SetAudioStreamCallback` -> `RLAudioSource.Read`
- [ ] Missing: `IsAudioStreamValid`, `UpdateAudioStream`, `IsAudioStreamProcessed`, `SetAudioStreamBufferSizeDefault`, `AttachAudioStreamProcessor`, `DetachAudioStreamProcessor`, `AttachAudioMixedProcessor`, `DetachAudioMixedProcessor`
