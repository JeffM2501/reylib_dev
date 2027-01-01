// skybox.c : A sky around everything

#include "examples.h"

// A picture of the whole sky: left to right goes around, and the upper edge is straight above
static RLImage MakeSky(void)
{
    RLImage image = rlNewImage(1024, 512, false, BLACK);
    const RLVector3F sun = rlVector3FNormalize((RLVector3F){ 0.6f, 0.35f, -1 });
    for (uint32_t y = 0; y < image.Height; y++)
    {
        for (uint32_t x = 0; x < image.Width; x++)
        {
            float around = x * 2 * RL_PI / image.Width, down = y * RL_PI / image.Height;
            RLVector3F way = (RLVector3F){ sinf(around) * sinf(down), cosf(down), cosf(around) * sinf(down) };
            RLColor color = way.Y > 0 ? rlColorLerp((RLColor){ 190, 215, 240, 255 }, (RLColor){ 40, 90, 180, 255 }, sqrtf(way.Y)) : rlColorLerp((RLColor){ 120, 140, 110, 255 }, (RLColor){ 60, 80, 50, 255 }, -way.Y);
            if (way.Y > 0.02f)
            {
                // Clouds are on a flat layer, so they get smaller towards the horizon
                float cloudX = way.X / way.Y * 2, cloudZ = way.Z / way.Y * 2;
                float cloud = sinf(cloudX + sinf(cloudZ * 1.3f) * 1.5f) + sinf(cloudZ * 1.7f + sinf(cloudX * 2.1f)) + 0.5f * sinf(cloudX * 4 + cloudZ * 3 + sinf(cloudZ * 5));
                color = rlColorLerp(color, WHITE, rlClamp(cloud - 0.6f, 0, 1) * 0.8f * rlClamp(way.Y * 4, 0, 1));
            }
            float toSun = rlVector3FDot(way, sun);
            if (way.Y > 0)
                color = rlColorLerp(color, (RLColor){ 255, 245, 200, 255 }, toSun > 0.998f ? 1 : powf(fmaxf(toSun, 0), 60) * 0.7f);
            rlSetImagePixel(image, x, y, color);
        }
    }
    return image;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - skybox", RLWF_RESIZABLE))
        return 1;

    // Seen from the inside, so both sides of the triangles are needed
    RLMesh sky = exMakeMesh(rlNewMeshDataSphere(1, 32, 64));
    RLMaterial skyMaterial = RLMaterialDefault;
    skyMaterial.Texture = exMakeTexture(MakeSky());
    skyMaterial.IsTwoSided = true;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 1.5f, 4 };
    camera.Target = (RLPoint3F){ 0, 1.9f, 3 };
    camera.FieldOfView = 70;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float speed = 4 * rlGetFrameTime();
        rlMoveCamera3D(&camera, (RLVector3F){ (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * speed, 0, (rlIsPhysicalKeyDown(RLPK_W) - rlIsPhysicalKeyDown(RLPK_S)) * speed }, true);
        if (rlIsMouseButtonDown(RLMB_LEFT))
            rlTurnCamera3D(&camera, rlGetMouseDelta().X * 0.2f, -rlGetMouseDelta().Y * 0.2f);

        rlClearBackground(BLACK);
        rlBeginCamera3D(&camera);

        // It moves with the camera, and everything else is in front of it
        RLMatrix place = rlMatrixTranslate(camera.Position.X, camera.Position.Y, camera.Position.Z);
        rlDrawMesh(&sky, &skyMaterial, &place);
        rlClearDepth();

        rlDrawGrid(40, 1, rlColorAlpha(WHITE, 0.3f));
        rlDrawCube((RLPoint3F){ 0, 0.5f, 0 }, (RLVector3F){ 1, 1, 1 }, RED);
        rlDrawCubeOutline((RLPoint3F){ 0, 0.5f, 0 }, (RLVector3F){ 1, 1, 1 }, 2, MAROON);
        rlEndCamera3D();
        rlDrawText(NULL, "WASD: move, drag to look around", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyMesh(sky);
    rlDestroyTexture(skyMaterial.Texture);
    rlShutdown();
    return 0;
}
