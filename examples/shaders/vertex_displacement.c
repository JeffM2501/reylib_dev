// vertex_displacement.c : A ball that is changed by the graphics card

#include "examples.h"
#include "displacement.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - vertex displacement", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&DisplacementShader);
    RLMesh ball = exMakeMesh(rlNewMeshDataSphere(1.5f, 128, 256));
    RLMaterial material = RLMaterialDefault;
    material.Color = ORANGE;
    material.Shininess = 0.6f;
    float strength = 0.4f;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 2, 5 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlSetShaderFloat(shader, "Time", (float)rlGetTime());
        rlSetShaderFloat(shader, "Strength", strength);
        rlClearBackground(DARKBLUE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 80, 80, 110, 255 });
        rlBeginShader(shader);
        rlDrawMesh(&ball, &material, NULL);
        rlEndShader();
        rlEndCamera3D();
        strength = exSlider((RLRectangle2F){ 20, 50, 300, 28 }, "Strength", strength, 0, 1);
        rlDrawText(NULL, exText("%u vertices, they never change in memory", ball.VertexCount), (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyMesh(ball);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
