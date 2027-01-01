// A few things to look at, for the examples that change a whole picture
#pragma once

#include "examples.h"

typedef struct Scene
{
    RLMesh Ground, Ball, Box, Ring;
    RLCamera3D Camera;
}Scene;

static inline Scene MakeScene(void)
{
    Scene scene = { 0 };
    scene.Ground = exMakeMesh(rlNewMeshDataPlane((RLVector2F){ 24, 24 }, 1, 1));
    scene.Ball = exMakeMesh(rlNewMeshDataSphere(1, 24, 48));
    scene.Box = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 1.5f, 1.5f, 1.5f }));
    scene.Ring = exMakeMesh(rlNewMeshDataTorus(0.9f, 0.35f, 24, 48));
    scene.Camera.Position = (RLPoint3F){ 4, 3.5f, 7 };
    scene.Camera.Target = (RLPoint3F){ 0, 0.8f, 0 };
    return scene;
}

// Needs a camera, and uses the lights and the shader that are there
static inline void DrawScene(const Scene* scene)
{
    float time = (float)rlGetTime();
    RLMaterial material = RLMaterialDefault;
    material.Color = (RLColor){ 150, 190, 130, 255 };
    rlDrawMesh(&scene->Ground, &material, NULL);

    material.Shininess = 0.5f;
    for (int i = 0; i < 6; i++)
    {
        float angle = i * RL_PI / 3;
        RLMatrix place = rlMatrixCompose((RLPoint3F){ cosf(angle) * 3.2f, i % 3 == 1 ? 0.75f : 1.0f, sinf(angle) * 3.2f }, rlQuaternionFromEuler((RLVector3F){ i % 3 == 2 ? 1.2f : 0, time * 0.5f + i, 0 }), (RLVector3F){ 1, 1, 1 });
        material.Color = rlColorFromHSV(i * 60.0f, 0.6f, 0.95f);
        rlDrawMesh(i % 3 == 0 ? &scene->Ball : i % 3 == 1 ? &scene->Box : &scene->Ring, &material, &place);
    }
    RLMatrix middle = rlMatrixCompose((RLPoint3F){ 0, 1.5f + sinf(time) * 0.3f, 0 }, rlQuaternionFromEuler((RLVector3F){ time, time * 0.7f, 0 }), (RLVector3F){ 1, 1, 1 });
    material.Color = GOLD;
    rlDrawMesh(&scene->Ring, &material, &middle);
}

static inline void DestroyScene(const Scene* scene)
{
    rlDestroyMesh(scene->Ground);
    rlDestroyMesh(scene->Ball);
    rlDestroyMesh(scene->Box);
    rlDestroyMesh(scene->Ring);
}
