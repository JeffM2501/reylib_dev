// solar_system.c : Planets and moons, each placed from the one it circles

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - solar system", RLWF_RESIZABLE))
        return 1;

    RLMesh ball = exMakeMesh(rlNewMeshDataSphere(1, 24, 48));
    RLMaterial sunMaterial = RLMaterialDefault, earthMaterial = RLMaterialDefault, moonMaterial = RLMaterialDefault;
    sunMaterial.Color = BLACK;
    sunMaterial.Emission = (RLColor){ 255, 210, 90, 255 };
    earthMaterial.Shininess = 0.5f;
    moonMaterial.Color = LIGHTGRAY;

    // Land and water
    RLImage image = rlNewImagePerlinNoise(256, 128, (RLPoint2F){ 3, 9 }, 40, 1);
    RLImage map = rlNewImage(256, 128, false, BLUE);
    for (uint32_t y = 0; y < 128; y++)
        for (uint32_t x = 0; x < 256; x++)
        {
            // Mirrored, so that both ends fit together
            int height = rlGetImagePixel(image, x < 128 ? x : 255 - x, y).R;
            rlSetImagePixel(map, x, y, y < 8 || y > 119 ? WHITE : height > 128 ? rlColorBrightness(LIME, (160 - height) / 200.0f) : BLUE);
        }
    rlDestroyImage(image);
    earthMaterial.Texture = exMakeTexture(map);

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 7, 14 };
    const RLLight lamp = rlMakePointLight((RLPoint3F){ 0, 0, 0 }, 60, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float time = (float)rlGetTime();

        // What is done last stands first. The moon takes the way of the earth, but not its rotation and size.
        RLMatrix aroundSun = rlMatrixRotateY(time * 0.3f), toEarth = rlMatrixTranslate(6, 0, 0);
        RLMatrix earthPlace = rlMatrixMultiply(&aroundSun, &toEarth);
        RLMatrix ownTurn = rlMatrixRotateY(time * 2);
        RLMatrix earth = rlMatrixMultiply(&earthPlace, &ownTurn);
        RLMatrix aroundEarth = rlMatrixRotateY(time * 1.5f), toMoon = rlMatrixCompose((RLPoint3F){ 2, 0, 0 }, RLQuaternionIdentity, (RLVector3F){ 0.27f, 0.27f, 0.27f });
        RLMatrix moon = rlMatrixMultiply(&aroundEarth, &toMoon);
        moon = rlMatrixMultiply(&earthPlace, &moon);
        RLMatrix sun = rlMatrixScale(2, 2, 2);

        rlClearBackground((RLColor){ 8, 8, 20, 255 });
        rlBeginCamera3D(&camera);
        srand(1);
        for (int i = 0; i < 300; i++)
        {
            RLVector3F way = (RLVector3F){ exRandomFloat(-1, 1), exRandomFloat(-1, 1), exRandomFloat(-1, 1) };
            rlDrawPoint3D(rlVector3FScale(rlVector3FNormalize(way), 300), 2, rlColorAlpha(WHITE, 0.6f));
        }
        rlBeginLights(&lamp, 1, (RLColor){ 25, 25, 35, 255 });
        rlDrawMesh(&ball, &sunMaterial, &sun);
        rlDrawMesh(&ball, &earthMaterial, &earth);
        rlDrawMesh(&ball, &moonMaterial, &moon);
        rlEndLights();
        rlDrawCircleOutline3D((RLPoint3F){ 0, 0, 0 }, 6, (RLVector3F){ 0, 1, 0 }, 1, DARKBLUE);
        rlDrawCircleOutline3D(rlVector3FTransform((RLPoint3F){ 0, 0, 0 }, &earthPlace), 2, (RLVector3F){ 0, 1, 0 }, 1, DARKGRAY);
        rlEndCamera3D();
        rlDrawText(NULL, "Drag to turn", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlDestroyMesh(ball);
    rlDestroyTexture(earthMaterial.Texture);
    rlShutdown();
    return 0;
}
