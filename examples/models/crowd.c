// crowd.c : Hundreds of characters that all move on their own

#include "examples.h"
#include "walker.h"

#define COUNT 900

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - crowd", RLWF_RESIZABLE))
        return 1;

    RLModel walker = MakeWalker();
    static RLPose poses[COUNT];
    static RLMatrix places[COUNT];
    static float starts[COUNT];
    for (int i = 0; i < COUNT; i++)
    {
        poses[i] = rlNewPose(&walker);
        starts[i] = exRandomFloat(0, 10);
    }

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 12, 26 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float time = (float)rlGetTime();
        for (int i = 0; i < COUNT; i++)
        {
            // Circles around the middle, those on the outside run
            int ring = i % 15;
            float radius = 4 + ring * 1.4f, speed = ring > 7 ? 4.0f : 1.6f;
            float angle = i / 15 * 2 * RL_PI / (COUNT / 15) + time * speed / radius;
            const RLAnimation* animation = walker.AnimationCount ? &walker.Animations[ring > 7 ? 2 : 1] : NULL;
            rlAnimatePose(&poses[i], animation, time + starts[i], true);
            places[i] = rlMatrixCompose((RLPoint3F){ sinf(angle) * radius, 0, cosf(angle) * radius }, rlQuaternionFromAxisAngle((RLVector3F){ 0, 1, 0 }, angle + RL_PI / 2), (RLVector3F){ 1, 1, 1 });
        }

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlDrawCircle3D((RLPoint3F){ 0, 0, 0 }, 60, (RLVector3F){ 0, 1, 0 }, LIME);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        rlDrawModelInstanced(&walker, poses, places, COUNT, WHITE);
        rlEndCamera3D();
        rlDrawText(NULL, exText("%d characters in one draw call", COUNT), (RLPoint2F){ 20, 20 }, 20, DARKBLUE);
        rlDrawFPS((RLPoint2F){ 860, 20 }, DARKBLUE);

        rlEndFrame();
    }

    for (int i = 0; i < COUNT; i++)
        rlDestroyPose(poses[i]);
    rlDestroyModel(&walker);
    rlShutdown();
    return 0;
}
