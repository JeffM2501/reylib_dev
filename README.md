
**reylib is a simple and easy-to-use library to help people get into game developent**

reylib is highly inspired by raylib by Ramon Santamaria (@raysan5).

*NOTE for New Users: reylib is a code centric library for people who enjoy programming; It is not an engine, it has no fancy interface, no visual helpers, no debug button... just coding. Do not underestimate the work required*

---

Goals
-----
reylib is designed to be similar to raylib but using the SDL3 library to provide better cross platform support, as well as graphics API abstractions.
The reylib API is designed to be simple and easy to learn, but also contains more advanced options to allow people to grow.
Where the raylib API has basic and then 'pro' versions of functions, reylib reverses the concept, it contains API functions that take many options for advanced users as a default, and then has 'simple' versions of the functions for new users.
The reylib API is also designed to be modular and make it easy to include only the speific features that you need. This includes support for various file formats. The core library does not read any files. File formats are dropped in via extra headers.


Features
--------
  - C17 
  - Optional C++ extensions for common structures
  - Uses the SDL3 backend for cross platform compatibility
  - Draws with the SDL3 GPU API (Vulkan, Direct3D 12 and Metal)
  - Supports callback and game loop application styles
  - Prefixes to prevent conflicts
  - Modular file formats
  - Optional extras for Dear ImGui and Nuklear
  - **Free and open source**

Basic example
--------------
Work In Progress
```c
#include "reylib.h"

int main(void)
{

    if (!rlInitAppSimple(800, 600, "TestWindow-loop", RLWF_RESIZABLE))
        return 1;
    
    // setup resources

    while (!rlWantExit())
    {
        rlBeginFrame();


        // update game

        // render game
        rlClearBackground(BLACK);
        rlEndFrame();
    }
    // cleanup resources

    rlShutdown();
    return 0;
}
```

Examples
--------
`examples` has 182 small programs. Most of them show one thing that raylib also has an example for, but they are written new for reylib.

| Folder | Programs | What they are about |
| --- | --- | --- |
| `core` | 38 | The window, input, cameras, time, saving |
| `shapes` | 38 | Everything that is drawn without a texture |
| `textures` | 30 | Images and textures |
| `text` | 14 | Fonts, typing, text that fits into a box |
| `models` | 25 | 3D, meshes, animation |
| `shaders` | 25 | Custom shaders, shadows, effects for the whole picture |
| `audio` | 8 | Sounds, music, sound that is calculated |
| `basic`, `basic_3d`, `model_viewer`, `shaders/shaders.c` | 4 | Larger ones |

All of them are in the Visual Studio solution and the makefiles that premake creates, in the group `examples`. The name of the program is the folder and the file, so `examples/core/input_keys.c` becomes `core_input_keys`. To build only one of them, use `make -C build core_input_keys`. To add one, put a `.c` file into one of these folders and run premake again.

They need no other files, pictures and sounds are made in code. The only exceptions are two that show `resources/parrots.png`, which is copied next to the programs. Some in `text` use a font of the system. What the keys do is written in the window. `examples/examples.h` has a few helpers for them, such as buttons and random numbers, that are not part of reylib.

To get a picture of an example without opening its window, for tests or documentation, build it and run `python tools/run_example.py core_input_keys`. It can also play input, see `examples/capture.h`.

Finding functions
-----------------
[docs/API.md](docs/API.md) lists every function and type with its comment. If you know raylib, [docs/RAYLIB_TO_REYLIB.md](docs/RAYLIB_TO_REYLIB.md) says what is different.

AI tools should begin with [AGENTS.md](AGENTS.md). `docs/api.json` is the same list for programs, with examples for each function. After changing a header or an example, run `python tools/make_api_index.py` to update both lists.

