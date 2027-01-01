// texture_mask.c : Holes in a mesh that move over it

#include "examples.h"
#include "mask.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - texture mask", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&MaskShader);
    RLImage image = rlNewImage(256, 256, false, WHITE);
    rlBeginImage(image);
    for (int i = 0; i < 16; i++)
        rlDrawCircle((RLPoint2F){ i % 4 * 64.0f + 32, i / 4 * 64.0f + 32 }, 22, BLACK);
    rlEndImage();
    RLTexture mask = exMakeTexture(image);
    mask.Wrap = RLTW_REPEAT;
    rlSetShaderTexture(shader, "Mask", mask);

    RLMesh ring = exMakeMesh(rlNewMeshDataTorus(1.3f, 0.55f, 32, 64));
    RLMesh ball = exMakeMesh(rlNewMeshDataSphere(0.6f, 24, 48));
    RLMaterial material = RLMaterialDefault, ballMaterial = RLMaterialDefault;
    material.Color = ORANGE;
    material.IsTwoSided = true;     // The inside can be seen through the holes
    ballMaterial.Color = BLUE;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 3, 4.5f };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlSetShaderVector2F(shader, "Offset", (RLVector2F){ (float)rlGetTime() * 0.1f, (float)rlGetTime() * 0.05f });
        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 100, 100, 110, 255 });
        rlDrawMesh(&ball, &ballMaterial, NULL);
        rlBeginShader(shader);
        rlDrawMesh(&ring, &material, NULL);
        rlEndShader();
        rlEndCamera3D();
        rlDrawTexture(mask, (RLRectangle2F){ 20, 60, 100, 100 }, WHITE);
        rlDrawText(NULL, "This texture makes the holes", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(mask);
    rlDestroyMesh(ring);
    rlDestroyMesh(ball);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
