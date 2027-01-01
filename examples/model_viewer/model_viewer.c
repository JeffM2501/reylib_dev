// model_viewer.c : Shows a model file. Start it with the path of a glTF, GLB or OBJ file:
//
//     model_viewer path/to/model.glb
//
// The left and right arrow keys go through its animations, and space pauses them.

#include "reylib.h"

#include <stdio.h>

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

#define REYLIB_IO_MODEL_IMPLEMENTATION
#include "reylib_io_model.h"

// Shown without a file
static const char House[] =
    "v -1 0 1\nv 1 0 1\nv 1 0 -1\nv -1 0 -1\n"
    "v -1 1 1\nv 1 1 1\nv 1 1 -1\nv -1 1 -1\n"
    "v 0 1.8 1\nv 0 1.8 -1\n"
    "f 1 2 6 9 5\nf 2 3 7 6\nf 3 4 8 10 7\nf 4 1 5 8\nf 4 3 2 1\n"
    "usemtl roof\nf 6 7 10 9\nf 8 5 9 10\n";

int main(int argc, char** argv)
{
    if (!rlInitAppSimple(1000, 700, "reylib model viewer", RLWF_RESIZABLE))
        return 1;

    RLModel model = { 0 };
    if (argc > 1)
    {
        model = rlLoadModel(argv[1]);
    }
    else
    {
        RLModelData data = rlLoadModelDataFromMemory(House, sizeof(House) - 1);
        if (data.MaterialCount == 2)
            data.Materials[1].Material.Color = MAROON;
        model = rlLoadModelFromData(&data);
        rlDestroyModelData(&data);
    }

    // Look at all of it, no matter how large it is
    RLPoint3F center = rlVector3FLerp(model.Bounds.Min, model.Bounds.Max, 0.5f);
    float size = rlVector3FDistance(model.Bounds.Min, model.Bounds.Max);
    if (size <= 0)
        size = 1;

    RLCamera3D camera = { 0 };
    camera.Target = center;
    camera.Position = rlVector3FAdd(center, (RLVector3F){ size * 0.6f, size * 0.5f, size * 1.1f });
    camera.NearPlane = size * 0.01f;
    camera.FarPlane = size * 100;

    // Two poses, to change smoothly from one animation to the next
    RLPose pose = rlNewPose(&model), previousPose = rlNewPose(&model);
    uint32_t animation = 0, previousAnimation = 0;
    float time = 0, previousTime = 0, change = 1;
    bool isPaused = false;

    char text[300];
    if (model.Parts)
        snprintf(text, sizeof(text), "%u parts, %u meshes, %u materials, %u textures\nLeft button: turn\nWheel: closer and further", model.PartCount, model.MeshCount, model.MaterialCount, model.TextureCount);
    else
        snprintf(text, sizeof(text), "This file could not be loaded.");

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLVector2F turn = { 0 };
        if (rlIsMouseButtonDown(RLMB_LEFT))
            turn = rlGetMouseDelta();
        rlOrbitCamera3D(&camera, turn.X * 0.4f, -turn.Y * 0.4f, powf(0.9f, rlGetMouseWheelMove().Y));

        if (model.AnimationCount > 0)
        {
            int step = (int)rlIsPhysicalKeyPressed(RLPK_RIGHT) - (int)rlIsPhysicalKeyPressed(RLPK_LEFT);
            if (step != 0)
            {
                previousAnimation = animation;
                previousTime = time;
                animation = (animation + model.AnimationCount + step) % model.AnimationCount;
                time = 0;
                change = 0;
            }
            if (rlIsPhysicalKeyPressed(RLPK_SPACE))
                isPaused = !isPaused;

            float frameTime = isPaused ? 0 : rlGetFrameTime();
            time += frameTime;
            previousTime += frameTime;
            change = rlClamp(change + rlGetFrameTime() * 4, 0, 1);

            rlAnimatePose(&pose, &model.Animations[animation], time, true);
            if (change < 1)
            {
                rlAnimatePose(&previousPose, &model.Animations[previousAnimation], previousTime, true);
                rlBlendPose(&pose, &previousPose, 1 - change);
            }
        }

        rlClearBackground(DARKGRAY);
        rlBeginCamera3D(&camera);

        // One light from above, and one from where we are
        RLLight lights[2];
        lights[0] = rlMakeDirectionalLight((RLVector3F){ -1, -2, -1 }, WHITE);
        lights[0].Brightness = 0.6f;
        lights[1] = rlMakeDirectionalLight(rlVector3FSubtract(camera.Target, camera.Position), WHITE);
        lights[1].Brightness = 0.3f;
        rlBeginLights(lights, 2, (RLColor){ 70, 70, 80, 255 });
        rlDrawModelPose(&model, &pose, NULL, WHITE);
        rlEndCamera3D();

        rlDrawText(NULL, text, (RLPoint2F){ 10, 10 }, 20, WHITE);
        if (model.AnimationCount > 0)
        {
            char line[200];
            snprintf(line, sizeof(line), "Animation %u of %u: %s\nArrow keys: next one\nSpace: pause", animation + 1, model.AnimationCount, model.Animations[animation].Name);
            rlDrawText(NULL, line, (RLPoint2F){ 10, 120 }, 20, WHITE);
        }
        rlEndFrame();
    }

    rlDestroyPose(pose);
    rlDestroyPose(previousPose);
    rlDestroyModel(&model);
    rlShutdown();
    return 0;
}