The window
----------
The `RLWF_` flags that start the app can also be changed while it runs. Everything about the window and the monitors is in `reylib_display.h`.
```c
rlSetWindowTitle("My game");
rlSetWindowSize((RLVector2F){ 1280, 720 });
rlSetWindowFlags(RLWF_RESIZABLE, true);
rlSetWindowSizeLimits((RLVector2F){ 640, 360 }, (RLVector2F){ 0, 0 });    // smallest, largest, 0 is no limit

if (rlIsPhysicalKeyPressed(RLPK_F11))
    rlToggleFullscreen();

RLMonitor monitor = rlGetMonitor(rlGetWindowMonitor());                  // name, size, refresh rate, scale
```

The log
-------
Like raylib, reylib writes to the log what it runs on when it starts: the window, the GPU and its driver, the audio device and the working directory. What goes wrong is there too, as a `WARNING`. It is the log of SDL, so `SDL_SetLogOutputFunction` sends it somewhere else, and `SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_WARN)` before `rlInitApp` leaves only the warnings. The environment variable `SDL_LOGGING=app=warn` does the same without a change to the program.

Loading files
--------------
File loading is in optional headers that are not part of the core library. In exactly one source file, define the implementation before including the header. Add the `external` folder to the include path of that file. Paths are UTF-8 on every system.
```c
#include "reylib.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

// then, after rlInitApp
RLTexture texture = rlLoadTexture("resources/parrots.png");
```

Maths
-----
`reylib_math.h` has vector, matrix and quaternion functions, and is included by `reylib.h`. Angles are in radians. C++ also gets operators:
```cpp
RLVector2F position = start + direction * speed;
RLMatrix transform = projection * view * model; // model is applied first
```

Camera and mouse
----------------
Draw between `rlBeginCamera2D` and `rlEndCamera2D` to use world coordinates. To find what is under the mouse, convert its position with the same camera:
```c
RLCamera2D camera = { player, { 400, 300 }, 0, 2 }; // target, its place in the window, rotation, zoom

rlBeginCamera2D(camera);
rlDrawRectangle(ground, GREEN);
rlEndCamera2D();

if (rlIsMouseButtonPressed(RLMB_LEFT))
    player = rlGetScreenToWorld2D(rlGetMousePosition(), camera);
```

3D
--
Draw between `rlBeginCamera3D` and `rlEndCamera3D`. Near things hide far ones, in any order. X goes right, Y up, and Z towards the viewer. `reylib_shapes_3d.h` has cubes, spheres, cylinders, cones, capsules, planes, lines and a grid.
```c
RLCamera3D camera = { 0 };                                   // everything else has a good value for 0
camera.Position = (RLPoint3F){ 0, 3, 8 };
camera.Target = (RLPoint3F){ 0, 1, 0 };

// every frame
rlMoveCamera3D(&camera, (RLVector3F){ 0, 0, speed * rlGetFrameTime() }, true);           // right, up, forward
rlTurnCamera3D(&camera, rlGetMouseDelta().X * 0.2f, -rlGetMouseDelta().Y * 0.2f);        // degrees

rlBeginCamera3D(&camera);
rlDrawGrid(20, 1, GRAY);
rlDrawCube((RLPoint3F){ 0, 0.5f, 0 }, (RLVector3F){ 1, 1, 1 }, RED);

RLMatrix turned = rlMatrixRotateY((float)rlGetTime());       // moves, turns and scales what is drawn
rlBeginTransform3D(&turned);
rlDrawCubeOutline((RLPoint3F){ 0, 0.5f, 0 }, (RLVector3F){ 1, 1, 1 }, 2, WHITE);
rlEndTransform3D();
rlEndCamera3D();

RLRay ray = rlGetScreenToWorldRay(rlGetMousePosition(), &camera);                        // what is under the mouse
RLRayCollision hit = rlGetRayCollisionPlane(ray, RLVector3FZeros, RLVector3FUnitY);      // on the ground
if (hit.Hit && rlIsMouseButtonPressed(RLMB_LEFT))
    player = hit.Point;
```
Rays can also meet spheres, boxes, triangles and quads, and `reylib_collision_3d.h` checks what overlaps. `rlDrawBillboard` draws a texture that always faces the camera, and `rlDrawBillboardRotated` can keep it upright, for trees and characters.

