// normal_map.c : Bumps on a flat surface

#include "examples.h"
#include "normal_map.h"

// How high the surface is: stones with round edges
static float GetHeight(int x, int y)
{
    int row = (y & 255) / 64;
    int inX = ((x + (row % 2) * 64) & 255) % 128, inY = (y & 255) % 64;
    float edge = fminf(fminf((float)inX, 127.0f - inX), fminf((float)inY, 63.0f - inY));
    return sqrtf(rlClamp(edge / 12, 0, 1)) * 6 + sinf(x * 2 * RL_PI / 32) * sinf(y * 2 * RL_PI / 32) * 0.4f;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - normal map", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&NormalMapShader);
    RLImage normals = rlNewImage(256, 256, false, WHITE), colors = rlNewImage(256, 256, false, WHITE);
    for (int y = 0; y < 256; y++)
    {
        for (int x = 0; x < 256; x++)
        {
            // The colors of the image are a direction: red is right, green up and blue away from the surface
            RLVector3F normal = (RLVector3F){ GetHeight(x - 1, y) - GetHeight(x + 1, y), GetHeight(x, y + 1) - GetHeight(x, y - 1), 2 };
            normal = rlVector3FScale(rlVector3FNormalize(normal), 127.5f);
            rlSetImagePixel(normals, (uint32_t)x, (uint32_t)y, (RLColor){ (unsigned char)(normal.X + 127.5f), (unsigned char)(normal.Y + 127.5f), (unsigned char)(normal.Z + 127.5f), 255 });
            rlSetImagePixel(colors, (uint32_t)x, (uint32_t)y, GetHeight(x, y) < 3 ? GRAY : BEIGE);
        }
    }
    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(colors);
    material.Shininess = 0.5f;
    RLTexture normalMap = exMakeTexture(normals);
    rlSetShaderTexture(shader, "Normals", normalMap);

    RLMesh box = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 2.4f, 2.4f, 2.4f }));
    RLMesh ball = exMakeMesh(rlNewMeshDataSphere(1.4f, 32, 64));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 3, 6.5f };
    float strength = 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float time = (float)rlGetTime();
        rlSetShaderFloat(shader, "Strength", strength);
        const RLLight lamp = rlMakePointLight((RLPoint3F){ cosf(time) * 4, 2.5f, sinf(time) * 4 }, 14, WHITE);

        rlClearBackground((RLColor){ 25, 25, 35, 255 });
        rlBeginCamera3D(&camera);
        rlBeginLights(&lamp, 1, (RLColor){ 45, 45, 60, 255 });
        rlBeginShader(shader);
        RLMatrix left = rlMatrixTranslate(-1.8f, 0, 0), right = rlMatrixTranslate(1.8f, 0, 0);
        rlDrawMesh(&box, &material, &left);
        rlDrawMesh(&ball, &material, &right);
        rlEndShader();
        rlEndLights();
        rlDrawSphere(lamp.Position, 0.1f, WHITE);
        rlEndCamera3D();
        strength = exSlider((RLRectangle2F){ 20, 50, 240, 28 }, "Strength", strength, 0, 2);
        rlDrawTexture(normalMap, (RLRectangle2F){ 20, 100, 100, 100 }, WHITE);
        rlDrawText(NULL, "The bumps are only in this texture", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(material.Texture);
    rlDestroyTexture(normalMap);
    rlDestroyMesh(box);
    rlDestroyMesh(ball);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
