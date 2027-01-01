// shaders.c : Custom shaders, for meshes, sprites and the whole picture.
//
// Space turns the television effect on and off.
//
// The headers are made from the .hlsl files next to them. After changing one:
//
//     python tools/make_shader.py examples/shaders/water.hlsl examples/shaders/water.h

#include "reylib.h"

#include "water.h"
#include "dissolve.h"
#include "old_screen.h"

// Soft spots, for the dissolving
static RLTexture MakeNoise(void)
{
    RLImage image = rlNewImage(128, 128, false, BLACK);
    unsigned char* pixels = (unsigned char*)image.Pixels;
    for (uint32_t i = 0; pixels && i < image.Width * image.Height; i++)
    {
        float x = (i % image.Width) * 2 * RL_PI / image.Width, y = (i / image.Width) * 2 * RL_PI / image.Height;
        float value = sinf(x * 3 + sinf(y * 2) * 2) + sinf(y * 4 + sinf(x * 3) * 2) + sinf((x + y) * 7 + sinf(y * 5)) * 0.5f;
        for (int channel = 0; channel < 3; channel++)
            pixels[i * 3 + channel] = (unsigned char)(rlClamp(0.5f + value * 0.2f, 0, 1) * 255);
    }

    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Wrap = RLTW_REPEAT;
    rlDestroyImage(image);
    return texture;
}

int main(void)
{
    if (!rlInitAppSimple(1000, 700, "reylib shaders", RLWF_RESIZABLE))
        return 1;

    RLShader water = rlLoadShaderFromData(&WaterShader);
    RLShader dissolve = rlLoadShaderFromData(&DissolveShader);
    RLShader oldScreen = rlLoadShaderFromData(&OldScreenShader);

    RLTexture noise = MakeNoise();
    rlSetShaderTexture(dissolve, "Noise", noise);
    rlSetShaderColor(dissolve, "EdgeColor", ORANGE);
    rlSetShaderFloat(water, "Height", 0.25f);
    rlSetShaderColor(water, "DeepColor", (RLColor){ 10, 50, 90, 255 });
    rlSetShaderFloat(oldScreen, "Strength", 1);

    RLMeshData data = rlNewMeshDataPlane((RLVector2F){ 20, 20 }, 100, 100);
    RLMesh plane = rlLoadMeshFromData(data);
    rlDestroyMeshData(data);
    data = rlNewMeshDataTorus(1.1f, 0.45f, 24, 48);
    RLMesh ring = rlLoadMeshFromData(data);
    rlDestroyMeshData(data);

    RLMaterial waterMaterial = RLMaterialDefault;
    waterMaterial.Color = SKYBLUE;
    waterMaterial.Shininess = 0.8f;
    RLMaterial ringMaterial = RLMaterialDefault;
    ringMaterial.Color = GOLD;
    ringMaterial.Shininess = 0.6f;
    ringMaterial.IsTwoSided = true;     // The inside can be seen through the holes

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 3.5f, 7 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };

    RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.8f }, WHITE);
    RLRenderTarget screen = { 0 };
    bool isOldScreen = true;

    while (!rlWantExit())
    {
        rlBeginFrame();
        float time = (float)rlGetTime();
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isOldScreen = !isOldScreen;

        // Everything is drawn here first, so that the last shader can change all of it
        RLVector2F size = rlGetWindowPixelSize();
        if (size.X != screen.Texture.Bounds.Width || size.Y != screen.Texture.Bounds.Height)
        {
            rlDestroyRenderTarget(screen);
            screen = rlCreateRenderTarget((uint32_t)size.X, (uint32_t)size.Y);
        }

        rlBeginRenderTarget(screen);
        rlClearBackground((RLColor){ 30, 35, 50, 255 });

        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 70, 75, 90, 255 });

        rlSetShaderFloat(water, "Time", time);
        rlBeginShader(water);
        rlDrawMesh(&plane, &waterMaterial, NULL);

        // Each ring has its own amount. What was already drawn does not change any more.
        rlBeginShader(dissolve);
        for (int i = 0; i < 3; i++)
        {
            RLMatrix turn = rlMatrixRotateXYZ((RLVector3F){ 1.2f, time * 0.5f, 0 });
            RLMatrix move = rlMatrixTranslate((i - 1) * 3.2f, 2, 0);
            RLMatrix place = rlMatrixMultiply(&move, &turn);
            rlSetShaderFloat(dissolve, "Amount", 0.5f - 0.5f * cosf(time * 0.8f + i));
            rlDrawMesh(&ring, &ringMaterial, &place);
        }
        rlEndShader();
        rlEndLights();
        rlEndCamera3D();

        // The same shader on text
        rlBeginShader(dissolve);
        rlSetShaderFloat(dissolve, "Amount", 0.4f - 0.4f * cosf(time));
        rlDrawText(NULL, "shaders", (RLPoint2F){ 40, 40 }, 60, WHITE);
        rlEndShader();
        rlEndRenderTarget();

        if (isOldScreen)
            rlBeginShader(oldScreen);
        RLVector2F window = rlGetWindowSize();
        rlDrawTexture(screen.Texture, (RLRectangle2F){ 0, 0, window.X, window.Y }, WHITE);
        rlEndShader();

        rlDrawText(NULL, "Space: old television", (RLPoint2F){ 10, window.Y - 26 }, 16, GRAY);
        rlEndFrame();
    }

    rlDestroyRenderTarget(screen);
    rlDestroyMesh(plane);
    rlDestroyMesh(ring);
    rlDestroyTexture(noise);
    rlDestroyShader(water);
    rlDestroyShader(dissolve);
    rlDestroyShader(oldScreen);
    rlShutdown();
    return 0;
}