Shapes are sent to the GPU every frame. For large or many things use meshes from `reylib_meshes.h`, which stay there. A mesh can come from the ready-made ones (cube, plane, sphere, cylinder, cone, torus and heightmap), or from your own vertices with `rlNewMeshData`.
```c
RLMeshData data = rlNewMeshDataSphere(1, 16, 32);            // radius, rings, slices
RLMesh ball = rlLoadMeshFromData(data);
rlDestroyMeshData(data);                                     // the mesh does not need it any more

RLMaterial material = RLMaterialDefault;                     // white, without a texture
material.Texture = texture;

// between rlBeginCamera3D and rlEndCamera3D
RLMatrix place = rlMatrixTranslate(0, 2, 0);
rlDrawMesh(&ball, &material, &place);
rlDrawMeshInstanced(&ball, &material, places, 10000);        // an array of matrices, in one draw call
```
Meshes have plain colors until you add light from `reylib_lights.h`. There can be 16 lights for each mesh: suns, lamps and spots.
```c
RLLight lights[2];
lights[0] = rlMakeSun((RLVector3F){ -1, -2, -1 }, WHITE);    // where the light goes
lights[1] = rlMakeLamp(torch, 6, ORANGE);                    // position, range
lights[1].Brightness = 2;
material.Shininess = 0.5f;

rlBeginLights(lights, 2, (RLColor){ 60, 60, 70, 255 });      // the last one is the light that is everywhere
rlDrawMesh(&ball, &material, &place);
rlEndLights();
```
Shapes, billboards and text keep their plain colors, and nothing throws a shadow.

Models come from glTF (`.gltf` and `.glb`) and OBJ files, with the optional `reylib_io_model.h`. It works in the same way as `reylib_io_image.h`, and needs it for the textures.
```c
RLModel robot = rlLoadModel("resources/robot.glb");          // Parts is NULL on failure

RLMatrix place = rlMatrixTranslate(0, 0, -3);
rlDrawModel(&robot, &place, WHITE);                          // between rlBeginCamera3D and rlEndCamera3D
rlDestroyModel(&robot);
```
Only the color texture of a material is used. `examples/model_viewer` shows a file and plays its animations, start it with the path.

Animations come from the same glTF files. The GPU bends the meshes, the CPU only works out where the bones are. Every character that moves on its own has an `RLPose`, and they can all share one model.
```c
RLPose pose = rlNewPose(&robot);
const RLAnimation* walk = rlFindAnimation(&robot, "Walk");   // NULL if there is none

rlAnimatePose(&pose, walk, (float)rlGetTime(), true);        // true starts it again after the end
rlDrawModelPose(&robot, &pose, &place, WHITE);
rlDestroyPose(pose);
```
- `rlBlendPose` goes from one animation to another, for example from walking to running. `rlBlendPoseBranch` only changes one bone and what is attached to it, like an arm that waves.
- The `Bones` of a pose can also be set directly, for example to turn a head. `rlGetPoseBoneMatrix` says where a bone is, to put a sword in a hand.
- `rlDrawModelInstanced` draws a crowd with one draw call for each part of the model, and each character still has its own pose.
- `rlAddModelAnimations` adds animations from another file with the same bones.

Draw transparent things last, from the furthest to the nearest. `examples/basic_3d` is a small world to walk through.

Threads
-------
Everything can be done in the main thread, but two things also work in others. reylib has no threads of its own, use those of SDL, C or C++.

**Loading:** images, textures, models, meshes, fonts, shaders, waves, sounds and music can be loaded in any thread, from files or from memory, while the main thread goes on drawing. Textures, meshes and models can be destroyed in any thread too. `examples/core/loading_thread.c` shows it.

