// textured_polygon.c : A texture on a shape that is not a rectangle

#include "examples.h"

#define CORNERS 10

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - textured polygon", RLWF_RESIZABLE))
        return 1;

    // Meshes can have any shape. This one is flat, and a camera without perspective looks at it.
    RLMeshData data = rlNewMeshData(CORNERS + 1, CORNERS * 3);
    for (uint32_t i = 0; data.Vertices && i <= CORNERS; i++)
    {
        float radius = i == CORNERS ? 0 : i % 2 ? 90.0f : 200.0f, angle = i * 2 * RL_PI / CORNERS + RL_PI / 2;
        RLVertex* vertex = &data.Vertices[i];
        vertex->Position = (RLPoint3F){ cosf(angle) * radius, sinf(angle) * radius, 0 };
        vertex->TexCoord = (RLVector2F){ 0.5f + vertex->Position.X / 400, 0.5f - vertex->Position.Y / 400 };
        vertex->Color = WHITE;
        if (i < CORNERS)
        {
            data.Indices[i * 3] = CORNERS;
            data.Indices[i * 3 + 1] = i;
            data.Indices[i * 3 + 2] = (i + 1) % CORNERS;
        }
    }
    RLMesh star = exMakeMesh(data);
    RLMaterial material = RLMaterialDefault;
    material.Texture = exMakeTexture(exMakePicture(512, 512));

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 0, 100 };
    camera.Projection = RLCP_ORTHOGRAPHIC;

    while (!rlWantExit())
    {
        rlBeginFrame();

        camera.FieldOfView = rlGetWindowSize().Y;
        RLMatrix turned = rlMatrixRotateZ((float)rlGetTime() * 0.5f);

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawMesh(&star, &material, &turned);
        rlEndCamera3D();
        rlDrawText(NULL, "A mesh with a texture", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(material.Texture);
    rlDestroyMesh(star);
    rlShutdown();
    return 0;
}
