# reylib API

<!-- Made by tools/make_api_index.py, do not edit -->

Every function, type and constant, as in the headers. `reylib.h` includes all headers except the optional `reylib_io_` ones.
C++ also has overloads that take `const T&` instead of `const T*`, and the operators in `reylib_operators.h`.
[api.json](api.json) has the same for programs, with examples for each function. If you know raylib, read
[RAYLIB_TO_REYLIB.md](RAYLIB_TO_REYLIB.md) first.

| Header | Functions | Types |
| --- | ---: | ---: |
| [reylib_animation.h](#reylib_animationh) | 7 | 8 |
| [reylib_app.h](#reylib_apph) | 12 | 3 |
| [reylib_audio.h](#reylib_audioh) | 34 | 5 |
| [reylib_camera.h](#reylib_camerah) | 19 | 3 |
| [reylib_collision.h](#reylib_collisionh) | 11 | 0 |
| [reylib_collision_3d.h](#reylib_collision_3dh) | 10 | 1 |
| [reylib_colors.h](#reylib_colorsh) | 12 | 1 |
| [reylib_display.h](#reylib_displayh) | 32 | 1 |
| [reylib_drawing.h](#reylib_drawingh) | 14 | 2 |
| [reylib_geometry_types.h](#reylib_geometry_typesh) | 0 | 12 |
| [reylib_image.h](#reylib_imageh) | 5 | 2 |
| [reylib_image_editing.h](#reylib_image_editingh) | 35 | 0 |
| [reylib_input_gamepad.h](#reylib_input_gamepadh) | 18 | 3 |
| [reylib_input_keyboard.h](#reylib_input_keyboardh) | 16 | 3 |
| [reylib_input_mouse.h](#reylib_input_mouseh) | 16 | 2 |
| [reylib_input_text.h](#reylib_input_texth) | 8 | 0 |
| [reylib_io_audio.h](#reylib_io_audioh) (optional) | 5 | 0 |
| [reylib_io_font.h](#reylib_io_fonth) (optional) | 3 | 0 |
| [reylib_io_image.h](#reylib_io_imageh) (optional) | 6 | 1 |
| [reylib_io_image_save.h](#reylib_io_image_saveh) (optional) | 2 | 0 |
| [reylib_io_model.h](#reylib_io_modelh) (optional) | 3 | 0 |
| [reylib_io_shader.h](#reylib_io_shaderh) (optional) | 3 | 0 |
| [reylib_lights.h](#reylib_lightsh) | 5 | 2 |
| [reylib_math.h](#reylib_mathh) | 139 | 0 |
| [reylib_memory.h](#reylib_memoryh) | 3 | 0 |
| [reylib_mesh_lists.h](#reylib_mesh_listsh) | 9 | 1 |
| [reylib_meshes.h](#reylib_meshesh) | 15 | 5 |
| [reylib_models.h](#reylib_modelsh) | 11 | 4 |
| [reylib_render.h](#reylib_renderh) | 12 | 2 |
| [reylib_shaders.h](#reylib_shadersh) | 14 | 8 |
| [reylib_shapes.h](#reylib_shapesh) | 33 | 0 |
| [reylib_shapes_3d.h](#reylib_shapes_3dh) | 18 | 0 |
| [reylib_text.h](#reylib_texth) | 11 | 3 |
| [reylib_textures.h](#reylib_texturesh) | 7 | 3 |

## reylib_animation.h

```c
// Moves the bones of a model, see reylib_models.h. The GPU bends the meshes, so the vertices never change in CPU memory.
//
//     RLPose pose = rlNewPose(&robot);
//     const RLAnimation* walk = rlFindAnimation(&robot, "Walk");
//
//     rlAnimatePose(&pose, walk, time, true);
//     rlDrawModelPose(&robot, &pose, &place, WHITE);

#define RL_MAX_NAME_LENGTH 64    // In bytes, with the 0 at the end

// Something that can move, and takes everything with it that is attached. Not only what is inside of a character, a wheel is one too.
typedef struct RLBone
{
    char Name[RL_MAX_NAME_LENGTH];
    int32_t Parent;         // What it is attached to, that has to come before it. -1 if there is nothing.
    RLTransform3D Rest;     // Where it is without an animation, from the parent
}RLBone;

// The bones that bend a mesh. RLVertexBones counts in this list.
typedef struct RLSkinBone
{
    uint32_t Bone;          // Position in the Bones of the model
    RLMatrix FromMesh;      // From the vertices in the mesh to the bone
}RLSkinBone;

typedef struct RLSkin
{
    RLSkinBone* Bones;
    uint32_t BoneCount;
}RLSkin;

typedef enum RLAnimationProperty
{
    RLAP_TRANSLATION = 0,   // 3 values for each key
    RLAP_ROTATION,          // 4, a quaternion
    RLAP_SCALE              // 3
}RLAnimationProperty;

typedef enum RLAnimationCurve
{
    RLAC_LINEAR = 0,        // Straight from one key to the next
    RLAC_STEP,              // Stays the same until the next key
    RLAC_CUBIC              // A smooth curve. Each key has the slope before it, the value and the slope after it, so 3 times as many values.
}RLAnimationCurve;

// How one property of a bone changes
typedef struct RLAnimationTrack
{
    uint32_t Bone;
    RLAnimationProperty Property;
    RLAnimationCurve Curve;
    uint32_t KeyCount;
    float* Times;           // In seconds, each one later than the one before it
    float* Values;
}RLAnimationTrack;

typedef struct RLAnimation
{
    char Name[RL_MAX_NAME_LENGTH];
    float Duration;         // In seconds
    RLAnimationTrack* Tracks;
    uint32_t TrackCount;
}RLAnimation;

// Where all bones of a model are. Every character that moves on its own needs one, they can share the model.
typedef struct RLPose
{
    // From the parent of each bone. Can be changed at any time, for example to turn the head after rlAnimatePose. NULL if it could not be created.
    RLTransform3D* Bones;
    uint32_t BoneCount;

    const RLBone* Skeleton; // Belongs to the model, so the pose can not be used after that is destroyed
}RLPose;

// In the pose without an animation. For a model, rlNewPose is simpler.
RLPose rlNewPoseFromBones(const RLBone* bones, uint32_t boneCount);
void rlDestroyPose(RLPose pose);

// Back to the pose without an animation
void rlResetPose(const RLPose* pose);

// Sets all bones to where they are at a time in seconds. Those that the animation does not move are where they are without one.
// With isLooping it starts again after the end, otherwise it stays there. A NULL animation is the same as rlResetPose.
void rlAnimatePose(const RLPose* pose, const RLAnimation* animation, float time, bool isLooping);

// Moves all bones towards another pose of the same model. With an amount of 0 nothing changes, with 1 it becomes the other one.
// To go from walking to running, animate two poses and let the amount grow from 0 to 1.
void rlBlendPose(const RLPose* pose, const RLPose* other, float amount);

// Only one bone and everything that is attached to it, for example to wave with an arm while walking
void rlBlendPoseBranch(const RLPose* pose, const RLPose* other, uint32_t bone, float amount);

// From a bone to the model, to attach something to it. Multiply it with the transform the model is drawn with.
RLMatrix rlGetPoseBoneMatrix(const RLPose* pose, uint32_t bone);
```

## reylib_app.h

```c
// Options for the flags parameter of rlInitApp, combine them with |. To change them later, see rlSetWindowFlags.
typedef enum RLWindowFlags
{
    RLWF_NONE = 0,
    RLWF_RESIZABLE = 1 << 0,
    RLWF_FULLSCREEN = 1 << 1,       // borderless at desktop resolution
    RLWF_UNDECORATED = 1 << 2,
    RLWF_HIDDEN = 1 << 3,
    RLWF_MINIMIZED = 1 << 4,
    RLWF_MAXIMIZED = 1 << 5,
    RLWF_TOPMOST = 1 << 6,
    RLWF_HIGHDPI = 1 << 7,
    RLWF_NO_VSYNC = 1 << 8,         // ignored if the system can only present with vsync
    RLWF_NO_ANTIALIASING = 1 << 9   // hard edges on shapes and turned textures, a little faster
}RLWindowFlags;

// Return true to exit the app
typedef bool(*RLFrameCallback)(void);

// Include SDL3/SDL.h to read the event
typedef void(*RLEventCallback)(const union SDL_Event* event, void* userData);

// Both return false if the app could not start. rlWantExit is then already true, so a game loop will not run.
// With a render callback, rlInitApp runs the whole app and only returns after it has closed.
bool rlInitApp(uint32_t width, uint32_t height, const char* name, uint32_t flags, RLFrameCallback updateCallback, RLFrameCallback renderCallback, RLFrameCallback initCallback, RLFrameCallback shutdownCallback);
bool rlInitAppSimple(uint32_t width, uint32_t height, const char* name, uint32_t flags);

void rlShutdown(void);

void rlBeginFrame(void);
void rlEndFrame(void);

bool rlWantExit(void);

// Called for every SDL event, also those that reylib does not use, for libraries and apps that need more than the input functions.
// reylib has already handled the event then, and the event is only valid during the call.
// Can be set before rlInitApp, NULL turns it off. rlShutdown also does.
void rlSetEventCallback(RLEventCallback callback, void* userData);

// Both are in seconds
double rlGetTime(void);
float rlGetFrameTime(void);

// Waits at the end of each frame, so that there are not more than this many per second. 0 turns it off.
// It does not replace vsync, which already limits an app to the refresh rate of the screen and moves smoother.
void rlSetTargetFPS(uint32_t fps);

void rlWaitTime(double seconds);

// Frames per second, averaged over about half a second
uint32_t rlGetFPS(void);
```

## reylib_audio.h

```c
// Sounds and music. Audio is off until rlInitAudio is called.
//
//  - Without audio everything here can still be called, it is just silent. A game does not have to check for it.
//  - Volume is 1 for unchanged and 0 for silent.
//  - Pitch is 1 for unchanged and 2 for twice as fast and an octave higher.
//  - Pan goes from -1 (left) over 0 (center) to 1 (right).
//  - To load WAV, MP3 and OGG files, see reylib_io_audio.h.
//  - Call these from one thread only. Just loading waves, sounds and music works in any thread.

// Returns false if there is no audio device that can be used
bool rlInitAudio(void);

// Stops everything that plays. Sounds and music stay valid and can be destroyed before or after. rlShutdown also does this.
void rlShutdownAudio(void);
bool rlIsAudioReady(void);

void rlSetMasterVolume(float volume);
float rlGetMasterVolume(void);

// Audio in memory that can be changed. The channels of a frame are next to each other, samples go from -1 to 1.
typedef struct RLWave
{
    float* Samples;             // FrameCount * Channels, allocated with rlMemAlloc
    uint32_t FrameCount;
    uint32_t SampleRate;        // Frames per second, 4000 to 384000
    uint32_t Channels;          // 1 or 2
}RLWave;

// All of these return a wave with NULL Samples on failure. New waves are silent.
RLWave rlNewWave(uint32_t frameCount, uint32_t sampleRate, uint32_t channels);
RLWave rlCopyWave(RLWave wave);
void rlDestroyWave(RLWave wave);

// Audio that is ready to play, for effects
typedef struct RLSound
{
    void* Sound;
    float Length;               // In seconds
}RLSound;

// Copies the wave, so it can be changed or destroyed afterwards. Returns a sound with a NULL Sound on failure.
RLSound rlLoadSoundFromWave(RLWave wave);
void rlDestroySound(RLSound sound);

// One playback of a sound. Voices that have ended can still be used, that does nothing. 0 is never playing.
typedef uint32_t RLVoice;

// The same sound can play several times at once. With more than 64 voices, the oldest one that does not loop is stopped.
RLVoice rlPlaySound(RLSound sound);
RLVoice rlPlaySoundWithOptions(RLSound sound, float volume, float pitch, float pan, bool loop);

// For all voices of the sound
void rlStopSound(RLSound sound);
bool rlIsSoundPlaying(RLSound sound);

void rlStopVoice(RLVoice voice);
void rlPauseVoice(RLVoice voice);
void rlResumeVoice(RLVoice voice);
bool rlIsVoicePlaying(RLVoice voice);    // False while it is paused
void rlSetVoiceVolume(RLVoice voice, float volume);
void rlSetVoicePitch(RLVoice voice, float pitch);
void rlSetVoicePan(RLVoice voice, float pan);

// Where music gets its samples from while it plays, for example a file decoder or a synthesizer.
// The functions are called from the audio thread, but never two at the same time. They must not call reylib.
typedef struct RLAudioSource
{
    void* UserData;
    uint32_t SampleRate;        // 4000 to 384000
    uint32_t Channels;          // 1 or 2
    uint64_t FrameCount;        // 0 if it is not known or has no end

    // Writes up to frameCount frames and returns how many. 0 is the end.
    uint32_t (*Read)(void* userData, float* samples, uint32_t frameCount);

    // Both can be NULL. Without Seek, music can not loop or start again.
    bool (*Seek)(void* userData, uint64_t frame);
    void (*Close)(void* userData);
}RLAudioSource;

// Audio that is read while it plays, so that long music does not need much memory. It does not need an update every frame.
typedef struct RLMusic
{
    void* Music;
    float Length;               // In seconds, 0 if it is not known
}RLMusic;

// Returns music with a NULL Music on failure, then the source is not closed. Otherwise rlDestroyMusic closes it.
RLMusic rlLoadMusicFromSource(const RLAudioSource* source);
void rlDestroyMusic(RLMusic music);

// Begins at the start. Music loops, unless that is turned off.
void rlPlayMusic(RLMusic music);
void rlStopMusic(RLMusic music);
void rlPauseMusic(RLMusic music);
void rlResumeMusic(RLMusic music);
bool rlIsMusicPlaying(RLMusic music);    // False while it is paused
void rlSetMusicLooping(RLMusic music, bool loop);
void rlSetMusicVolume(RLMusic music, float volume);
void rlSetMusicPitch(RLMusic music, float pitch);
void rlSetMusicPan(RLMusic music, float pan);

// In seconds. Seeking only works while the music plays or is paused.
void rlSeekMusic(RLMusic music, float time);
float rlGetMusicTime(RLMusic music);
```

## reylib_camera.h

```c
// A view into a 2d world
typedef struct RLCamera2D
{
    RLPoint2F Target;       // The point in the world to look at
    RLPoint2F Offset;       // Where Target appears on the screen, half the window size centers it
    float Rotation;         // Turns the world clockwise around Target, in degrees
    float Zoom;             // 1 is the original size, 2 is twice as large. At 0 nothing is visible.
}RLCamera2D;

// A camera that changes nothing
#define RLCamera2DIdentity CLITERAL(RLCamera2D){ { 0, 0 }, { 0, 0 }, 0, 1 }

// Everything drawn between these is in world coordinates. The camera also ends with the frame.
// Cameras do not add up, a second rlBeginCamera2D replaces the first.
void rlBeginCamera2D(RLCamera2D camera);
void rlEndCamera2D(void);

RLPoint2F rlGetWorldToScreen2D(RLPoint2F position, RLCamera2D camera);

// Returns the target of the camera if its zoom is 0
RLPoint2F rlGetScreenToWorld2D(RLPoint2F position, RLCamera2D camera);

// The matrix that turns world coordinates into screen coordinates
RLMatrix rlGetCameraMatrix2D(RLCamera2D camera);

typedef enum RLCameraProjection
{
    RLCP_PERSPECTIVE = 0,   // Things look smaller far away
    RLCP_ORTHOGRAPHIC       // Things have the same size at every distance
}RLCameraProjection;

// A view into a 3d world. X goes right, Y up, and Z towards the viewer of a camera that looks along -Z.
// Only Position and Target are needed, everything else has a good value for 0.
typedef struct RLCamera3D
{
    RLPoint3F Position;
    RLPoint3F Target;               // The point in the world to look at
    RLVector3F Up;                  // Tilts the camera. 0 is the Y axis.
    float FieldOfView;              // How much is visible from top to bottom: in degrees, 0 is 45. For orthographic cameras in world units, 0 is 10.
    RLCameraProjection Projection;
    float NearPlane;                // Nothing nearer than this is visible, 0 is 0.05
    float FarPlane;                 // Nothing further away than this is visible, 0 is 4000
}RLCamera3D;

// Everything drawn between these is in the 3d world, and near things hide what is behind them, in any order.
// Draw transparent things last, from the furthest to the nearest, or they hide what is drawn after them.
//
// 2d drawing also works in here, it is on the plane where Z is 0. As Y goes up in 3d, text and textures are upside down there.
// The camera also ends with the frame. Cameras do not add up, the last one of any kind replaces the one before.
void rlBeginCamera3D(const RLCamera3D* camera);
void rlEndCamera3D(void);

// Moves, turns and scales everything that is drawn between these, for example with rlMatrixCompose.
// Only works inside of rlBeginCamera3D and ends with it. A second one replaces the first, multiply matrices to combine them.
void rlBeginTransform3D(const RLMatrix* transform);
void rlEndTransform3D(void);

// Everything that is drawn later appears in front of what is already there, for example for a weapon in first person.
// rlClearBackground does this too.
void rlClearDepth(void);

// X and Y are the position in the window. Z is how far it is in front of the camera, if it is not above 0 the position can not be seen.
RLVector3F rlGetWorldToScreen3D(RLPoint3F position, const RLCamera3D* camera);

// Everything that is under a position in the window, for example under the mouse
RLRay rlGetScreenToWorldRay(RLPoint2F position, const RLCamera3D* camera);

// The same for a view with another size than the window, such as a render target
RLVector3F rlGetWorldToView3D(RLPoint3F position, const RLCamera3D* camera, RLVector2F viewSize);
RLRay rlGetViewToWorldRay(RLPoint2F position, const RLCamera3D* camera, RLVector2F viewSize);

// The matrix that moves the world in front of the camera, and the one that makes it flat. Aspect is width divided by height.
RLMatrix rlGetCameraViewMatrix3D(const RLCamera3D* camera);
RLMatrix rlGetCameraProjectionMatrix3D(const RLCamera3D* camera, float aspect);

// Moves the camera and its target. X is to the right, Y up and Z forward, as the camera sees it.
// With isLevel forward stays level when the camera looks up or down, for walking. Without it the camera flies.
void rlMoveCamera3D(RLCamera3D* camera, RLVector3F distance, bool isLevel);

// Looks around, in degrees. Positive values look right and up. Stops before it turns over.
void rlTurnCamera3D(RLCamera3D* camera, float right, float up);

// Turns the view in the same way, but moves around the target. The distance to it is multiplied by distanceScale, 1 keeps it.
void rlOrbitCamera3D(RLCamera3D* camera, float right, float up, float distanceScale);
```

## reylib_collision.h

```c
// 2d collision checks. Rectangles must not have a negative size.
// Shapes that only touch do not collide, so tiles next to each other do not either.

bool rlCheckCollisionRectangles(RLRectangle2F a, RLRectangle2F b);

// The area where both rectangles overlap, all 0 if they do not
RLRectangle2F rlGetCollisionRectangle(RLRectangle2F a, RLRectangle2F b);

bool rlCheckCollisionCircles(RLPoint2F centerA, float radiusA, RLPoint2F centerB, float radiusB);
bool rlCheckCollisionCircleRectangle(RLPoint2F center, float radius, RLRectangle2F rectangle);
bool rlCheckCollisionCircleLine(RLPoint2F center, float radius, RLPoint2F start, RLPoint2F end);

// Lines that touch or lie on top of each other do collide.
// If they do and collisionPoint is not NULL, it is set to a point that is on both.
bool rlCheckCollisionLines(RLPoint2F startA, RLPoint2F endA, RLPoint2F startB, RLPoint2F endB, RLPoint2F* collisionPoint);

// The left and top edges are part of the rectangle, the right and bottom ones are not.
// So a point is never in two tiles at once.
bool rlCheckCollisionPointRectangle(RLPoint2F point, RLRectangle2F rectangle);
bool rlCheckCollisionPointCircle(RLPoint2F point, RLPoint2F center, float radius);

// The edges are part of the triangle
bool rlCheckCollisionPointTriangle(RLPoint2F point, RLPoint2F a, RLPoint2F b, RLPoint2F c);

// True if the point is no further than maxDistance from the line
bool rlCheckCollisionPointLine(RLPoint2F point, RLPoint2F start, RLPoint2F end, float maxDistance);

// The polygon can have any shape, including dents
bool rlCheckCollisionPointPolygon(RLPoint2F point, const RLPoint2F* points, uint32_t pointCount);
```

## reylib_collision_3d.h

```c
// 3d collision checks. Shapes that only touch do not collide.

bool rlCheckCollisionSpheres(RLPoint3F centerA, float radiusA, RLPoint3F centerB, float radiusB);
bool rlCheckCollisionBoxes(RLBoundingBox a, RLBoundingBox b);
bool rlCheckCollisionSphereBox(RLPoint3F center, float radius, RLBoundingBox box);

// Where a ray first meets something. Everything is 0 if it does not.
typedef struct RLRayCollision
{
    bool Hit;
    float Distance;         // From the start of the ray
    RLPoint3F Point;
    RLVector3F Normal;      // Points straight away from the surface, on the side the ray comes from. Its length is 1.
}RLRayCollision;

// For what is under the mouse, use the ray from rlGetScreenToWorldRay. If several things are hit, the one with the smallest Distance is in front.
// Rays do not have to be normalized. They only go forward, and hit flat things from both sides.

// If the ray starts inside, these give the place where it leaves
RLRayCollision rlGetRayCollisionSphere(RLRay ray, RLPoint3F center, float radius);
RLRayCollision rlGetRayCollisionBox(RLRay ray, RLBoundingBox box);

RLRayCollision rlGetRayCollisionTriangle(RLRay ray, RLPoint3F a, RLPoint3F b, RLPoint3F c);

// The corners go around the edge, and have to be on one plane
RLRayCollision rlGetRayCollisionQuad(RLRay ray, RLPoint3F a, RLPoint3F b, RLPoint3F c, RLPoint3F d);

// A plane without an end. For the ground use the origin and the Y axis.
RLRayCollision rlGetRayCollisionPlane(RLRay ray, RLPoint3F point, RLVector3F normal);

// Checks every triangle of the mesh, so first check a box around it if there are many. Transform is the one it is drawn with, NULL is none.
RLRayCollision rlGetRayCollisionMesh(RLRay ray, RLMeshData data, const RLMatrix* transform);
RLRayCollision rlGetRayCollisionModel(RLRay ray, const RLModelData* data, const RLMatrix* transform);
```

## reylib_colors.h

```c
// Color, 4 components, R8G8B8A8 (32bit)
typedef struct RLColor
{
    unsigned char R;        // Color red value
    unsigned char G;        // Color green value
    unsigned char B;        // Color blue value
    unsigned char A;        // Color alpha value

}RLColor;

uint32_t rlColorToInt(RLColor color);

// The opposite of rlColorToInt, 0xRRGGBBAA. For example rlColorFromInt(0xff8000ff) for orange.
RLColor rlColorFromInt(uint32_t value);

// Red, green, blue and alpha as X, Y, Z and W, from 0 to 1
RLVector4F rlColorToVector(RLColor color);
RLColor rlColorFromVector(RLVector4F color);

// X is the hue from 0 to 360 degrees, Y the saturation and Z the value, both from 0 to 1. The alpha is left out.
RLVector3F rlColorToHSV(RLColor color);
RLColor rlColorFromHSV(float hue, float saturation, float value);

// The same color with another alpha, from 0 to 1
RLColor rlColorAlpha(RLColor color, float alpha);

// Multiplies the colors, what the tint of a texture does
RLColor rlColorTint(RLColor color, RLColor tint);

// From -1 for black to 1 for white, 0 changes nothing. Keeps the alpha.
RLColor rlColorBrightness(RLColor color, float factor);

// From -1 for gray to 1 for the most contrast, 0 changes nothing. Keeps the alpha.
RLColor rlColorContrast(RLColor color, float contrast);

// From start at 0 to end at 1
RLColor rlColorLerp(RLColor start, RLColor end, float amount);

// What it looks like when a color is drawn on top of the background
RLColor rlColorAlphaBlend(RLColor background, RLColor color);

// Some Basic Colors
// NOTE: Custom raylib color palette for amazing visuals on WHITE background
#define LIGHTGRAY CLITERAL(RLColor){ 200, 200, 200, 255 }    // Light Gray
#define GRAY CLITERAL(RLColor){ 130, 130, 130, 255 }    // Gray
#define DARKGRAY CLITERAL(RLColor){ 80, 80, 80, 255 }    // Dark Gray
#define YELLOW CLITERAL(RLColor){ 253, 249, 0, 255 }    // Yellow
#define GOLD CLITERAL(RLColor){ 255, 203, 0, 255 }    // Gold
#define ORANGE CLITERAL(RLColor){ 255, 161, 0, 255 }    // Orange
#define PINK CLITERAL(RLColor){ 255, 109, 194, 255 }    // Pink
#define RED CLITERAL(RLColor){ 230, 41, 55, 255 }    // Red
#define MAROON CLITERAL(RLColor){ 190, 33, 55, 255 }    // Maroon
#define GREEN CLITERAL(RLColor){ 0, 228, 48, 255 }    // Green
#define LIME CLITERAL(RLColor){ 0, 158, 47, 255 }    // Lime
#define DARKGREEN CLITERAL(RLColor){ 0, 117, 44, 255 }    // Dark Green
#define SKYBLUE CLITERAL(RLColor){ 102, 191, 255, 255 }    // Sky Blue
#define BLUE CLITERAL(RLColor){ 0, 121, 241, 255 }    // Blue
#define DARKBLUE CLITERAL(RLColor){ 0, 82, 172, 255 }    // Dark Blue
#define PURPLE CLITERAL(RLColor){ 200, 122, 255, 255 }    // Purple
#define VIOLET CLITERAL(RLColor){ 135, 60, 190, 255 }    // Violet
#define DARKPURPLE CLITERAL(RLColor){ 112, 31, 126, 255 }    // Dark Purple
#define BEIGE CLITERAL(RLColor){ 211, 176, 131, 255 }    // Beige
#define BROWN CLITERAL(RLColor){ 127, 106, 79, 255 }    // Brown
#define DARKBROWN CLITERAL(RLColor){ 76, 63, 47, 255 }    // Dark Brown

#define WHITE CLITERAL(RLColor){ 255, 255, 255, 255 }    // White
#define BLACK CLITERAL(RLColor){ 0, 0, 0, 255 }    // Black
#define BLANK CLITERAL(RLColor){ 0, 0, 0, 0 }    // Blank (Transparent)
#define MAGENTA CLITERAL(RLColor){ 255, 0, 255, 255 }    // Magenta
#define RAYWHITE CLITERAL(RLColor){ 245, 245, 245, 255 }    // My own White (raylib logo)
```

## reylib_display.h

```c
// All of these need a running app, before rlInitApp and after rlShutdown they do nothing.
// Changes are requests to the system. It can refuse them or, on a phone for example, not have them at all.

bool rlIsWindowReady(void);

// In the same coordinates as drawing and the mouse
RLVector2F rlGetWindowSize(void);
RLPoint2F rlGetWindowPosition(void);

// True for one frame
bool rlWasWindowMoved(void);
bool rlWasWindowResized(void);

// The size in pixels, which is larger than rlGetWindowSize on some screens if the app started with RLWF_HIGHDPI.
// Use it for a render target that has to be as sharp as the window.
RLVector2F rlGetWindowPixelSize(void);

// How much larger the user wants things to be on this monitor, for example 1.5 for 150%
float rlGetWindowScale(void);

// The size is without the border. Both are ignored while the window is fullscreen or maximized.
void rlSetWindowSize(RLVector2F size);
void rlSetWindowPosition(RLPoint2F position);

// How small and large the user can make the window. 0 is no limit.
void rlSetWindowSizeLimits(RLVector2F smallest, RLVector2F largest);

void rlSetWindowTitle(const char* title);

// From 0, which can not be seen, to 1
void rlSetWindowOpacity(float opacity);

// The image can be destroyed after this. Returns false if it could not be used.
bool rlSetWindowIcon(RLImage image);

// The same icon in several sizes, the first one is for a scale of 100%. The system picks the one that fits best.
bool rlSetWindowIcons(const RLImage* images, uint32_t count);

// The RLWF_ flags as they are now, also when the user changed them
uint32_t rlGetWindowFlags(void);

// Turns flags on or off, combine them with |. The others stay as they are.
// RLWF_HIGHDPI and RLWF_NO_ANTIALIASING can only be chosen when the app starts.
void rlSetWindowFlags(uint32_t flags, bool enabled);

// Fullscreen is borderless at the resolution of the desktop. For a fixed resolution, draw to a render target.
void rlToggleFullscreen(void);
bool rlIsWindowFullscreen(void);

// Only a window with RLWF_RESIZABLE can be maximized
void rlMaximizeWindow(void);
void rlMinimizeWindow(void);
void rlRestoreWindow(void);
bool rlIsWindowMaximized(void);
bool rlIsWindowMinimized(void);
bool rlIsWindowHidden(void);

// The window that gets the keyboard input. Systems often do not let an app take it from another one.
void rlFocusWindow(void);
bool rlIsWindowFocused(void);

// When on, rlEndFrame waits until there is input or another event. For tools that only change when they are used.
// Games need it off, as nothing moves while waiting.
void rlSetEventWaiting(bool enabled);

// The SDL_Window*, for everything in SDL that reylib has no function for
void* rlGetWindowHandle(void);

typedef struct RLMonitor
{
    const char* Name;           // Valid until the monitor is disconnected

    RLRectangle2F Bounds;       // In the same coordinates as rlSetWindowPosition
    RLRectangle2F UsableArea;   // Without the taskbar, menu bar or dock

    RLVector2F PixelSize;       // The resolution
    float RefreshRate;          // In Hz, 0 if it is not known
    float Scale;                // See rlGetWindowScale
}RLMonitor;

// Monitors are numbered from 0, which is the main one. The numbers can change when one is connected or disconnected.
uint32_t rlGetMonitorCount(void);

// Empty if there is no such monitor
RLMonitor rlGetMonitor(uint32_t monitor);

// The monitor that most of the window is on
uint32_t rlGetWindowMonitor(void);

// Centers the window on a monitor. A fullscreen window fills that monitor instead.
void rlSetWindowMonitor(uint32_t monitor);
```

## reylib_drawing.h

```c
// Clear the current render target with a color.
// color: The color to clear.
void rlClearBackground(RLColor color);

// Draw a filled colored rectangle.
// rectangle: The bounding rectangle to draws.
// color: The fill color.
void rlDrawRectangle(RLRectangle2F rectangle, RLColor color);

// Draw a solid rectangle relative to a specific point. The rectangle X,Y origin will be added to the provided point.
// rectangle: The relative rectangle to draw.
// point: The point to draw the rectangle at.
// color: The fill color.
void rlDrawRectangleAtPosition(RLRectangle2F rectangle, RLPoint2F point, RLColor color);

// Draw an entire texture to a destination rectangle in the render target.
// texture: Texture to draw.
// destRect: The destination rect to fit the texture too.
// tint: A color to tint the texture with.
void rlDrawTexture(RLTexture texture, RLRectangle2F destRect, RLColor tint);

// Draws part of a texture to a destination rectangle in the render target.
// texture: Texture to draw.
// sourceRect: The local source rect that defines the part of the texture to draw from.
// destRect: The destination rect to fit the texture too.
// tint: A color to tint the texture with.
void rlDrawTextureRect(RLTexture texture, RLRectangle2F sourceRect, RLRectangle2F destRect, RLColor tint);

// Draws an entire texture at a location in the render target at its original size.
// texture: Texture to draw.
// point: The locationt to draw the texture at (upper left as origin).
// tint: A color to tint the texture with.
void rlDrawTextureAtPosition(RLTexture texture, RLPoint2F point, RLColor tint);

// Draws part of a texture at a location in the render target at its original size.
// texture: Texture to draw.
// sourceRect: The local source rect that defines the part of the texture to draw from.
// point: The locationt to draw the texture at (upper left as origin).
// tint: A color to tint the texture with.
void rlDrawTextureRectAtPosition(RLTexture texture, RLRectangle2F sourceRect, RLPoint2F point, RLColor tint);

// Draws an entire texture at a location, rotation, and scale in the render target.
// texture: Texture to draw.
// transform: The location of the upper left corner before rotation, clockwise rotation in degrees, and scale. A negative scale flips the texture in place.
// center: The point to rotate around, relative to the upper left corner (at destination scale). It does not move the texture.
// tint: A color to tint the texture with.
void rlDrawTextureAtTransform(RLTexture texture, RLTransform2D transform, RLPoint2F center, RLColor tint);

// Draws part of a texture to a destination rectangle in the render target at a location, rotation, and scale in the render target.
// texture: Texture to draw.
// sourceRect: The local source rect that defines the part of the texture to draw from.
// transform: The location of the upper left corner before rotation, clockwise rotation in degrees, and scale. A negative scale flips the texture in place.
// center: The point to rotate around, relative to the upper left corner (at destination scale). It does not move the texture.
// tint: A color to tint the texture with.
void rlDrawTextureRectAtTransform(RLTexture texture, RLRectangle2F sourceRect, RLTransform2D transform, RLPoint2F center, RLColor tint);

// The parts along the edges of a texture that keep their size, in pixels
typedef struct RLBorder
{
    float Left, Top, Right, Bottom;
}RLBorder;

// Draws a panel or button of any size. The corners keep their size, the edges are stretched along the side and the middle fills the rest.
// With a border of 0 at the top and bottom, or left and right, it is stretched in three parts in one direction.
// texture: Texture to draw.
// sourceRect: The local source rect that defines the part of the texture to draw from.
// border: The size of the edges. They are made smaller if the destination has no room for them.
// destRect: The destination rect to fill.
// tint: A color to tint the texture with.
void rlDrawTextureNinePatch(RLTexture texture, RLRectangle2F sourceRect, RLBorder border, RLRectangle2F destRect, RLColor tint);

// A corner of a triangle for rlDrawTriangles
typedef struct RLVertex2D
{
    RLPoint2F Position;
    RLVector2F TexCoord;        // 0, 0 is the upper left corner of the texture and 1, 1 the lower right one
    RLColor Color;
}RLVertex2D;

// Draws any number of triangles in one call, for user interfaces, particles, bent textures and other shapes of your own.
// texture: Texture to draw, or NULL for plain colors.
// vertices: The corners. The color of each tints the texture, and blends into those of the other corners.
// vertexCount: The number of vertices.
// indices: Three for each triangle, in any order. They are positions in the vertices, nothing is drawn if one is too large.
// indexCount: The number of indices, not of triangles.
void rlDrawTriangles(const RLTexture* texture, const RLVertex2D* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount);

// Billboards are textures in the 3d world that turn to the camera, for trees, characters, smoke and labels.
// They only draw between rlBeginCamera3D and rlEndCamera3D. What is fully transparent does not hide anything,
// but where the texture is only partly transparent, billboards have to be drawn from the furthest to the nearest.

// Draws an entire texture that always faces the camera. The width follows from the shape of the texture.
// texture: Texture to draw.
// center: The place of the middle of the texture in the world.
// height: The height in the world.
// tint: A color to tint the texture with.
void rlDrawBillboard(RLTexture texture, RLPoint3F center, float height, RLColor tint);

// Draws part of a texture that always faces the camera.
// texture: Texture to draw.
// sourceRect: The local source rect that defines the part of the texture to draw from. A negative width or height flips it.
// center: The place of the middle of the texture in the world.
// size: The size in the world.
// tint: A color to tint the texture with.
void rlDrawBillboardRect(RLTexture texture, RLRectangle2F sourceRect, RLPoint3F center, RLVector2F size, RLColor tint);

// Draws part of a texture that can stay upright and rotate.
// texture: Texture to draw.
// sourceRect: The local source rect that defines the part of the texture to draw from. A negative width or height flips it.
// position: The place of the pivot in the world.
// size: The size in the world.
// up: The direction of the upper edge. With the Y axis it stays upright like a tree, even if the camera looks down. 0 always faces the camera.
// pivot: The point of the texture that is at the position. 0, 0 is the upper left corner, 1, 1 the lower right one, and 0.5, 1 the middle of the lower edge.
// rotation: Clockwise rotation around the pivot in degrees.
// tint: A color to tint the texture with.
void rlDrawBillboardRotated(RLTexture texture, RLRectangle2F sourceRect, RLPoint3F position, RLVector2F size, RLVector3F up, RLVector2F pivot, float rotation, RLColor tint);
```

## reylib_geometry_types.h

```c
// These structures have no C++ constructors on purpose. With one, MSVC returns the structure from a function
// differently than C does, and C++ callers would read garbage from the C library. Use { } to initialize them.

// 2d Vector that uses floats
typedef struct RLVector2F
{
    float X;
    float Y;
}RLVector2F;

typedef RLVector2F RLPoint2F;

#define RLVector2FZeros CLITERAL(RLVector2F){ 0, 0 }
#define RLVector2FOnes CLITERAL(RLVector2F){ 1, 1 }
#define RLVector2FUnitX CLITERAL(RLVector2F){ 1, 0 }
#define RLVector2FUnitY CLITERAL(RLVector2F){ 0, 1 }

#define RLPoint2FZeros CLITERAL(RLPoint2F){ 0, 0 }

// 3d Vector that uses floats
typedef struct RLVector3F
{
    float X;
    float Y;
    float Z;
}RLVector3F;

typedef RLVector3F RLPoint3F;

#define RLVector3FZeros CLITERAL(RLVector3F){ 0, 0, 0 }
#define RLVector3FOnes CLITERAL(RLVector3F){ 1, 1, 1 }
#define RLVector3FUnitX CLITERAL(RLVector3F){ 1, 0, 0 }
#define RLVector3FUnitY CLITERAL(RLVector3F){ 0, 1, 0 }
#define RLVector3FUnitZ CLITERAL(RLVector3F){ 0, 0, 1 }

// 4d Vector that uses floats
typedef struct RLVector4F
{
    float X;
    float Y;
    float Z;
    float W;
}RLVector4F;

#define RLVector4FZeros CLITERAL(RLVector4F){ 0, 0, 0, 0 }
#define RLVector4FOnes CLITERAL(RLVector4F){ 1, 1, 1, 1 }

// A 3d rotation. W is the real part.
typedef struct RLQuaternion
{
    float X;
    float Y;
    float Z;
    float W;
}RLQuaternion;

#define RLQuaternionIdentity CLITERAL(RLQuaternion){ 0, 0, 0, 1 }

// 4 x 4 matrix, stored one column after another, the way shaders expect it: M[column * 4 + row].
// It transforms column vectors, so the translation is in M[12], M[13] and M[14].
typedef struct RLMatrix
{
    float M[16];
}RLMatrix;

#define RLMatrixIdentity CLITERAL(RLMatrix){ { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } }

// A half-line in 3d. Direction has a length of 1.
typedef struct RLRay
{
    RLPoint3F Position;
    RLVector3F Direction;
}RLRay;

// A 3d box that is not rotated. Min has the smallest value along each axis.
typedef struct RLBoundingBox
{
    RLPoint3F Min;
    RLPoint3F Max;
}RLBoundingBox;

// 2d Rectangle that uses floats
typedef struct RLRectangle2F
{
    float X, Y, Width, Height;
}RLRectangle2F;

#define RLRectangle2FZeroes CLITERAL(RLRectangle2F){ 0, 0, 0, 0 }

typedef struct RLTransform2D
{
    RLPoint2F Translation;
    float Rotation;
    RLVector2F Scale;

}RLTransform2D;

#define RLTransform2DIdentity CLITERAL(RLTransform2D){ { 0, 0 }, 0, { 1, 1 } }

// The scale comes first, then the rotation and the translation. rlTransform3DToMatrix makes a matrix of it.
typedef struct RLTransform3D
{
    RLPoint3F Translation;
    RLQuaternion Rotation;
    RLVector3F Scale;
}RLTransform3D;

#define RLTransform3DIdentity CLITERAL(RLTransform3D){ { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }
```

## reylib_image.h

```c
// How the bytes of a pixel are laid out in memory, 8 bits per channel
typedef enum RLPixelFormat
{
    RLPF_NONE = 0,
    RLPF_GRAY8,             // 1 byte, gray
    RLPF_GRAY_ALPHA8,       // 2 bytes, gray then alpha
    RLPF_RGB8,              // 3 bytes, red, green, blue
    RLPF_RGBA8              // 4 bytes, red, green, blue, alpha
}RLPixelFormat;

// Pixels in CPU memory, rows from top to bottom with no padding between them.
// Pixels has to come from rlMemAlloc, rlDestroyImage frees it. It is NULL in an image that failed to load.
typedef struct RLImage
{
    void* Pixels;

    uint32_t Width;
    uint32_t Height;

    RLPixelFormat Format;
}RLImage;

// To load images from files, see reylib_io_image.h
RLImage rlNewImage(uint32_t width, uint32_t height, bool hasAlpha, RLColor background);

void rlDestroyImage(RLImage image);

// One pixel, from the top left. Outside of the image, get returns BLANK and set does nothing.
// Images without alpha are opaque, and images without colors keep only how bright the color is.
RLColor rlGetImagePixel(RLImage image, uint32_t x, uint32_t y);
void rlSetImagePixel(RLImage image, uint32_t x, uint32_t y, RLColor color);

// The size of one pixel in bytes
uint32_t rlGetPixelFormatSize(RLPixelFormat format);
```

## reylib_image_editing.h

```c
// Makes and changes images in CPU memory. Nothing here needs a window. To draw to an image, see rlBeginImage in reylib_render.h.
//
//  - Functions that return an image make a new one. Its Pixels are NULL on failure. Destroy it with rlDestroyImage.
//  - Functions that take a pointer to an image can change its size or format. What returns false has changed nothing.
//  - What is transparent does not show its hidden color at the edges when an image is resized, rotated or blurred.
//
// Copies

RLImage rlCopyImage(RLImage image);

// Areas are rounded to whole pixels. What is outside of the image is left out, and there has to be something left.
RLImage rlCopyImageArea(RLImage image, RLRectangle2F area);

// One channel as a gray image: 0 is red, 1 green, 2 blue and 3 alpha
RLImage rlCopyImageChannel(RLImage image, uint32_t channel);

// New images

// Just large enough for the text, with a transparent background. A NULL font is the built-in one.
RLImage rlNewImageText(const RLFont* font, const char* text, float size, RLColor color);

// Changes along the direction, from one side of the image to the other. 0 degrees is to the right, 90 is down.
RLImage rlNewImageGradient(uint32_t width, uint32_t height, float direction, RLColor start, RLColor end);

// From the middle to the nearest sides. Solid is how much of that has only the inner color, from 0 to 1.
RLImage rlNewImageGradientRadial(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer);

// The same with rectangles instead of circles, so that it reaches all sides
RLImage rlNewImageGradientSquare(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer);

// First is the color in the upper left corner
RLImage rlNewImageChecked(uint32_t width, uint32_t height, uint32_t checkWidth, uint32_t checkHeight, RLColor first, RLColor second);

// These are gray, rlConvertImage gives them colors to draw with. The same seed makes the same image, also on other systems.

// Single pixels that are black or white. Amount is how many are white, from 0 to 1.
RLImage rlNewImageWhiteNoise(uint32_t width, uint32_t height, float amount, uint32_t seed);

// Soft hills and valleys, for clouds and landscapes. HillSize is about how large they are, in pixels.
// An image with another offset continues the first one, for example { width, 0 } is what comes to the right of it.
RLImage rlNewImagePerlinNoise(uint32_t width, uint32_t height, RLPoint2F offset, float hillSize, uint32_t seed);

// Like the cells of a plant: black in the middle of each, and lighter towards the next. CellSize is in pixels.
RLImage rlNewImageCellular(uint32_t width, uint32_t height, uint32_t cellSize, uint32_t seed);

// Size and format

bool rlConvertImage(RLImage* image, RLPixelFormat format);

// Smooth, for photos and for making anything smaller
bool rlResizeImage(RLImage* image, uint32_t width, uint32_t height);

// Keeps hard pixels, for pixel art
bool rlResizeImageNearest(RLImage* image, uint32_t width, uint32_t height);

// Changes the size of the image but not of the picture in it, whose upper left corner goes to x and y.
// What is outside is cut off, and the background fills the rest.
bool rlResizeImageCanvas(RLImage* image, uint32_t width, uint32_t height, int32_t x, int32_t y, RLColor background);

// Keeps only the area, see rlCopyImageArea
bool rlCropImage(RLImage* image, RLRectangle2F area);

// Removes the transparent border. Everything with an alpha of at most threshold counts as transparent.
bool rlCropImageBorder(RLImage* image, uint8_t threshold);

// What is inside of that border. Width and height are 0 if nothing is.
RLRectangle2F rlGetImageVisibleArea(RLImage image, uint8_t threshold);

// Clockwise around the middle, in degrees. The image grows to fit, and the background fills the corners.
bool rlRotateImage(RLImage* image, float rotation, RLColor background);

// By 90 degrees, without any loss
bool rlRotateImageRight(RLImage* image);
bool rlRotateImageLeft(RLImage* image);

void rlFlipImageHorizontal(RLImage image);    // Left and right change places
void rlFlipImageVertical(RLImage image);

// Colors

// These do to all pixels what the functions in reylib_colors.h do to one
void rlTintImage(RLImage image, RLColor tint);
void rlBrightenImage(RLImage image, float factor);
void rlContrastImage(RLImage image, float contrast);

void rlInvertImage(RLImage image);    // Keeps the alpha

// Only where the color and the alpha are exactly the same
void rlReplaceImageColor(RLImage image, RLColor color, RLColor replacement);

// Leaves fewer colors, and mixes pixels of them so that it does not show as much. Each channel gets from 1 to 8 bits,
// the image keeps its format. For example 5, 6, 5 and 8 is for 16 bit colors.
bool rlDitherImage(RLImage image, uint32_t redBits, uint32_t greenBits, uint32_t blueBits, uint32_t alphaBits);

// Finds the different colors, in the order they appear, and returns how many there are. Stops when there is no more room.
uint32_t rlGetImagePalette(RLImage image, RLColor* colors, uint32_t maxCount);

// Transparency

// Where the mask is black the image becomes transparent, and where it is white it stays. They have to be equally large.
// Images without alpha get one.
bool rlMaskImage(RLImage* image, RLImage mask);

// Everything with an alpha of at most threshold gets the color
void rlReplaceImageTransparency(RLImage image, RLColor color, uint8_t threshold);

// For other programs that need the colors multiplied by the alpha. Textures of reylib do that on their own.
void rlPremultiplyImage(RLImage image);

// Filters

// Radius is about how many pixels the colors spread
bool rlBlurImage(RLImage image, float radius);

// Every pixel becomes the sum of those around it, each times a number of the kernel. That has size rows of size numbers,
// from the top left, and size has to be odd. For example 0, -1, 0, -1, 5, -1, 0, -1, 0 sharpens. Keeps the alpha.
bool rlFilterImage(RLImage image, const float* kernel, uint32_t size);
```

## reylib_input_gamepad.h

```c
// Gamepads are numbered from 0. A number stays with its gamepad until that is disconnected.
#define RL_MAX_GAMEPADS 8

// The buttons are named after their place, because their labels differ. The south button is A on an Xbox gamepad,
// Cross on a PlayStation one and B on a Nintendo one. Use rlGetGamepadButtonName to show the right name.
typedef enum RLGamepadButton
{
    RLGB_NONE = 0,

    RLGB_SOUTH,
    RLGB_EAST,
    RLGB_WEST,
    RLGB_NORTH,
    RLGB_BACK,                  // Also called View, Select, Share or Minus
    RLGB_GUIDE,                 // The logo in the middle, often used by the system
    RLGB_START,                 // Also called Menu, Options or Plus
    RLGB_LEFT_STICK,            // Pressing the stick down
    RLGB_RIGHT_STICK,
    RLGB_LEFT_SHOULDER,
    RLGB_RIGHT_SHOULDER,
    RLGB_DPAD_UP,
    RLGB_DPAD_DOWN,
    RLGB_DPAD_LEFT,
    RLGB_DPAD_RIGHT,
    RLGB_MISC1,                 // Only on some gamepads, such as a share or microphone button
    RLGB_RIGHT_PADDLE1,
    RLGB_LEFT_PADDLE1,
    RLGB_RIGHT_PADDLE2,
    RLGB_LEFT_PADDLE2,
    RLGB_TOUCHPAD,              // Pressing the touchpad down
    RLGB_MISC2,
    RLGB_MISC3,
    RLGB_MISC4,
    RLGB_MISC5,
    RLGB_MISC6,

    // The triggers as buttons, down when they are pulled about halfway. For how far, use rlGetGamepadAxis.
    RLGB_LEFT_TRIGGER,
    RLGB_RIGHT_TRIGGER,

    RLGB_MAX
}RLGamepadButton;

typedef enum RLGamepadAxis
{
    RLGA_LEFT_X = 0,
    RLGA_LEFT_Y,
    RLGA_RIGHT_X,
    RLGA_RIGHT_Y,
    RLGA_LEFT_TRIGGER,
    RLGA_RIGHT_TRIGGER,

    RLGA_MAX
}RLGamepadAxis;

typedef enum RLGamepadStick
{
    RLGS_LEFT = 0,
    RLGS_RIGHT
}RLGamepadStick;

// Gamepads are off until this is called. Without it, the functions below act as if none is connected.
// Those that are already connected can be used right after it. rlShutdown also shuts them down.
// Looking for gamepads can take a quarter of a second, so call it while the game loads.
bool rlInitGamepads(void);
void rlShutdownGamepads(void);
bool rlAreGamepadsReady(void);

bool rlIsGamepadAvailable(uint32_t gamepad);

// True for one frame, for example to pause the game when a gamepad runs out of battery
bool rlWasGamepadConnected(uint32_t gamepad);
bool rlWasGamepadDisconnected(uint32_t gamepad);

// Empty if there is no such gamepad
const char* rlGetGamepadName(uint32_t gamepad);

// Pressed and released are true for one frame, even if the button did both within it.
// Disconnecting a gamepad releases its buttons.
bool rlIsGamepadButtonDown(uint32_t gamepad, RLGamepadButton button);
bool rlIsGamepadButtonUp(uint32_t gamepad, RLGamepadButton button);
bool rlIsGamepadButtonPressed(uint32_t gamepad, RLGamepadButton button);
bool rlIsGamepadButtonReleased(uint32_t gamepad, RLGamepadButton button);

// The last button that was pressed this frame, or RLGB_NONE. For screens that let the player choose the buttons.
RLGamepadButton rlGetGamepadButtonPressed(uint32_t gamepad);

// What is written on the button of this gamepad, for example "A" or "Cross"
const char* rlGetGamepadButtonName(uint32_t gamepad, RLGamepadButton button);

// The position of a stick, with a length of at most 1. Y is positive downwards, like when drawing.
// Sticks do not rest exactly in the middle, so small movements inside the dead zone are ignored.
RLVector2F rlGetGamepadStick(uint32_t gamepad, RLGamepadStick stick);

// From 0 to less than 1, 0.2 if it is not set. Applies to all gamepads.
void rlSetGamepadDeadZone(float deadZone);

// One axis without a dead zone, from -1 to 1 for the sticks and from 0 to 1 for the triggers
float rlGetGamepadAxis(uint32_t gamepad, RLGamepadAxis axis);

// Both strengths are from 0 to 1. low is the heavy motor, high the light one. A new call replaces the last one.
// Returns false if the gamepad can not vibrate.
bool rlSetGamepadVibration(uint32_t gamepad, float low, float high, float seconds);

// Adds support for unusual gamepads, from text in the format of SDL_GameControllerDB with one gamepad on each line.
// Lines for other systems, or without a platform, are skipped. Call it after rlInitGamepads. Returns how many were added.
uint32_t rlAddGamepadMappings(const char* mappings);
```

## reylib_input_keyboard.h

```c
enum RLKeyboardPhysicalKey:
    RLPK_UNKNOWN RLPK_A RLPK_B RLPK_C RLPK_D RLPK_E RLPK_F RLPK_G RLPK_H RLPK_I RLPK_J RLPK_K RLPK_L RLPK_M RLPK_N RLPK_O RLPK_P
    RLPK_Q RLPK_R RLPK_S RLPK_T RLPK_U RLPK_V RLPK_W RLPK_X RLPK_Y RLPK_Z RLPK_1 RLPK_2 RLPK_3 RLPK_4 RLPK_5 RLPK_6 RLPK_7 RLPK_8
    RLPK_9 RLPK_0 RLPK_RETURN RLPK_ESCAPE RLPK_BACKSPACE RLPK_TAB RLPK_SPACE RLPK_MINUS RLPK_EQUALS RLPK_LEFTBRACKET
    RLPK_RIGHTBRACKET RLPK_BACKSLASH RLPK_NONUSHASH RLPK_SEMICOLON RLPK_APOSTROPHE RLPK_GRAVE RLPK_COMMA RLPK_PERIOD RLPK_SLASH
    RLPK_CAPSLOCK RLPK_F1 RLPK_F2 RLPK_F3 RLPK_F4 RLPK_F5 RLPK_F6 RLPK_F7 RLPK_F8 RLPK_F9 RLPK_F10 RLPK_F11 RLPK_F12
    RLPK_PRINTSCREEN RLPK_SCROLLLOCK RLPK_PAUSE RLPK_INSERT RLPK_HOME RLPK_PAGEUP RLPK_DELETE RLPK_END RLPK_PAGEDOWN RLPK_RIGHT
    RLPK_LEFT RLPK_DOWN RLPK_UP RLPK_NUMLOCKCLEAR RLPK_KP_DIVIDE RLPK_KP_MULTIPLY RLPK_KP_MINUS RLPK_KP_PLUS RLPK_KP_ENTER
    RLPK_KP_1 RLPK_KP_2 RLPK_KP_3 RLPK_KP_4 RLPK_KP_5 RLPK_KP_6 RLPK_KP_7 RLPK_KP_8 RLPK_KP_9 RLPK_KP_0 RLPK_KP_PERIOD
    RLPK_NONUSBACKSLASH RLPK_APPLICATION RLPK_POWER RLPK_KP_EQUALS RLPK_F13 RLPK_F14 RLPK_F15 RLPK_F16 RLPK_F17 RLPK_F18 RLPK_F19
    RLPK_F20 RLPK_F21 RLPK_F22 RLPK_F23 RLPK_F24 RLPK_EXECUTE RLPK_HELP RLPK_MENU RLPK_SELECT RLPK_STOP RLPK_AGAIN RLPK_UNDO
    RLPK_CUT RLPK_COPY RLPK_PASTE RLPK_FIND RLPK_MUTE RLPK_VOLUMEUP RLPK_VOLUMEDOWN RLPK_KP_COMMA RLPK_KP_EQUALSAS400
    RLPK_INTERNATIONAL1 RLPK_INTERNATIONAL2 RLPK_INTERNATIONAL3 RLPK_INTERNATIONAL4 RLPK_INTERNATIONAL5 RLPK_INTERNATIONAL6
    RLPK_INTERNATIONAL7 RLPK_INTERNATIONAL8 RLPK_INTERNATIONAL9 RLPK_LANG1 RLPK_LANG2 RLPK_LANG3 RLPK_LANG4 RLPK_LANG5 RLPK_LANG6
    RLPK_LANG7 RLPK_LANG8 RLPK_LANG9 RLPK_ALTERASE RLPK_SYSREQ RLPK_CANCEL RLPK_CLEAR RLPK_PRIOR RLPK_RETURN2 RLPK_SEPARATOR
    RLPK_OUT RLPK_OPER RLPK_CLEARAGAIN RLPK_CRSEL RLPK_EXSEL RLPK_KP_00 RLPK_KP_000 RLPK_THOUSANDSSEPARATOR RLPK_DECIMALSEPARATOR
    RLPK_CURRENCYUNIT RLPK_CURRENCYSUBUNIT RLPK_KP_LEFTPAREN RLPK_KP_RIGHTPAREN RLPK_KP_LEFTBRACE RLPK_KP_RIGHTBRACE RLPK_KP_TAB
    RLPK_KP_BACKSPACE RLPK_KP_A RLPK_KP_B RLPK_KP_C RLPK_KP_D RLPK_KP_E RLPK_KP_F RLPK_KP_XOR RLPK_KP_POWER RLPK_KP_PERCENT
    RLPK_KP_LESS RLPK_KP_GREATER RLPK_KP_AMPERSAND RLPK_KP_DBLAMPERSAND RLPK_KP_VERTICALBAR RLPK_KP_DBLVERTICALBAR RLPK_KP_COLON
    RLPK_KP_HASH RLPK_KP_SPACE RLPK_KP_AT RLPK_KP_EXCLAM RLPK_KP_MEMSTORE RLPK_KP_MEMRECALL RLPK_KP_MEMCLEAR RLPK_KP_MEMADD
    RLPK_KP_MEMSUBTRACT RLPK_KP_MEMMULTIPLY RLPK_KP_MEMDIVIDE RLPK_KP_PLUSMINUS RLPK_KP_CLEAR RLPK_KP_CLEARENTRY RLPK_KP_BINARY
    RLPK_KP_OCTAL RLPK_KP_DECIMAL RLPK_KP_HEXADECIMAL RLPK_LCTRL RLPK_LSHIFT RLPK_LALT RLPK_LGUI RLPK_RCTRL RLPK_RSHIFT RLPK_RALT
    RLPK_RGUI RLPK_MODE RLPK_SLEEP RLPK_WAKE RLPK_CHANNEL_INCREMENT RLPK_CHANNEL_DECREMENT RLPK_MEDIA_PLAY RLPK_MEDIA_PAUSE
    RLPK_MEDIA_RECORD RLPK_MEDIA_FAST_FORWARD RLPK_MEDIA_REWIND RLPK_MEDIA_NEXT_TRACK RLPK_MEDIA_PREVIOUS_TRACK RLPK_MEDIA_STOP
    RLPK_MEDIA_EJECT RLPK_MEDIA_PLAY_PAUSE RLPK_MEDIA_SELECT RLPK_AC_NEW RLPK_AC_OPEN RLPK_AC_CLOSE RLPK_AC_EXIT RLPK_AC_SAVE
    RLPK_AC_PRINT RLPK_AC_PROPERTIES RLPK_AC_SEARCH RLPK_AC_HOME RLPK_AC_BACK RLPK_AC_FORWARD RLPK_AC_STOP RLPK_AC_REFRESH
    RLPK_AC_BOOKMARKS RLPK_SOFTLEFT RLPK_SOFTRIGHT RLPK_CALL RLPK_ENDCALL RLPK_MAX

enum RLKeyboardLogicalKey:
    RLVK_UNKNOWN RLVK_RETURN RLVK_ESCAPE RLVK_BACKSPACE RLVK_TAB RLVK_SPACE RLVK_EXCLAIM RLVK_DBLAPOSTROPHE RLVK_HASH RLVK_DOLLAR
    RLVK_PERCENT RLVK_AMPERSAND RLVK_APOSTROPHE RLVK_LEFTPAREN RLVK_RIGHTPAREN RLVK_ASTERISK RLVK_PLUS RLVK_COMMA RLVK_MINUS
    RLVK_PERIOD RLVK_SLASH RLVK_0 RLVK_1 RLVK_2 RLVK_3 RLVK_4 RLVK_5 RLVK_6 RLVK_7 RLVK_8 RLVK_9 RLVK_COLON RLVK_SEMICOLON
    RLVK_LESS RLVK_EQUALS RLVK_GREATER RLVK_QUESTION RLVK_AT RLVK_LEFTBRACKET RLVK_BACKSLASH RLVK_RIGHTBRACKET RLVK_CARET
    RLVK_UNDERSCORE RLVK_GRAVE RLVK_A RLVK_B RLVK_C RLVK_D RLVK_E RLVK_F RLVK_G RLVK_H RLVK_I RLVK_J RLVK_K RLVK_L RLVK_M RLVK_N
    RLVK_O RLVK_P RLVK_Q RLVK_R RLVK_S RLVK_T RLVK_U RLVK_V RLVK_W RLVK_X RLVK_Y RLVK_Z RLVK_LEFTBRACE RLVK_PIPE RLVK_RIGHTBRACE
    RLVK_TILDE RLVK_DELETE RLVK_PLUSMINUS RLVK_CAPSLOCK RLVK_F1 RLVK_F2 RLVK_F3 RLVK_F4 RLVK_F5 RLVK_F6 RLVK_F7 RLVK_F8 RLVK_F9
    RLVK_F10 RLVK_F11 RLVK_F12 RLVK_PRINTSCREEN RLVK_SCROLLLOCK RLVK_PAUSE RLVK_INSERT RLVK_HOME RLVK_PAGEUP RLVK_END RLVK_PAGEDOWN
    RLVK_RIGHT RLVK_LEFT RLVK_DOWN RLVK_UP RLVK_NUMLOCKCLEAR RLVK_KP_DIVIDE RLVK_KP_MULTIPLY RLVK_KP_MINUS RLVK_KP_PLUS
    RLVK_KP_ENTER RLVK_KP_1 RLVK_KP_2 RLVK_KP_3 RLVK_KP_4 RLVK_KP_5 RLVK_KP_6 RLVK_KP_7 RLVK_KP_8 RLVK_KP_9 RLVK_KP_0
    RLVK_KP_PERIOD RLVK_APPLICATION RLVK_POWER RLVK_KP_EQUALS RLVK_F13 RLVK_F14 RLVK_F15 RLVK_F16 RLVK_F17 RLVK_F18 RLVK_F19
    RLVK_F20 RLVK_F21 RLVK_F22 RLVK_F23 RLVK_F24 RLVK_EXECUTE RLVK_HELP RLVK_MENU RLVK_SELECT RLVK_STOP RLVK_AGAIN RLVK_UNDO
    RLVK_CUT RLVK_COPY RLVK_PASTE RLVK_FIND RLVK_MUTE RLVK_VOLUMEUP RLVK_VOLUMEDOWN RLVK_KP_COMMA RLVK_KP_EQUALSAS400 RLVK_ALTERASE
    RLVK_SYSREQ RLVK_CANCEL RLVK_CLEAR RLVK_PRIOR RLVK_RETURN2 RLVK_SEPARATOR RLVK_OUT RLVK_OPER RLVK_CLEARAGAIN RLVK_CRSEL
    RLVK_EXSEL RLVK_KP_00 RLVK_KP_000 RLVK_THOUSANDSSEPARATOR RLVK_DECIMALSEPARATOR RLVK_CURRENCYUNIT RLVK_CURRENCYSUBUNIT
    RLVK_KP_LEFTPAREN RLVK_KP_RIGHTPAREN RLVK_KP_LEFTBRACE RLVK_KP_RIGHTBRACE RLVK_KP_TAB RLVK_KP_BACKSPACE RLVK_KP_A RLVK_KP_B
    RLVK_KP_C RLVK_KP_D RLVK_KP_E RLVK_KP_F RLVK_KP_XOR RLVK_KP_POWER RLVK_KP_PERCENT RLVK_KP_LESS RLVK_KP_GREATER
    RLVK_KP_AMPERSAND RLVK_KP_DBLAMPERSAND RLVK_KP_VERTICALBAR RLVK_KP_DBLVERTICALBAR RLVK_KP_COLON RLVK_KP_HASH RLVK_KP_SPACE
    RLVK_KP_AT RLVK_KP_EXCLAM RLVK_KP_MEMSTORE RLVK_KP_MEMRECALL RLVK_KP_MEMCLEAR RLVK_KP_MEMADD RLVK_KP_MEMSUBTRACT
    RLVK_KP_MEMMULTIPLY RLVK_KP_MEMDIVIDE RLVK_KP_PLUSMINUS RLVK_KP_CLEAR RLVK_KP_CLEARENTRY RLVK_KP_BINARY RLVK_KP_OCTAL
    RLVK_KP_DECIMAL RLVK_KP_HEXADECIMAL RLVK_LCTRL RLVK_LSHIFT RLVK_LALT RLVK_LGUI RLVK_RCTRL RLVK_RSHIFT RLVK_RALT RLVK_RGUI
    RLVK_MODE RLVK_SLEEP RLVK_WAKE RLVK_CHANNEL_INCREMENT RLVK_CHANNEL_DECREMENT RLVK_MEDIA_PLAY RLVK_MEDIA_PAUSE RLVK_MEDIA_RECORD
    RLVK_MEDIA_FAST_FORWARD RLVK_MEDIA_REWIND RLVK_MEDIA_NEXT_TRACK RLVK_MEDIA_PREVIOUS_TRACK RLVK_MEDIA_STOP RLVK_MEDIA_EJECT
    RLVK_MEDIA_PLAY_PAUSE RLVK_MEDIA_SELECT RLVK_AC_NEW RLVK_AC_OPEN RLVK_AC_CLOSE RLVK_AC_EXIT RLVK_AC_SAVE RLVK_AC_PRINT
    RLVK_AC_PROPERTIES RLVK_AC_SEARCH RLVK_AC_HOME RLVK_AC_BACK RLVK_AC_FORWARD RLVK_AC_STOP RLVK_AC_REFRESH RLVK_AC_BOOKMARKS
    RLVK_SOFTLEFT RLVK_SOFTRIGHT RLVK_CALL RLVK_ENDCALL

// modifier keys, combine them with |
typedef enum RLKeyModifier
{
    RLKey_MOD_NONE   = 0x0000, /**< no modifier is applicable. */
    RLKey_MOD_LSHIFT = 0x0001, /**< the left Shift key is down. */
    RLKey_MOD_RSHIFT = 0x0002, /**< the right Shift key is down. */
    RLKey_MOD_LCTRL  = 0x0040, /**< the left Ctrl (Control) key is down. */
    RLKey_MOD_RCTRL  = 0x0080, /**< the right Ctrl (Control) key is down. */
    RLKey_MOD_LALT   = 0x0100, /**< the left Alt key is down. */
    RLKey_MOD_RALT   = 0x0200, /**< the right Alt key is down. */
    RLKey_MOD_LGUI   = 0x0400, /**< the left GUI key (often the Windows key) is down. */
    RLKey_MOD_RGUI   = 0x0800, /**< the right GUI key (often the Windows key) is down. */
    RLKey_MOD_NUM    = 0x1000, /**< the Num Lock key (may be located on an extended keypad) is down. */
    RLKey_MOD_CAPS   = 0x2000, /**< the Caps Lock key is down. */
    RLKey_MOD_MODE   = 0x4000, /**< the !AltGr key is down. */
    RLKey_MOD_SCROLL = 0x8000, /**< the Scroll Lock key is down. */
    RLKey_MOD_CTRL   = RLKey_MOD_LCTRL | RLKey_MOD_RCTRL,   /**< Any Ctrl key is down. */
    RLKey_MOD_SHIFT  = RLKey_MOD_LSHIFT | RLKey_MOD_RSHIFT, /**< Any Shift key is down. */
    RLKey_MOD_ALT    = RLKey_MOD_LALT | RLKey_MOD_RALT,     /**< Any Alt key is down. */
    RLKey_MOD_GUI    = RLKey_MOD_LGUI | RLKey_MOD_RGUI      /**< Any GUI key is down. */
}RLKeyModifier;

// Pressed and released are true for one frame, even if the key did both within it
bool rlIsPhysicalKeyDown(RLKeyboardPhysicalKey key);
bool rlIsPhysicalKeyUp(RLKeyboardPhysicalKey key);
bool rlIsPhysicalKeyPressed(RLKeyboardPhysicalKey key);
bool rlIsPhysicalKeyReleased(RLKeyboardPhysicalKey key);

bool rlIsLogicalKeyDown(RLKeyboardLogicalKey key);
bool rlIsLogicalKeyUp(RLKeyboardLogicalKey key);
bool rlIsLogicalKeyPressed(RLKeyboardLogicalKey key);
bool rlIsLogicalKeyReleased(RLKeyboardLogicalKey key);

// True for each frame in which the system repeats a key that is held down, not when it is first pressed.
// For moving through menus and text. The speed is a setting of the system.
bool rlIsPhysicalKeyRepeated(RLKeyboardPhysicalKey key);
bool rlIsLogicalKeyRepeated(RLKeyboardLogicalKey key);

// The keys that went down or up since the last frame, in order. Key repeats are not included.
uint32_t rlGetKeyDownEventListSize(void);
RLKeyboardPhysicalKey rlGetKeyDownEventListItem(uint32_t index, bool *isDown);

RLKeyboardLogicalKey rlGetLogicalKey(RLKeyboardPhysicalKey key);
RLKeyboardPhysicalKey rlGetPhysicalKey(RLKeyboardLogicalKey key);

const char* rlGetKeyName(RLKeyboardLogicalKey key);

// True if any of the given modifiers is down. RLKey_MOD_NONE asks if no Shift, Ctrl, Alt or GUI key is down.
bool rlIsKeyModifierDown(uint16_t modifier);
```

## reylib_input_mouse.h

```c
typedef enum RLMouseButton
{
    RLMB_LEFT = 1,
    RLMB_MIDDLE = 2,
    RLMB_RIGHT = 3,
    RLMB_BACK = 4,          // The first side button
    RLMB_FORWARD = 5,       // The second side button

    RLMB_MAX = 32
}RLMouseButton;

// The shapes of the mouse cursor that the system provides
typedef enum RLMouseCursor
{
    RLMC_DEFAULT = 0,
    RLMC_TEXT,
    RLMC_WAIT,
    RLMC_CROSSHAIR,
    RLMC_PROGRESS,
    RLMC_RESIZE_NWSE,
    RLMC_RESIZE_NESW,
    RLMC_RESIZE_EW,
    RLMC_RESIZE_NS,
    RLMC_MOVE,
    RLMC_NOT_ALLOWED,
    RLMC_POINTER,           // The hand shown over links and buttons

    RLMC_MAX
}RLMouseCursor;

// Pressed and released are true for one frame, even if the button did both within it
bool rlIsMouseButtonDown(RLMouseButton button);
bool rlIsMouseButtonUp(RLMouseButton button);
bool rlIsMouseButtonPressed(RLMouseButton button);
bool rlIsMouseButtonReleased(RLMouseButton button);

// In the same coordinates as drawing. With a camera, use rlGetScreenToWorld2D to get the position in the world.
RLPoint2F rlGetMousePosition(void);
void rlSetMousePosition(RLPoint2F position);

// How far the mouse moved since the last frame
RLVector2F rlGetMouseDelta(void);

// How far the wheel turned since the last frame. Y is positive away from the user, X is positive to the right.
// Touchpads and some mice report fractions.
RLVector2F rlGetMouseWheelMove(void);

void rlShowCursor(void);
void rlHideCursor(void);
bool rlIsCursorHidden(void);

// Hides the cursor and keeps it in the window, for games that turn the view with the mouse.
// Use rlGetMouseDelta while it is locked, the position means nothing then.
void rlLockCursor(void);
void rlUnlockCursor(void);
bool rlIsCursorLocked(void);

bool rlIsCursorInWindow(void);

void rlSetMouseCursor(RLMouseCursor cursor);
```

## reylib_input_text.h

```c
// Typed text, which is not the same as pressed keys: it follows the keyboard layout, Shift, dead keys
// and input methods for languages like Chinese and Japanese. All text is UTF-8.
// It is off until it is started, and on a phone it shows the on-screen keyboard.
// Keys still count as pressed while text is typed, use rlIsTextInputActive to ignore the ones that control the game.
void rlStartTextInput(void);
void rlStopTextInput(void);
bool rlIsTextInputActive(void);

// Where the text is, in window coordinates. Input methods show their suggestions next to it.
// cursor is the distance from the left side of the area to the text cursor.
void rlSetTextInputArea(RLRectangle2F area, float cursor);

// The text that was typed since the last frame, empty if there was none. It is valid until the end of the frame.
// Read the characters with rlGetNextCodepoint.
const char* rlGetTextInput(void);

// A simple text field on one line. Applies what was typed this frame to the end of the text, with Backspace and paste.
// size is the size of the whole buffer, which has to hold text that ends with a 0. What does not fit is left out.
// Line breaks in pasted text become spaces. Returns true if the text changed.
bool rlEditText(char* text, uint32_t size);

// The text is valid until the next call, and empty if there is no text on the clipboard. Needs a running app.
const char* rlGetClipboardText(void);
bool rlSetClipboardText(const char* text);
```

## reylib_io_audio.h

```c
// There is no #pragma once here on purpose. The implementation also works if this was already included without it.
//
// Optional audio file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_AUDIO_IMPLEMENTATION
//     #include "reylib_io_audio.h"
//
// That file also needs dr_wav.h, dr_mp3.h and stb_vorbis.c, from the external folder, in its include path.
// Reads WAV, MP3 and OGG Vorbis. To leave formats out, define REYLIB_IO_AUDIO_NO_WAV, REYLIB_IO_AUDIO_NO_MP3
// or REYLIB_IO_AUDIO_NO_OGG before the implementation. Their library is then not needed.
//
// The format is recognized by what is in the file, not by its name. Files with 3 to 8 channels become mono.
// Only load files you trust, the decoders are not made for files that want to do harm.

// Both return a wave with NULL Samples on failure. Destroy waves with rlDestroyWave.
RLWave rlLoadWave(const char* filePath);
RLWave rlLoadWaveFromMemory(const void* fileData, size_t fileSize);

// Decodes the whole file, for effects. Returns a sound with a NULL Sound on failure. Destroy sounds with rlDestroySound.
RLSound rlLoadSound(const char* filePath);

// Keeps the file in memory as it is and decodes it while it plays.
// Both return music with a NULL Music on failure. Destroy music with rlDestroyMusic.
RLMusic rlLoadMusic(const char* filePath);
RLMusic rlLoadMusicFromMemory(const void* fileData, size_t fileSize);    // Copies the data
```

## reylib_io_font.h

```c
// There is no #pragma once here on purpose. The implementation also works if this was already included without it.
//
// Optional font file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_FONT_IMPLEMENTATION
//     #include "reylib_io_font.h"
//
// That file also needs stb_truetype.h, from the external folder, in its include path.
// Reads TrueType and OpenType fonts (TTF, OTF, and the first font of a TTC).
//
// Only load fonts that you trust: stb_truetype.h does not protect against files made to do harm.
//
// All of these return a font with a NULL Texture.Texture on failure. Destroy fonts with rlDestroyFont.
//
// Text is sharpest when it is drawn at the size the font was loaded with. The size is the height
// in pixels, from the top of the tallest letters to the bottom of the lowest.

// Loads the characters of the western European languages
RLFont rlLoadFont(const char* filePath, float size);

// Loads the given characters. The ones that the font does not have are left out.
RLFont rlLoadFontCodepoints(const char* filePath, float size, const uint32_t* codepoints, uint32_t codepointCount);

// Codepoints can be NULL to load the same characters as rlLoadFont. The data is not needed afterwards.
RLFont rlLoadFontFromMemory(const void* fileData, size_t fileSize, float size, const uint32_t* codepoints, uint32_t codepointCount);
```

## reylib_io_image.h

```c
// There is no #pragma once here on purpose. The implementation also works if this was already included without it.
//
// Optional image file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_IMAGE_IMPLEMENTATION
//     #include "reylib_io_image.h"
//
// That file also needs stb_image.h, from the external folder, in its include path.
// Reads PNG, JPG, BMP, TGA, GIF, PSD, HDR, PIC and PNM. To leave formats out,
// define the STBI_NO_xxx or STBI_ONLY_xxx options of stb_image.h before the implementation.

// Both return an image with NULL Pixels on failure. Destroy images with rlDestroyImage.
RLImage rlLoadImageFile(const char* filePath);
RLImage rlLoadImageFromMemory(const void* fileData, size_t fileSize);

// All pictures of an animated GIF, equally large and each complete on its own. Other files are an animation with one picture.
typedef struct RLImageAnimation
{
    RLImage* Images;            // NULL on failure
    float* Durations;           // How long to show each of them, in seconds
    uint32_t ImageCount;
}RLImageAnimation;

RLImageAnimation rlLoadImageAnimation(const char* filePath);
RLImageAnimation rlLoadImageAnimationFromMemory(const void* fileData, size_t fileSize);
void rlDestroyImageAnimation(RLImageAnimation animation);

// Returns a texture with a NULL Texture on failure. Destroy textures with rlDestroyTexture.
RLTexture rlLoadTexture(const char* filePath);
```

## reylib_io_image_save.h

```c
// There is no #pragma once here on purpose. The implementation also works if this was already included without it.
//
// Optional image file saving, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
//     #include "reylib_io_image_save.h"
//
// That file also needs stb_image_write.h, from the external folder, in its include path.

// The end of the path decides the format: .png, .bmp, .tga or .jpg. Only PNG and TGA always keep the alpha.
// Replaces a file that is already there. Returns false on failure.
bool rlSaveImage(RLImage image, const char* filePath);

// The same file in memory, for example to send it somewhere. The format is the end of a path, such as ".png".
// Size gets the number of bytes. Returns NULL on failure. Free it with rlMemFree.
void* rlSaveImageToMemory(RLImage image, const char* format, size_t* size);
```

## reylib_io_model.h

```c
// There is no #pragma once here on purpose. The implementation also works if this was already included without it.
//
// Optional model file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_MODEL_IMPLEMENTATION
//     #include "reylib_io_model.h"
//
// That file also needs cgltf.h, from the external folder, in its include path. The textures are loaded with reylib_io_image.h,
// so the program needs its implementation too. To leave parts out, define these before the implementation:
//     REYLIB_IO_MODEL_NO_GLTF      No glTF files, cgltf.h is then not needed
//     REYLIB_IO_MODEL_NO_OBJ       No OBJ files
//     REYLIB_IO_MODEL_NO_IMAGES    No textures, reylib_io_image.h is then not needed
//
// Reads glTF 2.0 (.gltf and .glb) and OBJ with its MTL file. The format is recognized by what is in the file, not by its name.
// From glTF it takes meshes, places, colors, the color texture, how shiny and transparent things are, bones and animations.
// It does not take other kinds of textures, cameras, lights and animations that change the shape of a mesh without bones.
// In files with an animation everything that has a place becomes a bone, so all of it can be found with rlFindBone.
// Files with Draco or Meshopt compression are not supported.
// Only load files you trust, a model can name any other file as its texture.

// Returns a model with NULL Parts on failure. Destroy models with rlDestroyModel.
// A texture that is missing is not a failure, the material then only has its color.
RLModel rlLoadModel(const char* filePath);

// The same without the GPU. Both return data with NULL Parts on failure. Destroy it with rlDestroyModelData.
// A file with animations but no meshes also has no Parts, those can be used with rlAddModelAnimations.
// From memory, only what is inside of the file can be loaded, such as the textures of most .glb files.
RLModelData rlLoadModelData(const char* filePath);
RLModelData rlLoadModelDataFromMemory(const void* fileData, size_t fileSize);
```

## reylib_io_shader.h

```c
// There is no #pragma once here on purpose. The implementation also works if this was already included without it.
//
// Optional loading of shader files, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_SHADER_IMPLEMENTATION
//     #include "reylib_io_shader.h"
//
// Reads the .rlshader files that tools/make_shader.py makes. They are programs, so only load those that you trust.

// Returns a shader with a NULL Shader on failure. Destroy shaders with rlDestroyShader.
RLShader rlLoadShader(const char* filePath);

// Both return data with a Version of 0 on failure. Destroy it with rlDestroyShaderData.
RLShaderData rlLoadShaderData(const char* filePath);
RLShaderData rlLoadShaderDataFromMemory(const void* fileData, size_t fileSize);
```

## reylib_lights.h

```c
// Light for meshes, see reylib_meshes.h. Shapes, textures and text always keep their plain colors.
// Things do not throw shadows.

// How many can shine on the same mesh
#define RL_MAX_LIGHTS 16

typedef enum RLLightType
{
    RLLT_SUN = 0,           // Far away, so it comes from the same direction everywhere
    RLLT_LAMP,              // Shines in all directions
    RLLT_SPOT               // Shines in a cone
}RLLightType;

// rlMakeSun, rlMakeLamp and rlMakeSpot fill this in. All of it can be changed at any time.
typedef struct RLLight
{
    RLLightType Type;
    RLColor Color;          // The alpha is not used
    float Brightness;       // 1 is normal, 0 is off

    RLPoint3F Position;     // Not for the sun
    RLVector3F Direction;   // Where the light goes, not for lamps. Any length except 0.
    float Range;            // Not for the sun. The light gets weaker with the distance, and ends here.
    float Angle;            // Only for spots, how wide the cone is in degrees. The edge is soft.
}RLLight;

// With a brightness of 1
RLLight rlMakeSun(RLVector3F direction, RLColor color);
RLLight rlMakeLamp(RLPoint3F position, float range, RLColor color);
RLLight rlMakeSpot(RLPoint3F position, RLVector3F direction, float range, float angle, RLColor color);

// Meshes that are drawn after this are lit by these lights. Ambient is the light that is everywhere,
// so that the dark side is not black, for example { 60, 60, 70, 255 }.
// The lights are copied. A second rlBeginLights replaces the first, so every mesh can have the ones that are near it.
// Only RL_MAX_LIGHTS are used, those that are off do not count. Without rlBeginLights, and after rlEndLights, meshes have their plain colors.
// This also ends with the frame.
void rlBeginLights(const RLLight* lights, uint32_t count, RLColor ambient);
void rlEndLights(void);
```

## reylib_math.h

```c
// Vector, matrix and quaternion functions. Everything is in this header and works in C and C++.
//
//  - Angles are in radians, use RL_DEG2RAD and RL_RAD2DEG to convert.
//  - Matrices transform column vectors: in rlMatrixMultiply(a, b), b is applied first.
//  - rlMatrixRotateXYZ rotates around X first. raymath names the same rotation MatrixRotateZYX.
//  - Views are right handed, a camera looks along its negative Z axis.
//  - Projections map depth to 0 (near) to 1 (far), as SDL_GPU needs.
//
// Matrices are passed by const pointer in C. In C++ they can also be passed by const reference,
// and reylib_operators.h adds operators.

#define RL_PI 3.14159265358979323846f
#define RL_DEG2RAD (RL_PI / 180.0f)
#define RL_RAD2DEG (180.0f / RL_PI)

// How far apart numbers can be to still count as equal, relative to their size
#define RL_EPSILON 0.000001f

// ----------------------------------------------------------------------------------
// Numbers
// ----------------------------------------------------------------------------------

float rlClamp(float value, float min, float max);

float rlLerp(float start, float end, float amount);

// Where value is between start and end, from 0 to 1. Returns 0 if start and end are the same.
float rlNormalize(float value, float start, float end);

// Moves value from the input range to the same place in the output range
float rlRemap(float value, float inputStart, float inputEnd, float outputStart, float outputEnd);

// Wraps value into the range from min up to, but not including, max
float rlWrap(float value, float min, float max);

// True if the numbers are the same apart from rounding errors
bool rlFloatEquals(float a, float b);

// ----------------------------------------------------------------------------------
// 2D vectors
// ----------------------------------------------------------------------------------

RLVector2F rlVector2FAdd(RLVector2F a, RLVector2F b);

RLVector2F rlVector2FAddValue(RLVector2F v, float value);

RLVector2F rlVector2FSubtract(RLVector2F a, RLVector2F b);

RLVector2F rlVector2FSubtractValue(RLVector2F v, float value);

RLVector2F rlVector2FScale(RLVector2F v, float scale);

// Multiplies each component
RLVector2F rlVector2FMultiply(RLVector2F a, RLVector2F b);

// Divides each component
RLVector2F rlVector2FDivide(RLVector2F a, RLVector2F b);

RLVector2F rlVector2FNegate(RLVector2F v);

// 1 divided by each component
RLVector2F rlVector2FInvert(RLVector2F v);

// The smaller of each component
RLVector2F rlVector2FMin(RLVector2F a, RLVector2F b);

// The larger of each component
RLVector2F rlVector2FMax(RLVector2F a, RLVector2F b);

RLVector2F rlVector2FLerp(RLVector2F start, RLVector2F end, float amount);

float rlVector2FDot(RLVector2F a, RLVector2F b);

// The squared length, cheaper when only comparing lengths
float rlVector2FLengthSqr(RLVector2F v);

float rlVector2FLength(RLVector2F v);

float rlVector2FDistanceSqr(RLVector2F a, RLVector2F b);

float rlVector2FDistance(RLVector2F a, RLVector2F b);

// Makes the length 1. A zero vector stays zero.
RLVector2F rlVector2FNormalize(RLVector2F v);

// Moves v towards target without going past it
RLVector2F rlVector2FMoveTowards(RLVector2F v, RLVector2F target, float maxDistance);

// True if the vectors are the same apart from rounding errors
bool rlVector2FEquals(RLVector2F a, RLVector2F b);

// Clamps each component
RLVector2F rlVector2FClamp(RLVector2F v, RLVector2F min, RLVector2F max);

// Keeps the direction and clamps the length
RLVector2F rlVector2FClampLength(RLVector2F v, float min, float max);

// Bounces v off a surface. The normal has to have a length of 1.
RLVector2F rlVector2FReflect(RLVector2F v, RLVector2F normal);

// Bends v through a surface. Both vectors have to have a length of 1, ratio is the refractive index
// v comes from divided by the one it goes into. Returns zero if all of it is reflected.
RLVector2F rlVector2FRefract(RLVector2F v, RLVector2F normal, float ratio);

float rlVector2FCross(RLVector2F a, RLVector2F b);

// The rotation that turns the direction of from into the direction of to, from -PI to PI
float rlVector2FAngle(RLVector2F from, RLVector2F to);

// The rotation that turns the X axis into the direction from start to end, from -PI to PI
float rlVector2FLineAngle(RLVector2F start, RLVector2F end);

RLVector2F rlVector2FRotate(RLVector2F v, float angle);

// Transforms a point, with Z as 0
RLVector2F rlVector2FTransform(RLVector2F v, const RLMatrix* matrix);

// ----------------------------------------------------------------------------------
// 3D vectors
// ----------------------------------------------------------------------------------

RLVector3F rlVector3FAdd(RLVector3F a, RLVector3F b);

RLVector3F rlVector3FAddValue(RLVector3F v, float value);

RLVector3F rlVector3FSubtract(RLVector3F a, RLVector3F b);

RLVector3F rlVector3FSubtractValue(RLVector3F v, float value);

RLVector3F rlVector3FScale(RLVector3F v, float scale);

// Multiplies each component
RLVector3F rlVector3FMultiply(RLVector3F a, RLVector3F b);

// Divides each component
RLVector3F rlVector3FDivide(RLVector3F a, RLVector3F b);

RLVector3F rlVector3FNegate(RLVector3F v);

// 1 divided by each component
RLVector3F rlVector3FInvert(RLVector3F v);

// The smaller of each component
RLVector3F rlVector3FMin(RLVector3F a, RLVector3F b);

// The larger of each component
RLVector3F rlVector3FMax(RLVector3F a, RLVector3F b);

RLVector3F rlVector3FLerp(RLVector3F start, RLVector3F end, float amount);

float rlVector3FDot(RLVector3F a, RLVector3F b);

// The squared length, cheaper when only comparing lengths
float rlVector3FLengthSqr(RLVector3F v);

float rlVector3FLength(RLVector3F v);

float rlVector3FDistanceSqr(RLVector3F a, RLVector3F b);

float rlVector3FDistance(RLVector3F a, RLVector3F b);

// Makes the length 1. A zero vector stays zero.
RLVector3F rlVector3FNormalize(RLVector3F v);

// Moves v towards target without going past it
RLVector3F rlVector3FMoveTowards(RLVector3F v, RLVector3F target, float maxDistance);

// True if the vectors are the same apart from rounding errors
bool rlVector3FEquals(RLVector3F a, RLVector3F b);

// Clamps each component
RLVector3F rlVector3FClamp(RLVector3F v, RLVector3F min, RLVector3F max);

// Keeps the direction and clamps the length
RLVector3F rlVector3FClampLength(RLVector3F v, float min, float max);

// Bounces v off a surface. The normal has to have a length of 1.
RLVector3F rlVector3FReflect(RLVector3F v, RLVector3F normal);

// Bends v through a surface. Both vectors have to have a length of 1, ratio is the refractive index
// v comes from divided by the one it goes into. Returns zero if all of it is reflected.
RLVector3F rlVector3FRefract(RLVector3F v, RLVector3F normal, float ratio);

RLVector3F rlVector3FCross(RLVector3F a, RLVector3F b);

// Any vector at a right angle to v, not normalized
RLVector3F rlVector3FPerpendicular(RLVector3F v);

// The angle between the vectors, from 0 to PI
float rlVector3FAngle(RLVector3F a, RLVector3F b);

// The part of v that goes along onto
RLVector3F rlVector3FProject(RLVector3F v, RLVector3F onto);

// The part of v at a right angle to from
RLVector3F rlVector3FReject(RLVector3F v, RLVector3F from);

// Normalizes both vectors and turns b so that it is at a right angle to a
void rlVector3FOrthoNormalize(RLVector3F* a, RLVector3F* b);

// Transforms a point. For projections use rlVector4FTransform, this does not divide by W.
RLVector3F rlVector3FTransform(RLVector3F v, const RLMatrix* matrix);

// The quaternion has to be normalized
RLVector3F rlVector3FRotateByQuaternion(RLVector3F v, RLQuaternion q);

RLVector3F rlVector3FRotateByAxisAngle(RLVector3F v, RLVector3F axis, float angle);

// A smooth curve from start to end
RLVector3F rlVector3FCubicHermite(RLVector3F start, RLVector3F startTangent, RLVector3F end, RLVector3F endTangent, float amount);

// The weights of the corners a, b and c at a point on their triangle. Zero if the corners are on one line.
RLVector3F rlVector3FBarycenter(RLVector3F point, RLVector3F a, RLVector3F b, RLVector3F c);

// ----------------------------------------------------------------------------------
// 4D vectors
// ----------------------------------------------------------------------------------

RLVector4F rlVector4FAdd(RLVector4F a, RLVector4F b);

RLVector4F rlVector4FAddValue(RLVector4F v, float value);

RLVector4F rlVector4FSubtract(RLVector4F a, RLVector4F b);

RLVector4F rlVector4FSubtractValue(RLVector4F v, float value);

RLVector4F rlVector4FScale(RLVector4F v, float scale);

// Multiplies each component
RLVector4F rlVector4FMultiply(RLVector4F a, RLVector4F b);

// Divides each component
RLVector4F rlVector4FDivide(RLVector4F a, RLVector4F b);

RLVector4F rlVector4FNegate(RLVector4F v);

// 1 divided by each component
RLVector4F rlVector4FInvert(RLVector4F v);

// The smaller of each component
RLVector4F rlVector4FMin(RLVector4F a, RLVector4F b);

// The larger of each component
RLVector4F rlVector4FMax(RLVector4F a, RLVector4F b);

RLVector4F rlVector4FLerp(RLVector4F start, RLVector4F end, float amount);

float rlVector4FDot(RLVector4F a, RLVector4F b);

// The squared length, cheaper when only comparing lengths
float rlVector4FLengthSqr(RLVector4F v);

float rlVector4FLength(RLVector4F v);

float rlVector4FDistanceSqr(RLVector4F a, RLVector4F b);

float rlVector4FDistance(RLVector4F a, RLVector4F b);

// Makes the length 1. A zero vector stays zero.
RLVector4F rlVector4FNormalize(RLVector4F v);

// Moves v towards target without going past it
RLVector4F rlVector4FMoveTowards(RLVector4F v, RLVector4F target, float maxDistance);

// True if the vectors are the same apart from rounding errors
bool rlVector4FEquals(RLVector4F a, RLVector4F b);

// Clamps each component
RLVector4F rlVector4FClamp(RLVector4F v, RLVector4F min, RLVector4F max);

// Keeps the direction and clamps the length
RLVector4F rlVector4FClampLength(RLVector4F v, float min, float max);

RLVector4F rlVector4FTransform(RLVector4F v, const RLMatrix* matrix);

// ----------------------------------------------------------------------------------
// Matrices
// ----------------------------------------------------------------------------------

// a times b. The result transforms by b first and then by a, so a full 3d transform is
// projection * view * model.
RLMatrix rlMatrixMultiply(const RLMatrix* a, const RLMatrix* b);

RLMatrix rlMatrixAdd(const RLMatrix* a, const RLMatrix* b);

RLMatrix rlMatrixSubtract(const RLMatrix* a, const RLMatrix* b);

RLMatrix rlMatrixMultiplyValue(const RLMatrix* matrix, float value);

// True if the matrices are the same apart from rounding errors
bool rlMatrixEquals(const RLMatrix* a, const RLMatrix* b);

// Swaps rows and columns
RLMatrix rlMatrixTranspose(const RLMatrix* matrix);

float rlMatrixTrace(const RLMatrix* matrix);

float rlMatrixDeterminant(const RLMatrix* matrix);

// Finds the matrix that undoes this one. Returns false and the identity matrix if there is none,
// for example after scaling by 0.
bool rlMatrixInvert(const RLMatrix* matrix, RLMatrix* result);

RLMatrix rlMatrixTranslate(float x, float y, float z);

RLMatrix rlMatrixScale(float x, float y, float z);

RLMatrix rlMatrixRotateX(float angle);

RLMatrix rlMatrixRotateY(float angle);

RLMatrix rlMatrixRotateZ(float angle);

RLMatrix rlMatrixRotate(RLVector3F axis, float angle);

// Rotates around the X axis first, then Y, then Z
RLMatrix rlMatrixRotateXYZ(RLVector3F angles);

// Rotates around the Z axis first, then Y, then X
RLMatrix rlMatrixRotateZYX(RLVector3F angles);

RLMatrix rlMatrixFrustum(float left, float right, float bottom, float top, float nearPlane, float farPlane);

// fovY is the full vertical view angle, aspect is width divided by height
RLMatrix rlMatrixPerspective(float fovY, float aspect, float nearPlane, float farPlane);

RLMatrix rlMatrixOrtho(float left, float right, float bottom, float top, float nearPlane, float farPlane);

// The view matrix of a camera at eye that looks at target
RLMatrix rlMatrixLookAt(RLVector3F eye, RLVector3F target, RLVector3F up);

// Turns a point in clip space (X and Y from -1 to 1, Z from 0 to 1) back into a world position
RLVector3F rlVector3FUnproject(RLVector3F source, const RLMatrix* projection, const RLMatrix* view);

// ----------------------------------------------------------------------------------
// Quaternions
// ----------------------------------------------------------------------------------

RLQuaternion rlQuaternionAdd(RLQuaternion a, RLQuaternion b);

RLQuaternion rlQuaternionSubtract(RLQuaternion a, RLQuaternion b);

RLQuaternion rlQuaternionScale(RLQuaternion q, float scale);

// The rotation b followed by the rotation a, the same order as rlMatrixMultiply
RLQuaternion rlQuaternionMultiply(RLQuaternion a, RLQuaternion b);

float rlQuaternionDot(RLQuaternion a, RLQuaternion b);

float rlQuaternionLength(RLQuaternion q);

// Makes the length 1. Returns no rotation for a zero quaternion.
RLQuaternion rlQuaternionNormalize(RLQuaternion q);

// The opposite rotation
RLQuaternion rlQuaternionInvert(RLQuaternion q);

// True if both are the same rotation apart from rounding errors. A negated quaternion is the same rotation.
bool rlQuaternionEquals(RLQuaternion a, RLQuaternion b);

// Not normalized. To blend rotations use rlQuaternionNlerp or rlQuaternionSlerp.
RLQuaternion rlQuaternionLerp(RLQuaternion start, RLQuaternion end, float amount);

// Blends rotations the short way around. Fast, but the speed is not quite even.
RLQuaternion rlQuaternionNlerp(RLQuaternion start, RLQuaternion end, float amount);

// Blends rotations the short way around at an even speed
RLQuaternion rlQuaternionSlerp(RLQuaternion start, RLQuaternion end, float amount);

// A smooth curve from start to end
RLQuaternion rlQuaternionCubicHermite(RLQuaternion start, RLQuaternion startTangent, RLQuaternion end, RLQuaternion endTangent, float amount);

// The shortest rotation from one direction to another
RLQuaternion rlQuaternionFromVector3FToVector3F(RLVector3F from, RLVector3F to);

RLQuaternion rlQuaternionFromAxisAngle(RLVector3F axis, float angle);

// The axis is X if there is no rotation
void rlQuaternionToAxisAngle(RLQuaternion q, RLVector3F* axis, float* angle);

// Rotates around the X axis first, then Y, then Z, like rlMatrixRotateXYZ
RLQuaternion rlQuaternionFromEuler(RLVector3F angles);

// The angles for rlQuaternionFromEuler. The quaternion has to be normalized.
RLVector3F rlQuaternionToEuler(RLQuaternion q);

// The quaternion has to be normalized
RLMatrix rlQuaternionToMatrix(RLQuaternion q);

// The matrix must not have any scale, use rlMatrixDecompose if it might
RLQuaternion rlQuaternionFromMatrix(const RLMatrix* matrix);

// Scales first, then rotates, then translates
RLMatrix rlMatrixCompose(RLVector3F translation, RLQuaternion rotation, RLVector3F scale);

RLMatrix rlTransform3DToMatrix(RLTransform3D transform);

// Something between both. Turns the short way around.
RLTransform3D rlTransform3DBlend(RLTransform3D start, RLTransform3D end, float amount);

// Splits a matrix made by rlMatrixCompose. The rotation is lost if any scale is 0.
void rlMatrixDecompose(const RLMatrix* matrix, RLVector3F* translation, RLQuaternion* rotation, RLVector3F* scale);

// ----------------------------------------------------------------------------------
// C++ versions that take matrices by reference
// ----------------------------------------------------------------------------------
```

## reylib_memory.h

```c
// The memory behind reylib structures. Anything that fills one in, such as a file loader,
// has to allocate with these, so that the library can free it.
void* rlMemAlloc(size_t size);
void* rlMemRealloc(void* memory, size_t size);
void rlMemFree(void* memory);
```

## reylib_mesh_lists.h

```c
// Meshes and models that are collected first and drawn later, so that other threads can do most of the work.
//
// Every thread fills its own list, and the main thread draws them when the threads are done:
//
//     rlClearMeshList(list);                       // in any thread
//     rlAddModelPose(list, &robot, &pose, &place, WHITE);
//
//     rlBeginCamera3D(&camera);                    // in the main thread
//     rlDrawMeshList(list);
//     rlEndCamera3D();
//
// Two threads must not use the same list at the same time, also not to draw it. Several can add the same mesh, model or pose
// as long as nothing changes it. What is in a list must not be destroyed before the list was drawn for the last time or cleared.

typedef struct RLMeshList
{
    void* List;             // NULL if it could not be created, it is then still safe to use
}RLMeshList;

RLMeshList rlNewMeshList(void);
void rlDestroyMeshList(RLMeshList list);

// Takes everything out. The memory is kept for the next frame, so this is faster than a new list.
void rlClearMeshList(RLMeshList list);

// These are the same as the functions that draw, but they also work without a camera. Everything except the mesh itself is copied.
void rlAddMesh(RLMeshList list, const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transform);
void rlAddMeshInstanced(RLMeshList list, const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count);
void rlAddModel(RLMeshList list, const RLModel* model, const RLMatrix* transform, RLColor tint);
void rlAddModelPose(RLMeshList list, const RLModel* model, const RLPose* pose, const RLMatrix* transform, RLColor tint);
void rlAddModelInstanced(RLMeshList list, const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint);

// Only in the main thread, and only between rlBeginCamera3D and rlEndCamera3D. Draws everything in the order that it was added.
// The lights, shader, blend mode and rlBeginTransform3D are those from now. The list stays as it is, so it can be drawn again,
// for example for a shadow or the other half of a split screen.
void rlDrawMeshList(RLMeshList list);
```

## reylib_meshes.h

```c
// Meshes are shapes made of triangles that stay in GPU memory, so they are much faster to draw than the shapes in reylib_shapes_3d.h.
// They only draw between rlBeginCamera3D and rlEndCamera3D, see reylib_camera.h.
//
// First make or load the data, then a mesh from it, the same as with images and textures:
//
//     RLMeshData data = rlNewMeshDataSphere(1, 16, 32);
//     RLMesh ball = rlLoadMeshFromData(data);
//     rlDestroyMeshData(data);

typedef struct RLVertex
{
    RLPoint3F Position;
    RLVector3F Normal;      // Points straight away from the surface, with a length of 1. For light.
    RLVector2F TexCoord;    // The place in the texture. 0, 0 is the upper left corner and 1, 1 the lower right one.
    RLColor Color;          // Multiplied with the color of the material, WHITE changes nothing
}RLVertex;

// The bones that move a vertex, and how much. For meshes that bend, see reylib_animation.h.
typedef struct RLVertexBones
{
    uint16_t Bones[4];      // Positions in the bones of the RLSkin that the mesh is drawn with
    float Weights[4];       // Together they have to be 1. Those that are not used are 0.
}RLVertexBones;

// A mesh in CPU memory. Every 3 indices are a triangle, they say which vertices it uses.
// From the front, the corners of a triangle go counter-clockwise.
// All arrays have to come from rlMemAlloc, rlDestroyMeshData frees them. Vertices is NULL in data that failed to load.
typedef struct RLMeshData
{
    RLVertex* Vertices;
    uint32_t* Indices;      // NULL if every 3 vertices are a triangle
    RLVertexBones* Bones;   // One for each vertex, or NULL if it does not bend

    uint32_t VertexCount;
    uint32_t IndexCount;
}RLMeshData;

// With everything set to 0, to fill it in. Without indices if their count is 0.
RLMeshData rlNewMeshData(uint32_t vertexCount, uint32_t indexCount);
void rlDestroyMeshData(RLMeshData data);

// The smallest box that everything fits in
RLBoundingBox rlGetMeshDataBounds(RLMeshData data);

// Sets the normals from the triangles. Where triangles share a vertex the surface becomes smooth, otherwise it has hard edges.
void rlCalculateMeshDataNormals(RLMeshData data);

// Ready-made meshes. Unless it says something else the middle is at 0, 0, 0.
// Slices go around the Y axis, rings are the rows from the top to the bottom.

// The whole texture is on every side
RLMeshData rlNewMeshDataCube(RLVector3F size);

// Level like the ground, and only visible from above. The size is along X and Z, and squares is their number in each direction.
RLMeshData rlNewMeshDataPlane(RLVector2F size, uint32_t squaresX, uint32_t squaresZ);

// The texture goes around once, like a map of the world
RLMeshData rlNewMeshDataSphere(float radius, uint32_t rings, uint32_t slices);

// Stands on 0, 0, 0. With a radius of 0 at one end it is a cone.
RLMeshData rlNewMeshDataCylinder(float bottomRadius, float topRadius, float height, uint32_t slices);

// A ring that lies on its side. The radius is to the middle of the tube.
RLMeshData rlNewMeshDataTorus(float radius, float tubeRadius, uint32_t tubeSides, uint32_t slices);

// A landscape with one vertex for each pixel. Black is at 0 and white at the height of the size, the texture covers all of it.
// The image needs at least 2 pixels in both directions, and the upper edge is far away.
RLMeshData rlNewMeshDataHeightmap(RLImage image, RLVector3F size);

typedef struct RLMesh
{
    void* Mesh;             // NULL if it could not be created
    RLBoundingBox Bounds;
    uint32_t VertexCount;
    uint32_t IndexCount;
}RLMesh;

// The data is not needed afterwards. Loading and destroying works in any thread. To draw from other threads, see reylib_mesh_lists.h.
RLMesh rlLoadMeshFromData(RLMeshData data);
void rlDestroyMesh(RLMesh mesh);

// Replaces some of the vertices, for example for water or a flag. Returns false on failure. The Bounds do not change with it.
bool rlUpdateMesh(const RLMesh* mesh, const RLVertex* vertices, uint32_t vertexCount, uint32_t firstVertex);

// What the surface of a mesh looks like. For light, see reylib_lights.h.
typedef struct RLMaterial
{
    RLTexture Texture;      // Plain white if there is none
    RLColor Color;

    // Only with light
    RLColor Emission;       // Light that comes from the surface itself, also in the dark. The alpha is not used.
    float Shininess;        // From 0 to 1. Rough things have no highlight, on shiny ones it is small and bright.

    bool IsTwoSided;        // Also shows the back of triangles, for leaves, fences and cloth
}RLMaterial;

// White, without a texture
#define RLMaterialDefault CLITERAL(RLMaterial){ { 0 }, { 255, 255, 255, 255 }, { 0, 0, 0, 0 }, 0, false }

// The transform places it in the world, for example rlMatrixTranslate or rlMatrixCompose. NULL is the middle of the world.
// rlBeginTransform3D also works, and is applied after it. Without a material it is RLMaterialDefault.
void rlDrawMesh(const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transform);

// The same mesh in many places. This is one draw call, so there can be thousands, like trees, grass or stones.
// rlDrawMesh also does this if the same mesh and texture are drawn several times in a row.
void rlDrawMeshInstanced(const RLMesh* mesh, const RLMaterial* material, const RLMatrix* transforms, uint32_t count);
```

## reylib_models.h

```c
// Models are several meshes that belong together, with their materials and textures.
// To load them from files, see reylib_io_model.h.

// One mesh at one place. Several parts can use the same mesh.
typedef struct RLModelPart
{
    uint32_t Mesh;          // Position in the Meshes of the model
    uint32_t Material;      // Position in the Materials
    RLMatrix Transform;     // From the mesh to the model, or to its bone if it has one. Not used with a skin.
    int32_t Bone;           // The bone that it is attached to, or -1
    int32_t Skin;           // Position in the Skins if it bends, or -1
}RLModelPart;

typedef struct RLMaterialData
{
    // Everything except the Texture inside of its Texture. Filter and Wrap are used.
    RLMaterial Material;
    int32_t Image;          // Position in the Images, or -1 if it has none
}RLMaterialData;

// A model in CPU memory. All arrays have to come from rlMemAlloc, rlDestroyModelData frees them and what is in them.
// Parts are drawn in their order, so transparent ones belong at the end. Parts is NULL in data that failed to load.
typedef struct RLModelData
{
    RLMeshData* Meshes;
    RLMaterialData* Materials;
    RLImage* Images;
    RLModelPart* Parts;

    // Only for models that can move, all of these can be NULL
    RLBone* Bones;
    RLSkin* Skins;
    RLAnimation* Animations;

    uint32_t MeshCount;
    uint32_t MaterialCount;
    uint32_t ImageCount;
    uint32_t PartCount;
    uint32_t BoneCount;
    uint32_t SkinCount;
    uint32_t AnimationCount;
}RLModelData;

void rlDestroyModelData(const RLModelData* data);

typedef struct RLModel
{
    RLMesh* Meshes;
    RLMaterial* Materials;  // Can be changed at any time
    RLTexture* Textures;    // Destroyed with the model, also if no material uses them
    RLModelPart* Parts;     // Can be changed too, for example to turn a wheel. NULL if the model could not be created.
    RLBone* Bones;          // NULL if it can not move
    RLSkin* Skins;
    RLAnimation* Animations;

    uint32_t MeshCount;
    uint32_t MaterialCount;
    uint32_t TextureCount;
    uint32_t PartCount;
    uint32_t BoneCount;
    uint32_t SkinCount;
    uint32_t AnimationCount;

    RLBoundingBox Bounds;   // Of all parts together, as they were when the model was created and without an animation
}RLModel;

// The data is not needed afterwards, but rlGetRayCollisionModel uses it. The textures get mipmaps.
// Loading and destroying works in any thread. To draw from other threads, see reylib_mesh_lists.h.
RLModel rlLoadModelFromData(const RLModelData* data);
void rlDestroyModel(const RLModel* model);

// Only draws between rlBeginCamera3D and rlEndCamera3D. The transform places it in the world, NULL is the middle of it.
// The tint is multiplied with the colors of the materials, WHITE changes nothing.
void rlDrawModel(const RLModel* model, const RLMatrix* transform, RLColor tint);

// In the pose without an animation. Every character that moves on its own needs a pose, destroy it with rlDestroyPose.
// Has NULL Bones if the model has none, and is then still safe to use.
RLPose rlNewPose(const RLModel* model);

// The GPU bends the meshes. A NULL pose is the same as rlDrawModel.
void rlDrawModelPose(const RLModel* model, const RLPose* pose, const RLMatrix* transform, RLColor tint);

// Many of the same model, each with its own pose and transform. This is one draw call for each part, so it is the fastest way to draw a crowd.
// Without poses they are all in the one without an animation.
void rlDrawModelInstanced(const RLModel* model, const RLPose* poses, const RLMatrix* transforms, uint32_t count, RLColor tint);

// The position of a bone, or -1 if there is none with that name
int32_t rlFindBone(const RLModel* model, const char* name);

// NULL if there is none with that name. See reylib_animation.h for how to use it. Adding more animations moves them in memory.
const RLAnimation* rlFindAnimation(const RLModel* model, const char* name);

// Copies the animations from another file with the same character. Its bones are found by their names, those that are missing do not move.
// Returns false if no bone was found, or without memory. The model then stays the same.
bool rlAddModelAnimations(RLModel* model, const RLModelData* data);

// One part as it is in a pose, in the space of the model. This is done by the CPU, for example to check with rlGetRayCollisionMesh what was hit.
// To draw it, rlDrawModelPose is much faster. A NULL pose is the one without an animation. Returns NULL Vertices on failure.
RLMeshData rlNewMeshDataFromPose(const RLModelData* data, uint32_t part, const RLPose* pose);
```

## reylib_render.h

```c
// A texture that can be drawn to. Draw it like any other texture, it does not have to be flipped.
// The texture belongs to the target, do not destroy it on its own.
typedef struct RLRenderTarget
{
    RLTexture Texture;
    void* Target;
    uint32_t SampleCount;   // Samples per pixel, 1 is without multisampling
}RLRenderTarget;

// Begins fully transparent, and keeps what is drawn to it until it is cleared.
// Has the same antialiasing as the window, see RLWF_NO_ANTIALIASING.
// Returns a target with a NULL Target and Texture.Texture on failure.
RLRenderTarget rlCreateRenderTarget(uint32_t width, uint32_t height);

// The same with its own number of samples per pixel, whatever the window uses: 1 for hard edges, 2, 4 or 8.
// More samples make smoother edges, but take more memory and time.
// If the GPU can not do that many it uses the next lower number it can do, SampleCount in the result has the real one.
RLRenderTarget rlCreateRenderTargetMultisampled(uint32_t width, uint32_t height, uint32_t sampleCount);

void rlDestroyRenderTarget(RLRenderTarget target);

// Everything between these is drawn to the target instead of the window, including rlClearBackground.
// It begins without a camera, blend mode or scissor. Those of the window come back at the end.
// A second rlBeginRenderTarget replaces the first. A target can not be drawn to itself.
void rlBeginRenderTarget(RLRenderTarget target);
void rlEndRenderTarget(void);

// Everything 2D between these is drawn to an image in CPU memory: rlClearBackground, shapes, splines, text and textures,
// also with a 2D camera, blend mode or scissor. Works without a window and in all pixel formats.
// For large pictures or many shapes a render target is much faster.
//
//  - Begins without a camera, blend mode or scissor. Those from before come back at the end.
//  - Edges are not smoothed. For that, draw at twice the size and use rlResizeImage.
//  - Images are drawn with rlMakeImageTexture. Other textures work too, but getting their pixels from the GPU is slow.
//    The built-in font does not need that.
//  - 3D and custom shaders do nothing.
//  - A second rlBeginImage replaces the first, and so does a render target.
void rlBeginImage(RLImage image);
void rlEndImage(void);

// How new colors are combined with the ones that are already there
typedef enum RLBlendMode
{
    RLBM_ALPHA = 0,         // Covers what is behind it, as much as alpha says
    RLBM_ADD,               // Adds light, for fire, glows and lasers
    RLBM_MULTIPLY,          // Darkens, for shadows and light maps
    RLBM_SUBTRACT,          // Takes light away
    RLBM_REPLACE,           // Ignores what is there and also replaces the alpha, to erase parts of a render target

    RLBM_MAX
}RLBlendMode;

void rlBeginBlendMode(RLBlendMode mode);
void rlEndBlendMode(void);

// Only draws inside of the area. It is in window coordinates, or those of the render target. Cameras do not move it.
// Does not affect rlClearBackground. A second rlBeginScissor replaces the first.
void rlBeginScissor(RLRectangle2F area);
void rlEndScissor(void);

// All of these also end with the frame

// A picture of what was drawn to the window so far in this frame, in pixels, see rlGetWindowPixelSize.
// Call it after drawing and before rlEndFrame. It is slow, as it waits for the GPU to finish.
// Returns an image with NULL Pixels on failure. To save it to a file, see reylib_io_image_save.h.
RLImage rlTakeScreenshot(void);
```

## reylib_shaders.h

```c
// Shaders are small programs for the GPU, that decide the color of every pixel. They can also move vertices.
//
// They have to be compiled before the program runs, with tools/make_shader.py. See reylib_shader.hlsl for how to write them.
// The tool makes a C header, or a file for reylib_io_shader.h:
//
//     #include "glow.h"                                    // Made from glow.hlsl
//
//     RLShader glow = rlLoadShaderFromData(&GlowShader);
//     rlSetShaderFloat(glow, "Strength", 0.5f);
//
//     rlBeginShader(glow);
//     rlDrawTexture(texture, place, WHITE);
//     rlEndShader();

// Shaders that were compiled for another version can not be loaded, compile them again
#define RL_SHADER_VERSION 1

// The size of all values of one shader together, in bytes
#define RL_MAX_SHADER_VALUES_SIZE 4096

// Besides the one that is drawn
#define RL_MAX_SHADER_TEXTURES 7

// What is in RLShaderData. The tool fills all of this in.

typedef enum RLShaderFormat
{
    RLSF_DXIL = 0,          // Direct3D 12
    RLSF_SPIRV,             // Vulkan
    RLSF_MSL,               // Metal, as text that ends with a 0

    RLSF_MAX
}RLShaderFormat;

typedef enum RLShaderStage
{
    RLSS_VERTEX = 0,        // For shapes, textures and text
    RLSS_MESH,
    RLSS_BONE_MESH,
    RLSS_PIXEL,

    RLSS_MAX
}RLShaderStage;

typedef enum RLShaderValueType
{
    RLSV_FLOAT = 0,
    RLSV_INT                // Also for uint and bool
}RLShaderValueType;

typedef struct RLShaderCode
{
    const void* Code;
    uint32_t Size;
}RLShaderCode;

// A value in the shader that the program can set
typedef struct RLShaderValue
{
    char Name[32];
    RLShaderValueType Type;
    uint32_t Components;    // 1 to 4 for numbers and vectors, 16 for a matrix
    uint32_t Count;         // More than 1 for arrays
    uint32_t Offset;
}RLShaderValue;

typedef struct RLShaderTexture
{
    char Name[32];
    uint32_t Number;
}RLShaderTexture;

// A compiled shader in CPU memory
typedef struct RLShaderData
{
    uint32_t Version;
    RLShaderCode Codes[RLSF_MAX][RLSS_MAX];     // A format that is missing has NULL for all of them

    const RLShaderValue* Values;
    uint32_t ValueCount;
    uint32_t ValuesSize;

    const RLShaderTexture* Textures;
    uint32_t TextureCount;

    void* Memory;           // From rlMemAlloc, and has everything else in it. NULL if it is part of the program.
}RLShaderData;

void rlDestroyShaderData(RLShaderData data);

typedef struct RLShader
{
    void* Shader;           // NULL if it could not be created
}RLShader;

// To load shaders from files, see reylib_io_shader.h. The data is not needed afterwards.
RLShader rlLoadShaderFromData(const RLShaderData* data);
void rlDestroyShader(RLShader shader);

// Everything between these is drawn with the shader: textures, shapes, text, meshes and models.
// A second rlBeginShader replaces the first. Also ends with the frame. Without a shader to use it changes nothing.
// Render targets begin without one. To change a whole picture, draw it to a render target first, and then the texture of that with the shader.
void rlBeginShader(RLShader shader);
void rlEndShader(void);

// These set the values of a shader, by their name in RL_VALUES. They begin as 0.
// What was already drawn keeps the old values, so they can change between two things. Each change costs a draw call.
// Returns false if the shader has no value with that name, or it has another type. Arrays need rlSetShaderValues.
bool rlSetShaderFloat(RLShader shader, const char* name, float value);
bool rlSetShaderInt(RLShader shader, const char* name, int32_t value);    // Also for bool
bool rlSetShaderVector2F(RLShader shader, const char* name, RLVector2F value);
bool rlSetShaderVector3F(RLShader shader, const char* name, RLVector3F value);
bool rlSetShaderVector4F(RLShader shader, const char* name, RLVector4F value);
bool rlSetShaderColor(RLShader shader, const char* name, RLColor value);    // For a float4, or a float3 without the alpha. From 0 to 1.
bool rlSetShaderMatrix(RLShader shader, const char* name, const RLMatrix* value);

// For arrays and everything else. Count is the number of elements, which can be fewer than the array has.
// They have to be one after another without space between them, like an array of RLVector3F for a float3.
bool rlSetShaderValues(RLShader shader, const char* name, const void* values, uint32_t count);

// For RL_TEXTURE. The shader uses it until it is destroyed or another one is set, white takes its place if there is none.
// Changes to the Filter and Wrap of the texture need another call.
bool rlSetShaderTexture(RLShader shader, const char* name, RLTexture texture);
```

## reylib_shapes.h

```c
// 2d shapes. Plain rectangles are in reylib_drawing.h.
//
//  - Angles are in degrees. 0 points right and they go clockwise.
//  - Outlines are drawn inside the edge of the shape. Lines and splines are centered on their points.
//  - Curves get as many segments as they need for their size on the screen, including the zoom of the camera.
//  - Points can be in any order, clockwise or counter-clockwise.

void rlDrawPixel(RLPoint2F position, RLColor color);

// Lines

void rlDrawLine(RLPoint2F start, RLPoint2F end, float thickness, RLColor color);
void rlDrawLineDashed(RLPoint2F start, RLPoint2F end, float thickness, float dashLength, float gapLength, RLColor color);

// Connected lines with joined corners, very sharp corners are cut off. Closed also connects the last point to the first.
void rlDrawLineStrip(const RLPoint2F* points, uint32_t pointCount, bool closed, float thickness, RLColor color);

// Triangles

void rlDrawTriangle(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor color);
void rlDrawTriangleGradient(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLColor colorA, RLColor colorB, RLColor colorC);
void rlDrawTriangleOutline(RLPoint2F a, RLPoint2F b, RLPoint2F c, float thickness, RLColor color);

// Every triangle uses the first point
void rlDrawTriangleFan(const RLPoint2F* points, uint32_t pointCount, RLColor color);

// Every triangle uses the last two points of the one before
void rlDrawTriangleStrip(const RLPoint2F* points, uint32_t pointCount, RLColor color);

// Rectangles

void rlDrawRectangleOutline(RLRectangle2F rectangle, float thickness, RLColor color);

// Center is the point to rotate around, relative to the upper left corner, the same as for textures
void rlDrawRectangleRotated(RLRectangle2F rectangle, float rotation, RLPoint2F center, RLColor color);

void rlDrawRectangleGradient(RLRectangle2F rectangle, RLColor topLeft, RLColor topRight, RLColor bottomRight, RLColor bottomLeft);

// The radius of the corners is limited to half of the shorter side
void rlDrawRectangleRounded(RLRectangle2F rectangle, float radius, RLColor color);
void rlDrawRectangleRoundedOutline(RLRectangle2F rectangle, float radius, float thickness, RLColor color);

// Circles

void rlDrawCircle(RLPoint2F center, float radius, RLColor color);
void rlDrawCircleGradient(RLPoint2F center, float radius, RLColor inner, RLColor outer);
void rlDrawCircleOutline(RLPoint2F center, float radius, float thickness, RLColor color);

// A slice of a circle
void rlDrawCircleSector(RLPoint2F center, float radius, float startAngle, float endAngle, RLColor color);
void rlDrawCircleSectorOutline(RLPoint2F center, float radius, float startAngle, float endAngle, float thickness, RLColor color);

void rlDrawEllipse(RLPoint2F center, RLVector2F radius, RLColor color);
void rlDrawEllipseOutline(RLPoint2F center, RLVector2F radius, float thickness, RLColor color);

// Use 0 and 360 for the whole ring
void rlDrawRing(RLPoint2F center, float innerRadius, float outerRadius, float startAngle, float endAngle, RLColor color);
void rlDrawRingOutline(RLPoint2F center, float innerRadius, float outerRadius, float startAngle, float endAngle, float thickness, RLColor color);

// Polygons with equal sides. The first corner points right, rotation turns it clockwise.

void rlDrawPolygon(RLPoint2F center, uint32_t sides, float radius, float rotation, RLColor color);
void rlDrawPolygonOutline(RLPoint2F center, uint32_t sides, float radius, float rotation, float thickness, RLColor color);

// Splines. For straight lines use rlDrawLineStrip.

// Smooth curves that need at least 4 points. Basis does not touch the points,
// CatmullRom goes through all but the first and the last.
void rlDrawSplineBasis(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);
void rlDrawSplineCatmullRom(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);

// Points on the curve with one control point between them: point, control, point, control, point...
void rlDrawSplineBezierQuadratic(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);

// Points on the curve with two control points between them: point, control, control, point...
void rlDrawSplineBezierCubic(const RLPoint2F* points, uint32_t pointCount, float thickness, RLColor color);

// The position on one segment of a spline, amount goes from 0 to 1

RLPoint2F rlGetSplinePointBasis(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, float amount);
RLPoint2F rlGetSplinePointCatmullRom(RLPoint2F a, RLPoint2F b, RLPoint2F c, RLPoint2F d, float amount);
RLPoint2F rlGetSplinePointBezierQuadratic(RLPoint2F start, RLPoint2F control, RLPoint2F end, float amount);
RLPoint2F rlGetSplinePointBezierCubic(RLPoint2F start, RLPoint2F startControl, RLPoint2F endControl, RLPoint2F end, float amount);
```

## reylib_shapes_3d.h

```c
// 3d shapes. They only draw between rlBeginCamera3D and rlEndCamera3D, see reylib_camera.h.
//
//  - The thickness of lines and the size of points are the same at every distance, in window coordinates.
//    For lines with a real thickness in the world use a cylinder.
//  - Closed shapes can not be seen from the inside. Triangles, circles and planes are visible from both sides.
//  - Filled curves get as many segments as they need for their size on the screen. Outlines have the number that is given.
//  - There is no light, so every side of a shape has the same color. Outlines make them easier to see.
//  - To turn a shape use rlBeginTransform3D.
//
// Lines

void rlDrawLine3D(RLPoint3F start, RLPoint3F end, float thickness, RLColor color);

// A square that always faces the camera
void rlDrawPoint3D(RLPoint3F position, float size, RLColor color);

// As far as the camera can see
void rlDrawRay(RLRay ray, float thickness, RLColor color);

// Squares on the ground around the origin, where Y is 0. Squares is their number along each side.
void rlDrawGrid(uint32_t squares, float squareSize, RLColor color);

// Flat shapes

void rlDrawTriangle3D(RLPoint3F a, RLPoint3F b, RLPoint3F c, RLColor color);

// Every triangle uses the last two points of the one before
void rlDrawTriangleStrip3D(const RLPoint3F* points, uint32_t pointCount, RLColor color);

// The normal points away from the flat side, use the Y axis for a circle on the ground
void rlDrawCircle3D(RLPoint3F center, float radius, RLVector3F normal, RLColor color);
void rlDrawCircleOutline3D(RLPoint3F center, float radius, RLVector3F normal, float thickness, RLColor color);

// Level like the ground. The size is along X and Z.
void rlDrawPlane(RLPoint3F center, RLVector2F size, RLColor color);

// Closed shapes

// The size is the whole length of each side
void rlDrawCube(RLPoint3F center, RLVector3F size, RLColor color);
void rlDrawCubeOutline(RLPoint3F center, RLVector3F size, float thickness, RLColor color);

void rlDrawBoundingBox(RLBoundingBox box, float thickness, RLColor color);

void rlDrawSphere(RLPoint3F center, float radius, RLColor color);

// Rings are the rows from the top to the bottom, slices go around. The top points along the Y axis.
void rlDrawSphereOutline(RLPoint3F center, float radius, uint32_t rings, uint32_t slices, float thickness, RLColor color);

// Start and end are the middle of its flat sides. With a radius of 0 at one end it is a cone.
void rlDrawCylinder(RLPoint3F start, RLPoint3F end, float startRadius, float endRadius, RLColor color);
void rlDrawCylinderOutline(RLPoint3F start, RLPoint3F end, float startRadius, float endRadius, uint32_t slices, float thickness, RLColor color);

// A cylinder with round ends. Start and end are the middle of the half spheres, rings is the number of rows of each.
void rlDrawCapsule(RLPoint3F start, RLPoint3F end, float radius, RLColor color);
void rlDrawCapsuleOutline(RLPoint3F start, RLPoint3F end, float radius, uint32_t rings, uint32_t slices, float thickness, RLColor color);
```

## reylib_text.h

```c
// Text and fonts. All text is UTF-8.
//
//  - Fonts are passed by const pointer in C, in C++ also by const reference.
//    NULL is the built-in font, which has the ASCII characters and looks best at sizes that are multiples of 10,
//    and rough when it is rotated.
//  - To load fonts from files, see reylib_io_font.h.
//  - \n begins a new line, \t is as wide as 4 spaces.

// One character of a font
typedef struct RLGlyph
{
    uint32_t Codepoint;         // The Unicode number of the character

    RLRectangle2F Source;       // Where it is in the texture
    RLVector2F Offset;          // From the current position at the top of the line to the upper left corner
    float Advance;              // How far it moves the current position
}RLGlyph;

// Moves two characters closer together or further apart
typedef struct RLKerning
{
    uint32_t Left;
    uint32_t Right;
    float Advance;
}RLKerning;

// Glyphs and Kernings have to come from rlMemAlloc, rlDestroyFont frees them.
// All sizes are for text that is drawn at Size, other sizes are scaled from there.
typedef struct RLFont
{
    RLTexture Texture;          // White, with the shape of the glyphs in the alpha channel

    float Size;                 // The size that the glyphs were made for, in pixels
    float LineHeight;           // The distance from one line to the next
    float LetterSpacing;        // Extra space between characters

    RLGlyph* Glyphs;            // Sorted by Codepoint
    uint32_t GlyphCount;

    RLKerning* Kernings;        // Sorted by Left, then by Right. Can be NULL.
    uint32_t KerningCount;
}RLFont;

// Before the app has started it can only be drawn to images, see rlBeginImage. Must not be destroyed.
const RLFont* rlGetDefaultFont(void);

// Also clears the structure, so doing it twice is safe
void rlDestroyFont(RLFont* font);

// Returns the replacement character or ? if the font does not have the character, and NULL if it has none of them
const RLGlyph* rlGetGlyph(const RLFont* font, uint32_t codepoint);

// The position is the upper left corner of the text, size is its height in pixels
void rlDrawText(const RLFont* font, const char* text, RLPoint2F position, float size, RLColor color);

// Rotation is clockwise in degrees. Center is the point to rotate around, relative to the upper left corner.
void rlDrawTextRotated(const RLFont* font, const char* text, RLPoint2F position, float size, float rotation, RLPoint2F center, RLColor color);

void rlDrawCodepoint(const RLFont* font, uint32_t codepoint, RLPoint2F position, float size, RLColor color);

// The width of the longest line and the height of all lines
RLVector2F rlMeasureText(const RLFont* font, const char* text, float size);

// Draws the frames per second with the built-in font
void rlDrawFPS(RLPoint2F position, RLColor color);

// Returns the character that text points to and moves text behind it.
// Returns 0 at the end of the text, and the replacement character 0xFFFD for bytes that are not valid.
uint32_t rlGetNextCodepoint(const char** text);
uint32_t rlGetCodepointCount(const char* text);

// Writes the character and a 0 to buffer. Returns the number of bytes without the 0.
uint32_t rlCodepointToUTF8(uint32_t codepoint, char buffer[5]);
```

## reylib_textures.h

```c
// How a texture looks when it is not drawn at its original size
typedef enum RLTextureFilter
{
    RLTF_LINEAR = 0,        // Smooth
    RLTF_NEAREST            // Hard pixels, for pixel art
}RLTextureFilter;

// What is outside of the texture, when the source rectangle is larger than it
typedef enum RLTextureWrap
{
    RLTW_CLAMP = 0,         // The color of the edge goes on
    RLTW_REPEAT,            // The texture starts again, for floors and backgrounds
    RLTW_MIRROR             // The same with every second one flipped
}RLTextureWrap;

typedef struct RLTexture
{
    void* Texture;              // NULL if it could not be created
    RLRectangle2F Bounds;

    // These can be changed at any time
    RLTextureFilter Filter;
    RLTextureWrap Wrap;

    uint32_t MipmapCount;       // 1 is only the texture itself. 0 if it belongs to a render target.

    const RLImage* Image;       // Normally NULL, see rlMakeImageTexture
}RLTexture;

// To load textures from files, see reylib_io_image.h. Loading and destroying them works in any thread, everything else only in the main one.
RLTexture rlLoadTextureFromImage(RLImage image);

// Also stores smaller versions of the texture. They keep it from flickering when it is drawn much smaller,
// for example when a camera zooms out. Takes a third more memory.
RLTexture rlLoadTextureFromImageWithMipmaps(RLImage image);

void rlDestroyTexture(RLTexture texture);

// Replaces the pixels. For video, or a picture that is made in code. The image has to be as large as the texture.
// Returns false on failure. The texture of a render target can not be updated, draw to it instead.
bool rlUpdateTexture(RLTexture texture, RLImage image);

// Replaces a part that is as large as the image, with its upper left corner at x and y. It has to fit in the texture.
bool rlUpdateTextureArea(RLTexture texture, RLImage image, uint32_t x, uint32_t y);

// Gets the pixels back from the GPU, also those of a render target. This is slow, as it waits for the GPU to finish.
// Returns an image with NULL Pixels on failure. Destroy it with rlDestroyImage.
RLImage rlLoadImageFromTexture(RLTexture texture);

// For drawing one image to another, between rlBeginImage and rlEndImage. All functions that draw textures can use it there,
// but not in the window or a render target. Nothing is copied, so the image has to stay where it is. Do not destroy the texture.
RLTexture rlMakeImageTexture(const RLImage* image);
```