**Drawing meshes and models:** a thread puts them into an `RLMeshList`, and the main thread draws the list. Each thread has its own list, so they never wait for each other, and the order is always the same.
```c
RLMeshList list = rlNewMeshList();                           // one for each thread

// in any thread
rlClearMeshList(list);                                       // keeps its memory for the next frame
rlAddModelPose(list, &robot, &pose, &place, WHITE);
rlAddMeshInstanced(list, &ball, &material, places, 10000);

// in the main thread when the other one is done, between rlBeginCamera3D and rlEndCamera3D
rlDrawMeshList(list);
```
The work for poses and bones then happens in the thread. Lights, shaders and blend modes are those of the main thread when it draws the list. `examples/models/threaded_crowd.c` shows it.

Some rules:
- Use something from another thread only after that thread has said that it is done, for example with `SDL_WaitThread`, a semaphore or an atomic variable.
- Do not destroy what is in a list until the list is cleared, or was drawn for the last time.
- Threads have to be done before `rlShutdown`.
- Everything else belongs to the main thread: the window, input, all other drawing (also to images, and `rlNewImageText`), updating textures and meshes, destroying shaders, sounds and music, and playing them.

Shapes and collision
--------------------
`reylib_shapes.h` draws lines, triangles, rectangles, circles, rings, polygons and splines, filled or as an outline. Curves pick their own number of segments. Edges are smooth, start the app with `RLWF_NO_ANTIALIASING` for hard ones. `reylib_collision.h` checks what overlaps.
```c
rlDrawCircle(ball, 20, RED);
rlDrawRectangleRoundedOutline(button, 8, 2, WHITE); // corner radius, thickness

if (rlCheckCollisionCircleRectangle(ball, 20, button))
    score++;
```

Text and fonts
--------------
`rlDrawText` with a `NULL` font uses the small built-in pixel font, so text works without any files. To load TTF and OTF fonts, use the optional `reylib_io_font.h`, in the same way as `reylib_io_image.h`. Text is UTF-8.
```c
rlDrawText(NULL, "Press Enter", (RLPoint2F){ 10, 10 }, 20, WHITE);

RLFont font = rlLoadFont("resources/title.ttf", 48); // sharpest when drawn at the size it was loaded with
rlDrawText(&font, "My game", (RLPoint2F){ 10, 40 }, 48, GOLD);
rlDestroyFont(&font);
```

Typing
------
Typed text is separate from pressed keys, so that every keyboard layout and language works. Start it when the player selects a text field.
```c
char name[32] = "";              // UTF-8

rlStartTextInput();

// every frame
rlEditText(name, sizeof(name));  // adds what was typed, with Backspace and paste
rlDrawText(NULL, name, (RLPoint2F){ 10, 10 }, 20, WHITE);

if (rlIsPhysicalKeyPressed(RLPK_RETURN))
    rlStopTextInput();
```
For your own text field, use `rlGetTextInput`, `rlGetClipboardText` and `rlIsPhysicalKeyRepeated`.

Gamepads
--------
Gamepads are off until `rlInitGamepads` is called. They can be connected at any time, and are numbered from 0.
```c
rlInitGamepads();

// every frame
player = rlVector2FAdd(player, rlVector2FScale(rlGetGamepadStick(0, RLGS_LEFT), speed * rlGetFrameTime()));

if (rlIsGamepadButtonPressed(0, RLGB_SOUTH))        // A on Xbox, Cross on PlayStation
    rlSetGamepadVibration(0, 0.5f, 0.5f, 0.2f);     // heavy motor, light motor, seconds

if (rlWasGamepadDisconnected(0))
    isPaused = true;
```

Texture options
---------------
```c
RLTexture floor = rlLoadTexture("resources/floor.png");
floor.Wrap = RLTW_REPEAT;               // a source larger than the texture repeats it
floor.Filter = RLTF_NEAREST;            // hard pixels
rlDrawTextureRect(floor, (RLRectangle2F){ scroll, 0, 800, 600 }, (RLRectangle2F){ 0, 0, 800, 600 }, WHITE);

RLBorder border = { 8, 8, 8, 8 };       // the corners of a panel keep their size
rlDrawTextureNinePatch(panel, panel.Bounds, border, (RLRectangle2F){ 20, 20, 300, 120 }, WHITE);
```
`rlUpdateTexture` replaces the pixels of a texture. `rlLoadTextureFromImageWithMipmaps` is for textures that are drawn much smaller than they are.

