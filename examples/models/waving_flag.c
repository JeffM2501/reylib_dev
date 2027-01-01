// waving_flag.c : A mesh whose vertices change in every frame

#include "examples.h"

#define SQUARES 30

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - waving flag", RLWF_RESIZABLE))
        return 1;

    RLMeshData data = rlNewMeshDataPlane((RLVector2F){ 4, 2.4f }, SQUARES, SQUARES);
    RLMesh flag = rlLoadMeshFromData(data);
    RLImage image = rlNewImage(200, 120, false, RAYWHITE);
    rlBeginImage(image);
    rlDrawRectangle((RLRectangle2F){ 0, 0, 200, 40 }, BLUE);
    rlDrawRectangle((RLRectangle2F){ 0, 80, 200, 40 }, ORANGE);
    rlDrawPolygon((RLPoint2F){ 100, 60 }, 6, 16, 0, RED);
    rlEndImage();
    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(image);
    material.IsTwoSided = true;
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 1, 2.5f, 7 };
    camera.Target = (RLPoint3F){ 0, 2, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.6f, -0.5f, -1 }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float time = (float)rlGetTime();
        for (uint32_t i = 0; i < data.VertexCount; i++)
        {
            // It is held on the left side, so it moves more on the right
            RLVertex* vertex = &data.Vertices[i];
            float x = vertex->TexCoord.X, y = vertex->TexCoord.Y;
            float wave = sinf(x * 9 - time * 6 + y) * 0.35f * x;
            vertex->Position = (RLPoint3F){ x * 4 - 2, 3.6f - y * 2.4f - x * x * 0.3f, wave };
        }
        rlCalculateMeshDataNormals(data);
        rlUpdateMesh(&flag, data.Vertices, data.VertexCount, 0);

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlDrawCylinder((RLPoint3F){ -2, 0, 0 }, (RLPoint3F){ -2, 3.8f, 0 }, 0.06f, 0.05f, DARKGRAY);
        rlDrawGrid(10, 1, rlColorAlpha(WHITE, 0.5f));
        rlBeginLights(&sun, 1, (RLColor){ 130, 130, 140, 255 });
        rlDrawMesh(&flag, &material, NULL);
        rlEndCamera3D();
        rlDrawText(NULL, exText("%u vertices are sent in every frame", data.VertexCount), (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyMesh(flag);
    rlDestroyMeshData(data);
    rlDestroyTexture(material.Texture);
    rlShutdown();
    return 0;
}
