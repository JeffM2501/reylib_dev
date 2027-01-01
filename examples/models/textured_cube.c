// textured_cube.c : A box with a different picture on every side

#include "examples.h"
#include "faces.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - textured cube", RLWF_RESIZABLE))
        return 1;

    // All six pictures are in one texture, 3 next to each other
    RLImage image = rlNewImage(384, 256, false, BEIGE);
    rlBeginImage(image);
    for (int i = 0; i < 6; i++)
    {
        float x = i % 3 * 128.0f, y = i / 3 * 128.0f;
        rlDrawRectangle((RLRectangle2F){ x + 6, y + 6, 116, 116 }, rlColorFromHSV(i * 60.0f, 0.5f, 0.9f));
        for (int dot = 0; dot <= i; dot++)
            rlDrawCircle((RLPoint2F){ x + 64 + (i == 0 ? 0 : cosf(dot * 2 * RL_PI / (i + 1)) * 34), y + 64 + (i == 0 ? 0 : sinf(dot * 2 * RL_PI / (i + 1)) * 34) }, 11, WHITE);
    }
    rlEndImage();
    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(image);

    // Opposite sides are 7 together
    const int numbers[6] = { 0, 5, 1, 4, 2, 3 };
    RLMeshData data = NewFaces(6);
    for (int i = 0; i < 6; i++)
    {
        float side = i % 2 ? -1.0f : 1.0f;
        RLVector3F normal = i / 2 == 0 ? (RLVector3F){ 0, side, 0 } : i / 2 == 1 ? (RLVector3F){ side, 0, 0 } : (RLVector3F){ 0, 0, side };
        AddFace(&data, rlVector3FScale(normal, 0.5f), normal, (RLRectangle2F){ numbers[i] % 3 / 3.0f, numbers[i] / 3 / 2.0f, 1 / 3.0f, 0.5f }, WHITE);
    }
    RLMesh die = exMakeMesh(data);
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 2, 4 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = (float)rlGetTime();
        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        for (int i = 0; i < 2; i++)
        {
            RLMatrix place = rlMatrixCompose((RLPoint3F){ i * 2.4f - 1.2f, 0, 0 }, rlQuaternionFromEuler((RLVector3F){ time * (0.7f + i * 0.2f), time * 0.9f, i * 2.0f }), (RLVector3F){ 1.4f, 1.4f, 1.4f });
            rlDrawMesh(&die, &material, &place);
        }
        rlEndCamera3D();
        rlDrawTexture(material.Texture, (RLRectangle2F){ 20, 440, 120, 80 }, WHITE);
        rlDrawText(NULL, "One texture with a part for each side", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyMesh(die);
    rlDestroyTexture(material.Texture);
    rlShutdown();
    return 0;
}