Changing images
---------------
Images are pixels in CPU memory. They can be made, changed and drawn to without a window, for tools, or before they become textures.
```c
RLImage icon = rlLoadImageFile("resources/photo.jpg");
rlCropImage(&icon, (RLRectangle2F){ 100, 50, 512, 512 });
rlResizeImage(&icon, 64, 64);

rlBeginImage(icon);                     // everything 2D works here: shapes, text, cameras, blend modes...
rlDrawCircle((RLPoint2F){ 52, 52 }, 10, RED);
rlDrawText(NULL, "3", (RLPoint2F){ 50, 47 }, 10, WHITE);
rlEndImage();

RLTexture texture = rlLoadTextureFromImage(icon);
rlDestroyImage(icon);
```
`reylib_image_editing.h` also has rotating, blurring, masks, colors, gradients and noise. To draw one image to another, use `rlMakeImageTexture`. `rlLoadImageAnimation` in `reylib_io_image.h` loads all pictures of an animated GIF.

Screenshots and frame rate
--------------------------
To save images as PNG, JPG, BMP or TGA, use the optional `reylib_io_image_save.h`, in the same way as `reylib_io_image.h`.
```c
RLImage screenshot = rlTakeScreenshot();    // after drawing, before rlEndFrame
rlSaveImage(screenshot, "screenshot.png");
rlDestroyImage(screenshot);
```
Apps run at the refresh rate of the screen. `rlSetTargetFPS` sets a lower limit.

Render targets, blending and clipping
-------------------------------------
Draw to a texture for effects or a fixed game resolution, then draw that texture like any other. It does not have to be flipped.
```c
RLRenderTarget screen = rlCreateRenderTarget(320, 180);
screen.Texture.Filter = RLTF_NEAREST;    // keep the pixels hard when it is scaled up

rlBeginRenderTarget(screen);
rlClearBackground(BLACK);
rlBeginBlendMode(RLBM_ADD);              // glows and lasers
rlDrawCircle((RLPoint2F){ 160, 90 }, 30, ORANGE);
rlEndBlendMode();
rlEndRenderTarget();

rlDrawTexture(screen.Texture, (RLRectangle2F){ 0, 0, 1280, 720 }, WHITE);
rlDestroyRenderTarget(screen);
```
Render targets have the same antialiasing as the window. To choose the number of samples per pixel yourself, even if the window has none:
```c
RLRenderTarget smooth = rlCreateRenderTargetMultisampled(320, 180, 8);    // 1, 2, 4 or 8
// smooth.SampleCount is lower if the GPU can not do that many
```

`rlBeginScissor` limits drawing to a rectangle, for example for a scrolling list.

