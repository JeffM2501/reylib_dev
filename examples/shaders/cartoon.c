// cartoon.c : Light and lines as in a cartoon

#include "examples.h"
#include "scene.h"
#include "cel.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - cartoon", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&CelShader);
    RLMesh ring = exMakeMesh(rlNewMeshDataTorus(1, 0.4f, 24, 48)), ball = exMakeMesh(rlNewMeshDataSphere(1, 24, 48));
    RLMesh ground = exMakeMesh(rlNewMeshDataPlane((RLVector2F){ 30, 30 }, 1, 1));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 4, 7 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);
    float steps = 3;

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        steps = rlClamp(steps + rlIsPhysicalKeyPressed(RLPK_UP) - rlIsPhysicalKeyPressed(RLPK_DOWN), 1, 10);
        float time = (float)rlGetTime();

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 70, 70, 80, 255 });
        rlBeginShader(shader);
        rlSetShaderFloat(shader, "Steps", steps);
        RLMaterial material = RLMaterialDefault;
        material.IsTwoSided = true;
        rlSetShaderFloat(shader, "LineWidth", 0);
        material.Color = LIME;
        rlDrawMesh(&ground, &material, NULL);
        for (int line = 0; line < 2; line++)
        {
            // The first time with colors, and then a little larger for the lines
            rlSetShaderFloat(shader, "LineWidth", line ? 0.03f : 0);
            for (int i = 0; i < 3; i++)
            {
                RLMatrix place = rlMatrixCompose((RLPoint3F){ (i - 1) * 2.8f, 1.5f, 0 }, rlQuaternionFromEuler((RLVector3F){ time + i, time * 0.6f, 0 }), (RLVector3F){ 1, 1, 1 });
                material.Color = i == 0 ? RED : i == 1 ? GOLD : VIOLET;
                rlDrawMesh(i == 1 ? &ball : &ring, &material, &place);
            }
        }
        rlEndShader();
        rlEndCamera3D();
        rlDrawText(NULL, exText("Up and down: %.0f steps of light", steps), (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyMesh(ring);
    rlDestroyMesh(ball);
    rlDestroyMesh(ground);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
