# From raylib to reylib

reylib looks like raylib, but it is another library. **Code for raylib does not compile with reylib**, and adding `rl` in front of a raylib name often gives a function that does not exist, or one with other parameters.

This is for people who know raylib, and for AI tools that were trained on it. Exact signatures are in [API.md](API.md). What happened to every single raylib function is in the appendix of [PARITY_REPORT.md](../PARITY_REPORT.md#appendix-function-checklist).

## The same program in both

```c
// raylib
InitWindow(800, 600, "Game");
SetTargetFPS(60);
while (!WindowShouldClose())
{
    BeginDrawing();
    ClearBackground(RAYWHITE);
    if (IsKeyDown(KEY_RIGHT)) ball.x += 200 * GetFrameTime();
    DrawCircleV(ball, 20, RED);
    DrawText("Hello", 10, 10, 20, DARKGRAY);
    EndDrawing();
}
CloseWindow();
```
```c
// reylib
#include "reylib.h"

int main(void)
{
    if (!rlInitAppSimple(800, 600, "Game", RLWF_RESIZABLE))
        return 1;

    RLPoint2F ball = { 400, 300 };
    while (!rlWantExit())
    {
        rlBeginFrame();
        rlClearBackground(RAYWHITE);
        if (rlIsPhysicalKeyDown(RLPK_RIGHT))
            ball.X += 200 * rlGetFrameTime();
        rlDrawCircle(ball, 20, RED);
        rlDrawText(NULL, "Hello", (RLPoint2F){ 10, 10 }, 20, DARKGRAY);
        rlEndFrame();
    }
    rlShutdown();
    return 0;
}
```

## It compiles, but does something else

Nothing warns about these.

| | raylib | reylib |
| --- | --- | --- |
| First two members of a 2D camera | `offset`, then `target` | `Target`, then `Offset`. Be careful with `{ a, b, 0, 1 }`. |
| Texture filter at the start | Hard pixels | Smooth. For pixel art set `texture.Filter = RLTF_NEAREST`. |
| Outside of a texture | Repeats | The edge goes on. For tiles set `texture.Wrap = RLTW_REPEAT`. |
| Turning textures, rectangles and text | `origin` turns **and moves** | `center` only turns, see below |
| Order of matrices | `MatrixMultiply(a, b)` applies `a` first | `rlMatrixMultiply(a, b)` applies `b` first |
| `MatrixRotateXYZ` | | The same name turns around X first. raylib calls that `MatrixRotateZYX`. |
| Escape | Closes the window | Does nothing. Leave the loop yourself if you want that. |
| Vsync and antialiasing | Off until you ask | On, until `RLWF_NO_VSYNC` and `RLWF_NO_ANTIALIASING` |
| Texture of a render target | Upside down, needs a negative height | The right way up. Do not flip it. |
| Mouse buttons | The left one is 0 | `RLMB_LEFT` is 1. Use the names. |
| Volume, pitch and pan of a sound | Belong to the sound | Belong to one playback, the `RLVoice` from `rlPlaySound` |
| Music | `UpdateMusicStream` every frame | Plays on its own |

**Angles** are in degrees when they are for drawing, cameras and images, and in radians in `reylib_math.h`, as in raylib. `RL_DEG2RAD` and `RL_RAD2DEG` convert them.

### Turning around a point

In raylib the destination is where the `origin` ends up. In reylib the position is always the upper left corner before turning. So subtract the origin:
```c
// raylib: DrawTexturePro(texture, source, dest, origin, rotation, tint);
RLTransform2D transform = {
    { dest.X - origin.X, dest.Y - origin.Y },
    rotation,
    { dest.Width / source.Width, dest.Height / source.Height }      // a scale, not a size
};
rlDrawTextureRectAtTransform(texture, source, transform, origin, tint);
```
`rlDrawRectangleRotated` and `rlDrawTextRotated` work in the same way, with the position minus the origin.

## Rules for names

- **Functions** begin with `rl`, types with `RL...`, and values of enums with `RL...` and the letters of their enum, such as `RLWF_` and `RLMB_`. Only colors such as `RED` have no prefix, and are the same as in raylib.
- **This is not rlgl.** `rl` is the prefix of all of reylib. There is no `rlBegin`, `rlVertex3f`, `rlPushMatrix` or OpenGL. Use `rlDrawTriangles`, meshes, `rlBeginTransform3D` and the camera functions.
- **Members have a capital letter:** `position.X`, `rectangle.Width`, `color.R`.
- **One function instead of several.** There are no endings such as `V`, `Ex`, `Pro` and `Rec`. Functions take points and rectangles, not single numbers.
- **Lines and outlines need a thickness**, before the color.
- **`Load` and `Destroy`** belong together, not `Load` and `Unload`. Things made without a file begin with `rlNew...` or `rlCreate...`.
- **Large structures** (fonts, meshes, models, matrices, 3D cameras) are passed with `&` in C. In C++ most functions also take them without it.

## Types

| raylib | reylib |
| --- | --- |
| `Vector2` | `RLVector2F`, or `RLPoint2F` for positions. They are the same type. |
| `Vector3`, `Vector4`, `Quaternion` | `RLVector3F` or `RLPoint3F`, `RLVector4F`, `RLQuaternion` |
| `Rectangle`, `Color` | `RLRectangle2F`, `RLColor` |
| `Matrix` with `m0` to `m15` | `RLMatrix` with `M[16]` |
| `Image`, `Texture2D`, `RenderTexture2D` | `RLImage`, `RLTexture`, `RLRenderTarget` |
| `texture.width` | `texture.Bounds.Width`, a float |
| `Font`, `Shader`, `Model`, `Material` | `RLFont`, `RLShader`, `RLModel`, `RLMaterial` |
| `Mesh` | `RLMeshData` in CPU memory, `RLMesh` on the GPU |
| `Camera2D`, `Camera3D` | `RLCamera2D`, `RLCamera3D`. `fovy` is `FieldOfView`. |
| `Ray`, `RayCollision`, `BoundingBox` | `RLRay`, `RLRayCollision`, `RLBoundingBox` |
| `Wave`, `Sound`, `Music` | `RLWave`, `RLSound`, `RLMusic` |

## Functions

The ones that are used most, and whose name is not just the one from raylib with `rl` in front.

| raylib | reylib |
| --- | --- |
| **Window** | |
| `InitWindow`, `SetConfigFlags` | `rlInitAppSimple(width, height, title, flags)`. Returns false on failure. |
| `WindowShouldClose`, `CloseWindow` | `rlWantExit`, `rlShutdown` |
| `BeginDrawing`, `EndDrawing` | `rlBeginFrame`, `rlEndFrame` |
| `GetScreenWidth`, `GetScreenHeight` | `rlGetWindowSize().X` and `.Y` |
| `GetRenderWidth`, `GetRenderHeight` | `rlGetWindowPixelSize().X` and `.Y` |
| `IsWindowResized` | `rlWasWindowResized` |
| `SetWindowState`, `ClearWindowState` | `rlSetWindowFlags(flags, true)` and `false` |
| `SetWindowMinSize`, `SetWindowMaxSize` | `rlSetWindowSizeLimits` |
| `DisableCursor`, `EnableCursor` | `rlLockCursor`, `rlUnlockCursor` |
| `TakeScreenshot` | `rlTakeScreenshot` returns an image, then `rlSaveImage` |
| **Modes** | |
| `BeginMode2D`, `BeginMode3D` | `rlBeginCamera2D(camera)`, `rlBeginCamera3D(&camera)` |
| `LoadRenderTexture`, `BeginTextureMode` | `rlCreateRenderTarget`, `rlBeginRenderTarget` |
| `BeginShaderMode`, `BeginScissorMode` | `rlBeginShader`, `rlBeginScissor` |
| `BeginBlendMode(BLEND_ADDITIVE)` | `rlBeginBlendMode(RLBM_ADD)` |
| **Input** | |
| `IsKeyPressed(KEY_A)` | `rlIsPhysicalKeyPressed(RLPK_A)` for the place on the keyboard, good for movement. `rlIsLogicalKeyPressed(RLVK_A)` for the letter, good for shortcuts. |
| `KEY_ENTER`, `KEY_LEFT_SHIFT` | `RLPK_RETURN`, `RLPK_LSHIFT` |
| `GetCharPressed` | `rlStartTextInput`, then `rlEditText` or `rlGetTextInput` |
| `GetMouseX`, `GetMouseY` | `rlGetMousePosition().X` and `.Y` |
| `GetMouseWheelMove` | `rlGetMouseWheelMove().Y` |
| `IsGamepadButtonPressed` | The same with `rl`, but only after `rlInitGamepads` |
| `GetGamepadAxisMovement` | `rlGetGamepadStick`, or `rlGetGamepadAxis` |
| **2D** | |
| `DrawLineEx` | `rlDrawLine(start, end, thickness, color)` |
| `DrawRectangleRec`, `DrawRectangleV` | `rlDrawRectangle(rectangle, color)` |
| `DrawRectangleLinesEx`, `DrawCircleLines` | `rlDrawRectangleOutline`, `rlDrawCircleOutline` |
| `DrawRectanglePro` | `rlDrawRectangleRotated` |
| `DrawPoly` | `rlDrawPolygon` |
| `DrawTexture`, `DrawTextureV` | `rlDrawTextureAtPosition(texture, point, tint)` |
| `DrawTextureRec` | `rlDrawTextureRectAtPosition` |
| `DrawTextureEx` | `rlDrawTextureAtTransform` |
| `DrawTexturePro` | `rlDrawTextureRect(texture, source, dest, tint)`, or `rlDrawTextureRectAtTransform` to turn it |
| `DrawTextureNPatch` | `rlDrawTextureNinePatch` |
| `CheckCollisionRecs`, `CheckCollisionPointRec` | `rlCheckCollisionRectangles`, `rlCheckCollisionPointRectangle` |
| **Text** | |
| `DrawText`, `DrawTextEx` | `rlDrawText(font, text, position, size, color)`. `NULL` is the built-in font. |
| `MeasureText` | `rlMeasureText(font, text, size).X` |
| **Colors and images** | |
| `Fade`, `GetColor` | `rlColorAlpha`, `rlColorFromInt` |
| `LoadImage` | `rlLoadImageFile` |
| `GenImageColor` | `rlNewImage` |
| `UnloadImage`, `UnloadTexture` | `rlDestroyImage`, `rlDestroyTexture` |
| `ImageDrawCircle` and others | `rlBeginImage(image)`, then the normal drawing functions, then `rlEndImage` |
| `SetTextureFilter`, `GenTextureMipmaps` | `texture.Filter`, `rlLoadTextureFromImageWithMipmaps` |
| **3D** | |
| `UpdateCamera` | `rlMoveCamera3D`, `rlTurnCamera3D`, `rlOrbitCamera3D` |
| `DrawCubeV`, `DrawCubeWires` | `rlDrawCube(center, size, color)`, `rlDrawCubeOutline` |
| `DrawCylinder` | `rlDrawCylinder(start, end, startRadius, endRadius, color)` |
| `rlPushMatrix`, `rlRotatef` and others | `rlBeginTransform3D(&matrix)`. They do not add up, multiply the matrices. |
| `GenMeshCube`, `UploadMesh` | `rlNewMeshDataCube`, `rlLoadMeshFromData` |
| `DrawModel`, `DrawModelEx` | `rlDrawModel(&model, &matrix, tint)` |
| `UpdateModelAnimation` | `rlNewPose` once, then `rlAnimatePose` and `rlDrawModelPose` |
| `GetMouseRay`, `GetScreenToWorldRay` | `rlGetScreenToWorldRay(position, &camera)` |
| **Sound** | |
| `InitAudioDevice`, `CloseAudioDevice` | `rlInitAudio`, `rlShutdownAudio` |
| `SetSoundVolume` | `rlSetVoiceVolume`, or `rlPlaySoundWithOptions` |
| `LoadMusicStream`, `PlayMusicStream` | `rlLoadMusic`, `rlPlayMusic` |
| **Maths** | |
| `Vector2Add`, `Vector3Length` | `rlVector2FAdd`, `rlVector3FLength`. C++ also has operators. |
| `MatrixIdentity`, `Vector2Zero` | The constants `RLMatrixIdentity` and `RLVector2FZeros` |
| `DEG2RAD`, `PI` | `RL_DEG2RAD`, `RL_PI` |

## Loading files

`reylib.h` loads no files. Each kind has its own header, and **exactly one** source file has to define its implementation. Without that the linker does not find the functions.
```c
#include "reylib.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"
```

| Header | Functions |
| --- | --- |
| `reylib_io_image.h` | `rlLoadTexture`, `rlLoadImageFile`, `rlLoadImageAnimation` |
| `reylib_io_image_save.h` | `rlSaveImage` |
| `reylib_io_font.h` | `rlLoadFont` |
| `reylib_io_audio.h` | `rlLoadSound`, `rlLoadMusic`, `rlLoadWave` |
| `reylib_io_model.h` | `rlLoadModel`. Also needs the implementation of `reylib_io_image.h`. |
| `reylib_io_shader.h` | `rlLoadShader`, for `.rlshader` files |

They need the `external` folder in the include path. There is no `IsTextureValid` or similar, compare with `NULL`: `texture.Texture`, `image.Pixels`, `font.Texture.Texture`, `sound.Sound`, `music.Music`, `model.Parts`, `shader.Shader`.

## Shaders

GLSL files from raylib can not be used. Shaders are written in HLSL and compiled before the program runs, with `tools/make_shader.py`. `include/reylib_shader.hlsl` explains how. There are no locations, values are set by name: `rlSetShaderFloat(shader, "Strength", 0.5f)`.

Simple light does not need a shader, see `rlBeginLights`.

## Not in reylib

| raylib | Instead |
| --- | --- |
| `GetRandomValue`, `SetRandomSeed` | `rand`, `<random>` in C++, or `SDL_rand` |
| `TextFormat` | `snprintf` |
| `TextSplit`, `TextToUpper` and other text functions | The standard library |
| `TraceLog`, `SetTraceLogLevel` | `SDL_Log`, `SDL_SetLogPriority` |
| `LoadFileText`, `FileExists` and other file functions | `fopen`, `<filesystem>`, or SDL such as `SDL_LoadFile` and `SDL_GetPathInfo` |
| `OpenURL` | `SDL_OpenURL` |
| `SetExitKey` | Leave the loop when the key is pressed |
| `DrawLineBezier` | `rlDrawSplineBezierCubic` |
| `DrawModelWires` | Nothing yet |
| Touch, gestures, dropped files | SDL events. `examples/core/mouse_gestures.c` has gestures for the mouse. |
| `LoadTextureCubemap` | `examples/models/skybox.c` shows a sky without one |
| VR, automation events, compression, hashes | Nothing |
