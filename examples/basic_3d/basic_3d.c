// basic_3d.c : Walk through a small 3d world, and click on things to select them.
//

#include "reylib.h"

#define CUBE_COUNT 5

RLCamera3D Camera = { 0 };
int Selected = -1;

RLTexture Tree = { 0 };
// Meshes stay on the GPU, so even many of them are fast
#define STONE_COUNT 1000
RLMesh Stone = { 0 };
RLMatrix Stones[STONE_COUNT];
RLMesh Globe = { 0 };
RLMesh Cube = { 0 };
RLMesh Ground = { 0 };
RLTexture Checkers = { 0 };

RLPoint3F TreePosition = { 1.6f, 0, 2.2f };

static RLPoint3F GetCubePosition(int index)
{
    return (RLPoint3F){ index * 2.0f - 4, 0.5f, -2 };
}

// A small pixel picture, everything around the tree is transparent. To load a file instead, see reylib_io_image.h.
static RLTexture CreateTree(void)
{
    RLImage image = rlNewImage(16, 24, true, BLANK);
    for (uint32_t y = 0; y < 24; y++)
    {
        // Three layers of branches that get wider, and a trunk
        uint32_t halfWidth = y < 20 ? 1 + y % 7 + y / 7 : 1;
        for (uint32_t x = 8 - halfWidth; x < 8 + halfWidth; x++)
            rlSetImagePixel(image, x, y, y >= 20 ? BROWN : (x * 7 + y * 5) % 6 ? LIME : DARKGREEN);
    }

    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    rlDestroyImage(image);
    return texture;
}

static RLMesh CreateMesh(RLMeshData data)
{
    RLMesh mesh = rlLoadMeshFromData(data);
    rlDestroyMeshData(data);
    return mesh;
}

static void CreateMeshes(void)
{
    Stone = CreateMesh(rlNewMeshDataSphere(1, 5, 7));
    Globe = CreateMesh(rlNewMeshDataSphere(0.8f, 16, 32));

    Cube = CreateMesh(rlNewMeshDataCube(RLVector3FOnes));
    Ground = CreateMesh(rlNewMeshDataPlane((RLVector2F){ 20, 20 }, 1, 1));

    RLImage image = rlNewImage(16, 8, false, WHITE);
    for (uint32_t i = 0; i < 16 * 8; i++)
        rlSetImagePixel(image, i % 16, i / 16, (i % 16 + i / 16) % 2 ? RAYWHITE : RED);
    Checkers = rlLoadTextureFromImage(image);
    Checkers.Filter = RLTF_NEAREST;
    rlDestroyImage(image);

    // Stones along the edge of the ground. The numbers only have to look random.
    for (int i = 0; i < STONE_COUNT; i++)
    {
        float angle = i * 2.4f;
        float distance = 8 + (i * 37 % 100) * 0.018f;
        float size = 0.03f + (i * 53 % 100) * 0.0012f;
        RLPoint3F position = { sinf(angle) * distance, 0, cosf(angle) * distance };
        RLVector3F scale = { size, size * 0.7f, size };
        Stones[i] = rlMatrixCompose(position, rlQuaternionFromAxisAngle(RLVector3FUnitY, angle), scale);
    }
}

// The cube a ray meets first, or -1
static int FindCube(RLRay ray)
{
    int result = -1;
    float nearest = 0;
    for (int i = 0; i < CUBE_COUNT; i++)
    {
        RLPoint3F center = GetCubePosition(i);
        RLBoundingBox box = { rlVector3FAddValue(center, -0.5f), rlVector3FAddValue(center, 0.5f) };
        RLRayCollision collision = rlGetRayCollisionBox(ray, box);
        if (collision.Hit && (result < 0 || collision.Distance < nearest))
        {
            result = i;
            nearest = collision.Distance;
        }
    }
    return result;
}

static void Update(void)
{
    float distance = 4 * rlGetFrameTime();
    RLVector3F move = { 0 };
    if (rlIsPhysicalKeyDown(RLPK_D))
        move.X += distance;
    if (rlIsPhysicalKeyDown(RLPK_A))
        move.X -= distance;
    if (rlIsPhysicalKeyDown(RLPK_W))
        move.Z += distance;
    if (rlIsPhysicalKeyDown(RLPK_S))
        move.Z -= distance;
    rlMoveCamera3D(&Camera, move, true);

    if (rlIsMouseButtonDown(RLMB_RIGHT))
        rlTurnCamera3D(&Camera, rlGetMouseDelta().X * 0.2f, -rlGetMouseDelta().Y * 0.2f);

    if (rlIsMouseButtonPressed(RLMB_LEFT))
    {
        RLRay ray = rlGetScreenToWorldRay(rlGetMousePosition(), &Camera);
        Selected = FindCube(ray);

        // Without a cube the click is for the ground, which is 20 units wide
        RLRayCollision ground = rlGetRayCollisionPlane(ray, RLVector3FZeros, RLVector3FUnitY);
        if (Selected < 0 && ground.Hit && fabsf(ground.Point.X) < 10 && fabsf(ground.Point.Z) < 10)
            TreePosition = ground.Point;
    }
}

