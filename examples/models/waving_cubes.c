// waving_cubes.c : A block of cubes that moves like water

#include "examples.h"

#define SIDE 14

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - waving cubes", RLWF_RESIZABLE))
        return 1;

    RLMesh cube = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 1, 1, 1 }));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 18, 14, 18 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = (float)rlGetTime();
        camera.Position = (RLPoint3F){ cosf(time * 0.3f) * 26, 14, sinf(time * 0.3f) * 26 };
        float breath = (2 + sinf(time)) * 0.7f;

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        for (int i = 0; i < SIDE * SIDE * SIDE; i++)
        {
            int x = i % SIDE, y = i / SIDE % SIDE, z = i / SIDE / SIDE;
            float wave = sinf((x + y + z) * 0.5f + time * 4), size = (2.4f - breath) * 0.25f * (1 + wave * 0.5f) + 0.1f;
            RLPoint3F place = (RLPoint3F){ (x - SIDE / 2.0f) * breath + wave * 0.3f, (y - SIDE / 2.0f) * breath + wave * 0.3f, (z - SIDE / 2.0f) * breath + wave * 0.3f };
            RLMaterial material = RLMaterialDefault;
            material.Color = rlColorFromHSV((x + y + z) * 9.0f, 0.75f, 0.9f);
            RLMatrix matrix = rlMatrixCompose(rlVector3FScale(place, 0.6f), RLQuaternionIdentity, (RLVector3F){ size, size, size });
            rlDrawMesh(&cube, &material, &matrix);
        }
        rlEndCamera3D();
        rlDrawText(NULL, exText("%d cubes", SIDE * SIDE * SIDE), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawFPS((RLPoint2F){ 860, 20 }, LIME);

        rlEndFrame();
    }

    rlDestroyMesh(cube);
    rlShutdown();
    return 0;
}
