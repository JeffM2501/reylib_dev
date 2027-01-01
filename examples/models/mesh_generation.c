// mesh_generation.c : All meshes that can be made with one function

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - mesh generation", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "Cube", "Plane", "Sphere", "Cylinder", "Cone", "Torus", "Heightmap", "Own triangles" };
    RLMesh meshes[8];
    meshes[0] = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 2, 2, 2 }));
    meshes[1] = exMakeMesh(rlNewMeshDataPlane((RLVector2F){ 3, 3 }, 4, 4));
    meshes[2] = exMakeMesh(rlNewMeshDataSphere(1.3f, 24, 48));
    meshes[3] = exMakeMesh(rlNewMeshDataCylinder(1, 1, 2, 32));
    meshes[4] = exMakeMesh(rlNewMeshDataCylinder(1.2f, 0, 2, 32));
    meshes[5] = exMakeMesh(rlNewMeshDataTorus(1, 0.4f, 16, 48));
    RLImage noise = rlNewImagePerlinNoise(48, 48, (RLPoint2F){ 0, 0 }, 16, 1);
    meshes[6] = exMakeMesh(rlNewMeshDataHeightmap(noise, (RLVector3F){ 3, 1.2f, 3 }));
    rlDestroyImage(noise);

    // A pyramid with three sides and a ground. Every triangle has its own vertices, so the edges stay hard.
    RLMeshData data = rlNewMeshData(12, 0);
    const RLPoint3F corners[4] = { { 0, 1.5f, 0 }, { -1.3f, -0.7f, 0.8f }, { 1.3f, -0.7f, 0.8f }, { 0, -0.7f, -1.4f } };
    const int order[12] = { 0, 1, 2, 0, 2, 3, 0, 3, 1, 1, 3, 2 };
    for (int i = 0; data.Vertices && i < 12; i++)
    {
        data.Vertices[i].Position = corners[order[i]];
        data.Vertices[i].TexCoord = (RLVector2F){ i % 3 == 0 ? 0.5f : i % 3 - 1.0f, i % 3 == 0 ? 0.0f : 1.0f };
        data.Vertices[i].Color = WHITE;
    }
    rlCalculateMeshDataNormals(data);
    meshes[7] = exMakeMesh(data);

    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(rlNewImageChecked(128, 128, 16, 16, SKYBLUE, WHITE));
    material.Shininess = 0.4f;
    int shown = 5;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 3, 2.5f, 4 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        shown = (shown + rlIsPhysicalKeyPressed(RLPK_RIGHT) + 7 * rlIsPhysicalKeyPressed(RLPK_LEFT)) % 8;

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        rlDrawMesh(&meshes[shown], &material, NULL);
        rlEndCamera3D();
        rlDrawText(NULL, exText("Left and right: %s, %u vertices", names[shown], meshes[shown].VertexCount), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    for (int i = 0; i < 8; i++)
        rlDestroyMesh(meshes[i]);
    rlDestroyTexture(material.Texture);
    rlShutdown();
    return 0;
}