static void Render(void)
{
    const RLColor colors[CUBE_COUNT] = { RED, ORANGE, GOLD, LIME, SKYBLUE };

    rlClearBackground(DARKBLUE);

    rlBeginCamera3D(&Camera);

    // A weak sun, and a lamp that goes around the cubes. Only meshes are lit, the other shapes have plain colors.
    float time = (float)rlGetTime();
    RLPoint3F lampPosition = { sinf(time) * 5, 1.5f, cosf(time) * 2 - 2 };
    RLLight lights[2];
    lights[0] = rlMakeDirectionalLight((RLVector3F){ -1, -2, -1.5f }, WHITE);
    lights[0].Brightness = 0.5f;
    lights[1] = rlMakePointLight(lampPosition, 6, GOLD);
    rlBeginLights(lights, 2, (RLColor){ 90, 90, 110, 255 });
    rlDrawSphere(lampPosition, 0.1f, YELLOW);

    RLMaterial grass = RLMaterialDefault;
    grass.Color = LIME;
    rlDrawMesh(&Ground, &grass, NULL);
    rlDrawGrid(20, 1, GREEN);

    for (int i = 0; i < CUBE_COUNT; i++)
    {
        // Selected cubes turn
        RLVector3F up = { 0, 1, 0 };
        float angle = i == Selected ? time * 2 : 0;
        RLMatrix transform = rlMatrixCompose(GetCubePosition(i), rlQuaternionFromAxisAngle(up, angle), RLVector3FOnes);

        RLMaterial paint = RLMaterialDefault;
        paint.Color = colors[i];
        rlDrawMesh(&Cube, &paint, &transform);

        rlBeginTransform3D(&transform);
        rlDrawCubeOutline(RLVector3FZeros, RLVector3FOnes, 2, i == Selected ? WHITE : BLACK);
        rlEndTransform3D();
    }

    rlDrawSphere((RLPoint3F){ -3, 1, 1.5f }, 1, PURPLE);
    rlDrawSphereOutline((RLPoint3F){ -3, 1, 1.5f }, 1, 8, 12, 1, WHITE);
    rlDrawCylinder((RLPoint3F){ 0, 0, 1.5f }, (RLPoint3F){ 0, 2, 1.5f }, 0.8f, 0, BEIGE);
    rlDrawCylinderOutline((RLPoint3F){ 0, 0, 1.5f }, (RLPoint3F){ 0, 2, 1.5f }, 0.8f, 0, 12, 1, BROWN);
    rlDrawCapsule((RLPoint3F){ 2.5f, 0.5f, 1.5f }, (RLPoint3F){ 4, 1.2f, 1.5f }, 0.5f, PINK);
    rlDrawCapsuleOutline((RLPoint3F){ 2.5f, 0.5f, 1.5f }, (RLPoint3F){ 4, 1.2f, 1.5f }, 0.5f, 4, 12, 1, MAROON);

    RLMaterial gray = RLMaterialDefault;
    gray.Color = GRAY;
    rlDrawMeshInstanced(&Stone, &gray, Stones, STONE_COUNT);

    // A turning ball with a texture, above the cubes
    RLMaterial checkered = RLMaterialDefault;
    checkered.Texture = Checkers;
    checkered.Shininess = 0.6f;
    RLMatrix globe = rlMatrixCompose((RLPoint3F){ 4.8f, 3.4f, -3 }, rlQuaternionFromAxisAngle(RLVector3FUnitY, time), RLVector3FOnes);
    rlDrawMesh(&Globe, &checkered, &globe);

    // Stands on the ground and turns to the camera
    rlDrawBillboardRotated(Tree, Tree.Bounds, TreePosition, (RLVector2F){ 2, 3 }, RLVector3FUnitY, (RLVector2F){ 0.5f, 1 }, 0, WHITE);

    rlEndCamera3D();

    if (Selected >= 0)
    {
        RLPoint3F top = GetCubePosition(Selected);
        top.Y += 1;
        RLVector3F label = rlGetWorldToScreen3D(top, &Camera);
        if (label.Z > 0)
            rlDrawText(NULL, "Selected", (RLPoint2F){ label.X - rlMeasureText(NULL, "Selected", 20).X / 2, label.Y - 20 }, 20, WHITE);
    }

    rlDrawFPS((RLPoint2F){ 10, 10 }, LIME);
    rlDrawText(NULL, "WASD: walk\nRight button: look around\nLeft button: select a cube, or plant the tree", (RLPoint2F){ 10, 35 }, 20, WHITE);
}

int main(void)
{
    if (!rlInitAppSimple(800, 600, "reylib 3D", RLWF_RESIZABLE))
        return 1;

    Camera.Position = (RLPoint3F){ 0, 3, 8 };
    Camera.Target = (RLPoint3F){ 0, 1, 0 };
    Tree = CreateTree();
    CreateMeshes();

    while (!rlWantExit())
    {
        rlBeginFrame();
        Update();
        Render();
        rlEndFrame();
    }

    rlDestroyTexture(Tree);
    rlDestroyTexture(Checkers);
    rlDestroyMesh(Stone);
    rlDestroyMesh(Globe);
    rlDestroyMesh(Cube);
    rlDestroyMesh(Ground);
    rlShutdown();
    return 0;
}
