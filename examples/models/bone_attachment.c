// bone_attachment.c : Things that a character carries

#include "examples.h"
#include "walker.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - bone attachment", RLWF_RESIZABLE))
        return 1;

    RLModel walker = MakeWalker();
    RLPose pose = rlNewPose(&walker);
    RLMesh cone = exMakeMesh(rlNewMeshDataCylinder(0.26f, 0, 0.5f, 24));
    RLMesh stick = exMakeMesh(rlNewMeshDataCylinder(0.03f, 0.03f, 0.9f, 12));
    RLMesh ball = exMakeMesh(rlNewMeshDataSphere(0.12f, 12, 24));
    bool hasHat = true, hasStick = true;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ -2.5f, 2, 4 };
    camera.Target = (RLPoint3F){ 0, 1.2f, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlAnimatePose(&pose, rlFindAnimation(&walker, "Walk"), (float)rlGetTime(), true);

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(10, 1, LIGHTGRAY);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        rlDrawModelPose(&walker, &pose, NULL, WHITE);

        // First comes the place on the bone, then the bone moves it
        if (pose.BoneCount)
        {
            RLMaterial material = RLMaterialDefault;
            RLMatrix head = rlGetPoseBoneMatrix(&pose, WB_HEAD), hand = rlGetPoseBoneMatrix(&pose, WB_RIGHT_ELBOW);
            if (hasHat)
            {
                RLMatrix place = rlMatrixTranslate(0, 0.4f, 0);
                place = rlMatrixMultiply(&head, &place);
                material.Color = VIOLET;
                rlDrawMesh(&cone, &material, &place);
            }
            if (hasStick)
            {
                RLMatrix place = rlMatrixCompose((RLPoint3F){ -0.05f, -0.3f, -0.2f }, rlQuaternionFromAxisAngle((RLVector3F){ 1, 0, 0 }, RL_PI / 2), (RLVector3F){ 1, 1, 1 });
                place = rlMatrixMultiply(&hand, &place);
                material.Color = BROWN;
                rlDrawMesh(&stick, &material, &place);
                RLMatrix end = rlMatrixTranslate(0, 0.9f, 0);
                end = rlMatrixMultiply(&place, &end);
                material.Color = GOLD;
                rlDrawMesh(&ball, &material, &end);
            }
        }
        rlEndCamera3D();
        hasHat = exCheckBox((RLPoint2F){ 20, 20 }, "Hat", hasHat);
        hasStick = exCheckBox((RLPoint2F){ 20, 50 }, "Stick", hasStick);

        rlEndFrame();
    }

    rlDestroyMesh(cone);
    rlDestroyMesh(stick);
    rlDestroyMesh(ball);
    rlDestroyPose(pose);
    rlDestroyModel(&walker);
    rlShutdown();
    return 0;
}
