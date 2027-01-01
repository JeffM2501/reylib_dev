// orthographic.c : The same scene with and without perspective

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - orthographic", RLWF_RESIZABLE))
        return 1;

    RLMesh cube = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 1, 1, 1 }));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 10, 9, 10 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.2f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            camera.Projection = camera.Projection == RLCP_PERSPECTIVE ? RLCP_ORTHOGRAPHIC : RLCP_PERSPECTIVE;
        // In degrees with perspective, and in units of the world without
        camera.FieldOfView = camera.Projection == RLCP_PERSPECTIVE ? 45.0f : 13.0f;

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(12, 1, LIGHTGRAY);
        rlBeginLights(&sun, 1, (RLColor){ 120, 120, 130, 255 });
        for (int i = 0; i < 25; i++)
        {
            RLMaterial material = RLMaterialDefault;
            material.Color = rlColorFromHSV(i * 14.0f, 0.5f, 1);
            float height = 0.5f + (i * 7 % 5) * 0.6f;
            RLMatrix place = rlMatrixCompose((RLPoint3F){ (i % 5 - 2) * 2.0f, height / 2, (i / 5 - 2) * 2.0f }, RLQuaternionIdentity, (RLVector3F){ 1.2f, height, 1.2f });
            rlDrawMesh(&cube, &material, &place);
        }
        rlEndCamera3D();
        rlDrawText(NULL, camera.Projection == RLCP_PERSPECTIVE ? "Space: perspective" : "Space: orthographic", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyMesh(cube);
    rlShutdown();
    return 0;
}
