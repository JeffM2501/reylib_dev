// mesh_instancing.c : Ten thousand meshes with one call. This works with and without a shader.

#include "examples.h"

#define COUNT 10000

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - mesh instancing", RLWF_RESIZABLE))
        return 1;

    RLMesh cube = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 1, 1, 1 }));
    static RLMatrix places[COUNT];
    for (int i = 0; i < COUNT; i++)
    {
        RLVector3F way = rlVector3FNormalize((RLVector3F){ exRandomFloat(-1, 1), exRandomFloat(-1, 1), exRandomFloat(-1, 1) });
        RLVector3F axis = (RLVector3F){ exRandomFloat(-1, 1), exRandomFloat(-1, 1), 1 };
        places[i] = rlMatrixCompose(rlVector3FScale(way, exRandomFloat(15, 50)), rlQuaternionFromAxisAngle(axis, exRandomFloat(0, 6)), (RLVector3F){ 1, 1, 1 });
    }
    RLMaterial material = RLMaterialDefault;
    material.Color = RED;
    material.Shininess = 0.5f;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ -80, 50, 80 };
    const RLLight lights[2] = { rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE), rlMakePointLight((RLPoint3F){ 0, 0, 0 }, 45, SKYBLUE) };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlBeginLights(lights, 2, (RLColor){ 70, 70, 80, 255 });
        rlDrawMeshInstanced(&cube, &material, places, COUNT);
        rlEndCamera3D();
        rlDrawText(NULL, exText("%d cubes", COUNT), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawFPS((RLPoint2F){ 860, 20 }, LIME);

        rlEndFrame();
    }

    rlDestroyMesh(cube);
    rlShutdown();
    return 0;
}
