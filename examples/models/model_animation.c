// model_animation.c : Plays the animations of a character

#include "examples.h"
#include "walker.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - model animation", RLWF_RESIZABLE))
        return 1;

    RLModel walker = MakeWalker();
    RLPose pose = rlNewPose(&walker);
    uint32_t selected = 1;
    bool showBones = false;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 2.5f, 2, 4 };
    camera.Target = (RLPoint3F){ 0, 1.1f, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        if (walker.AnimationCount)
        {
            if (rlIsPhysicalKeyPressed(RLPK_SPACE))
                selected = (selected + 1) % walker.AnimationCount;
            // The graphics card bends the mesh, only the bones are calculated here
            rlAnimatePose(&pose, &walker.Animations[selected], (float)rlGetTime(), true);
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, LIGHTGRAY);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        rlDrawModelPose(&walker, &pose, NULL, WHITE);
        rlEndLights();
        if (showBones)
        {
            // In front of the character
            rlClearDepth();
            for (uint32_t i = 0; i < pose.BoneCount; i++)
            {
                RLMatrix bone = rlGetPoseBoneMatrix(&pose, i);
                RLPoint3F place = rlVector3FTransform((RLPoint3F){ 0, 0, 0 }, &bone);
                rlDrawSphere(place, 0.035f, RED);
                if (walker.Bones[i].Parent >= 0)
                {
                    bone = rlGetPoseBoneMatrix(&pose, (uint32_t)walker.Bones[i].Parent);
                    rlDrawLine3D(rlVector3FTransform((RLPoint3F){ 0, 0, 0 }, &bone), place, 3, ORANGE);
                }
            }
        }
        rlEndCamera3D();

        if (walker.AnimationCount)
            rlDrawText(NULL, exText("Space: %s", walker.Animations[selected].Name), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        showBones = exCheckBox((RLPoint2F){ 20, 50 }, "Show the bones", showBones);

        rlEndFrame();
    }

    rlDestroyPose(pose);
    rlDestroyModel(&walker);
    rlShutdown();
    return 0;
}