Custom shaders
--------------
A shader decides the color of every pixel. You only write that part, in HLSL. The same shader then works for textures, shapes, text, meshes and models.
```hlsl
// gray.hlsl
#include "reylib_shader.hlsl"

RL_VALUES
{
    float Strength;
};

float4 PixelMain(RLPixel pixel)
{
    float4 color = rlGetLight(pixel, rlGetSurface(pixel));      // what it looks like without a shader
    float gray = dot(color.rgb, float3(0.3f, 0.6f, 0.1f));
    return float4(lerp(color.rgb, gray, Strength), color.a);
}
```
Shaders are compiled before the program runs. Only the computer that compiles them needs Python and the [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler/releases). For macOS it also needs SPIRV-Cross, which is part of the [Vulkan SDK](https://vulkan.lunarg.com/sdk/home) and RenderDoc.
```
python tools/make_shader.py gray.hlsl gray.h
```
```c
#include "gray.h"

RLShader gray = rlLoadShaderFromData(&GrayShader);

rlSetShaderFloat(gray, "Strength", 0.8f);                       // what was already drawn does not change
rlBeginShader(gray);
rlDrawTexture(texture, place, WHITE);
rlEndShader();
rlDestroyShader(gray);
```
- A `VertexMain` can move vertices, for waves and wind. `RL_TEXTURE` adds more textures, such as noise. All of it is explained in `reylib_shader.hlsl`.
- With `gray.rlshader` as the output the tool makes a file. Load it with `rlLoadShader` from the optional `reylib_io_shader.h`.
- For an effect on the whole picture, draw it to a render target first, and then the texture of that with the shader.
- One compiled shader works with Direct3D 12, Vulkan and Metal.

`examples/shaders/shaders.c` has water, things that dissolve, and an old television. The other programs in that folder each show one shader, for example fog, shadows, normal maps or a toon look.

Sound and music
---------------
Audio is off until `rlInitAudio` is called. Without it, or without an audio device, the same calls are just silent. To load WAV, MP3 and OGG files, use the optional `reylib_io_audio.h`, in the same way as `reylib_io_image.h`.
```c
rlInitAudio();

RLSound jump = rlLoadSound("resources/jump.wav");
rlPlaySound(jump);                                           // can overlap itself
RLVoice engine = rlPlaySoundWithOptions(jump, 0.5f, 1, -1, true);   // volume, pitch, pan, loop
rlSetVoicePitch(engine, 1.5f);

RLMusic music = rlLoadMusic("resources/theme.ogg");
rlPlayMusic(music);                                          // loops, and does not need an update every frame

rlDestroyMusic(music);
rlDestroySound(jump);
```

Your own triangles
------------------
`rlDrawTriangles` draws any number of triangles in one call, with or without a texture. It is what the user interfaces below are drawn with.
```c
RLVertex2D corners[3] = { { { 100, 20 }, { 0.5f, 0 }, RED }, { { 20, 160 }, { 0, 1 }, GREEN }, { { 180, 160 }, { 1, 1 }, BLUE } };    // position, place in the texture, color
uint32_t indices[3] = { 0, 1, 2 };
rlDrawTriangles(&texture, corners, 3, indices, 3);
```

Extras
------
The `extras` folder has things that many games need but that are not part of the library: backends for the user interfaces [Dear ImGui](https://github.com/ocornut/imgui) and [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear). Add `--imgui` or `--nuklear` to the premake command to download and build them. See [extras/README.md](extras/README.md).

build and installation
----------------------
reylib builds with [premake 5](https://premake.github.io/download) (5.0.0-beta4 or newer). Put `premake5` in the root folder or in your PATH.

**Windows**
  - Visual Studio: run `build-VisualStudio2022.bat`, then open `build/reylib.sln`
  - MinGW-W64: run `build-MinGW-W64.bat`

The first run downloads the official SDL3 development package into `external`. To use your own copy, run `premake5 vs2022 --sdl3=PATH`.

**macOS**: run `brew install sdl3 pkgconf premake`, then `premake5 gmake` and `make -C build`.

**Linux**: install the development package of SDL3 and pkg-config, then run `premake5 gmake` and `make -C build`. Without a package for SDL3, as on Ubuntu 24.04, build it from its [source](https://github.com/libsdl-org/SDL/releases).

Wayland does not let programs choose where their window is or keep it on top, so `rlSetWindowPosition` and `RLWF_TOPMOST` do nothing there. Opacity and window icons depend on the desktop.

Add `--shared` to the premake command to build a shared library. Programs that use it must define `REYLIB_USE_SHARED`.

Programs are written to `bin`. `api_test` checks the API and reports what failed.


license
-------
reylib is licensed under an unmodified zlib/libpng license, which is an OSI-certified, BSD-like license that allows static linking with closed source software. Check [LICENSE](LICENSE) for further details.
