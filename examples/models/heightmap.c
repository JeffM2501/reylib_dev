// heightmap.c : A landscape from a gray image

#include "examples.h"

#define SIZE 128

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - heightmap", RLWF_RESIZABLE))
        return 1;

    RLImage heights = rlNewImagePerlinNoise(SIZE, SIZE, (RLPoint2F){ 5, 2 }, 48, 1);
    RLImage colors = rlNewImage(SIZE, SIZE, false, WHITE);
    for (uint32_t y = 0; y < SIZE; y++)
        for (uint32_t x = 0; x < SIZE; x++)
        {
            int height = rlGetImagePixel(heights, x, y).R;
            rlSetImagePixel(colors, x, y, height < 90 ? BEIGE : height < 140 ? LIME : height < 180 ? BROWN : WHITE);
        }
    rlBlurImage(colors, 1);
    RLTexture heightTexture = rlLoadTextureFromImage(heights);
    RLMesh land = exMakeMesh(rlNewMeshDataHeightmap(heights, (RLVector3F){ 16, 5, 16 }));
    rlDestroyImage(heights);
    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(colors);

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 10, 16 };
    camera.Target = (RLPoint3F){ 0, 1.5f, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -1, -0.8f, -0.3f }, (RLColor){ 255, 245, 220, 255 });

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 90, 100, 130, 255 });
        rlDrawMesh(&land, &material, NULL);
        rlEndLights();
        // Water, drawn last because it is transparent
        rlDrawPlane((RLPoint3F){ 0, 1.5f, 0 }, (RLVector2F){ 16, 16 }, rlColorAlpha(BLUE, 0.6f));
        rlEndCamera3D();
        rlDrawTexture(heightTexture, (RLRectangle2F){ 20, 60, 128, 128 }, WHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 20, 60, 128, 128 }, 2, DARKBLUE);
        rlDrawText(NULL, "This image is the landscape", (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyMesh(land);
    rlDestroyTexture(heightTexture);
    rlDestroyTexture(material.Texture);
    rlShutdown();
    return 0;
}
