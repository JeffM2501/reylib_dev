// physically_based.c : Metal and plastic, from smooth to rough

#include "examples.h"
#include "physical.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - physically based", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&PhysicalShader);
    RLMesh ball = exMakeMesh(rlNewMeshDataSphere(0.45f, 48, 96));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 0.5f, 7 };
    camera.FieldOfView = 40;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonDown(RLMB_LEFT))
            rlOrbitCamera3D(&camera, rlGetMouseDelta().X * 0.3f, -rlGetMouseDelta().Y * 0.3f, 1);
        float time = (float)rlGetTime();
        const RLLight lights[2] = { rlMakeDirectionalLight((RLVector3F){ -0.5f, -0.8f, -0.8f }, WHITE), rlMakePointLight((RLPoint3F){ cosf(time) * 4, sinf(time) * 2, 3 }, 12, ORANGE) };

        rlClearBackground((RLColor){ 60, 65, 75, 255 });
        rlBeginCamera3D(&camera);
        rlBeginLights(lights, 2, BLACK);
        rlBeginShader(shader);
        for (int i = 0; i < 28; i++)
        {
            // Each row has another material, and it gets rougher to the right
            int column = i % 7, row = i / 7;
            RLMaterial material = RLMaterialDefault;
            material.Color = row == 0 ? (RLColor){ 255, 215, 130, 255 } : row == 1 ? (RLColor){ 240, 170, 140, 255 } : row == 2 ? RED : SKYBLUE;
            rlSetShaderFloat(shader, "Metalness", row < 2 ? 1.0f : 0.0f);
            rlSetShaderFloat(shader, "Roughness", column / 6.0f);
            RLMatrix place = rlMatrixTranslate((column - 3) * 1.1f, (1.5f - row) * 1.1f, 0);
            rlDrawMesh(&ball, &material, &place);
        }
        rlEndShader();
        rlEndCamera3D();
        rlDrawText(NULL, "Gold, copper and two plastics. Rougher to the right.", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyMesh(ball);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
