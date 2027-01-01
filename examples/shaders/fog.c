// fog.c : Fog that hides what is far away

#include "examples.h"
#include "fog.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - fog", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&FogShader);
    RLMesh column = exMakeMesh(rlNewMeshDataCylinder(0.5f, 0.4f, 4, 24));
    RLMesh ground = exMakeMesh(rlNewMeshDataPlane((RLVector2F){ 200, 200 }, 1, 1));
    const RLColor fog = { 170, 180, 195, 255 };
    float density = 0.06f;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 1.8f, 12 };
    camera.Target = (RLPoint3F){ 0, 1.6f, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.5f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        float speed = 5 * rlGetFrameTime();
        rlMoveCamera3D(&camera, (RLVector3F){ (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * speed, 0, (rlIsPhysicalKeyDown(RLPK_W) - rlIsPhysicalKeyDown(RLPK_S)) * speed }, true);
        rlTurnCamera3D(&camera, (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * 90 * rlGetFrameTime(), 0);
        rlSetShaderColor(shader, "FogColor", fog);
        rlSetShaderFloat(shader, "Density", density);

        // The background has the same color
        rlClearBackground(fog);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 100, 100, 110, 255 });
        rlBeginShader(shader);
        RLMaterial material = RLMaterialDefault;
        material.Color = DARKGREEN;
        rlDrawMesh(&ground, &material, NULL);
        for (int i = 0; i < 60; i++)
        {
            RLMatrix place = rlMatrixTranslate(i % 2 ? 3.0f : -3.0f, 0, 10 - i / 2 * 4.0f);
            material.Color = BEIGE;
            rlDrawMesh(&column, &material, &place);
        }
        rlEndShader();
        rlEndCamera3D();
        density = exSlider((RLRectangle2F){ 20, 50, 300, 28 }, "Density", density, 0, 0.2f);
        rlDrawText(NULL, "WASD and the arrow keys: move and turn", (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyMesh(column);
    rlDestroyMesh(ground);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
