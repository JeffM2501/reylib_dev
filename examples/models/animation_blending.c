// animation_blending.c : Goes from one animation to another, and mixes two of them

#include "examples.h"
#include "walker.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - animation blending", RLWF_RESIZABLE))
        return 1;

    RLModel walker = MakeWalker();
    RLPose pose = rlNewPose(&walker), other = rlNewPose(&walker);
    const RLAnimation* stand = rlFindAnimation(&walker, "Stand");
    const RLAnimation* walk = rlFindAnimation(&walker, "Walk");
    const RLAnimation* run = rlFindAnimation(&walker, "Run");
    const RLAnimation* wave = rlFindAnimation(&walker, "Wave");
    float speed = 0.5f, step = 0, waving = 0;
    bool isWaving = true;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 3, 2, 4 };
    camera.Target = (RLPoint3F){ 0, 1.1f, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);

        // Walking and running have to be at the same step, so the time goes from 0 to 1 for both
        step = fmodf(step + rlGetFrameTime() * rlLerp(0.8f, 1.7f, speed), 1);
        rlAnimatePose(&pose, stand, (float)rlGetTime(), true);
        if (walk && run && wave)
        {
            rlAnimatePose(&other, walk, step * walk->Duration, true);
            rlBlendPose(&pose, &other, rlClamp(speed * 2, 0, 1));
            rlAnimatePose(&other, run, step * run->Duration, true);
            rlBlendPose(&pose, &other, rlClamp(speed * 2 - 1, 0, 1));

            // Only the arm waves, the rest goes on with what it does
            waving = rlClamp(waving + (isWaving ? 4 : -4) * rlGetFrameTime(), 0, 1);
            rlAnimatePose(&other, wave, (float)rlGetTime(), true);
            rlBlendPoseBranch(&pose, &other, WB_LEFT_ARM, waving);
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, LIGHTGRAY);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        rlDrawModelPose(&walker, &pose, NULL, WHITE);
        rlEndCamera3D();

        rlDrawText(NULL, "Stand", (RLPoint2F){ 20, 20 }, 10, DARKGRAY);
        rlDrawText(NULL, "Walk", (RLPoint2F){ 160, 20 }, 10, DARKGRAY);
        rlDrawText(NULL, "Run", (RLPoint2F){ 303, 20 }, 10, DARKGRAY);
        speed = exSlider((RLRectangle2F){ 20, 36, 300, 28 }, "Speed", speed, 0, 1);
        isWaving = exCheckBox((RLPoint2F){ 20, 78 }, "Wave", isWaving);

        rlEndFrame();
    }

    rlDestroyPose(pose);
    rlDestroyPose(other);
    rlDestroyModel(&walker);
    rlShutdown();
    return 0;
}
