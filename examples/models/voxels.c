// voxels.c : A world of blocks that can be taken away and placed

#include "examples.h"
#include "faces.h"

#define WIDTH 24
#define HEIGHT 12

static unsigned char Blocks[HEIGHT][WIDTH][WIDTH];

static int GetBlock(int x, int y, int z)
{
    bool isInside = x >= 0 && y >= 0 && z >= 0 && x < WIDTH && y < HEIGHT && z < WIDTH;
    return isInside ? Blocks[y][z][x] : 0;
}

// One mesh for everything, without the sides that are hidden
static RLMesh MakeBlocks(void)
{
    const RLColor colors[] = { BLANK, GRAY, BROWN, LIME, ORANGE };
    RLMeshData data = NewFaces(WIDTH * WIDTH * HEIGHT * 3 + 2000);
    for (int i = 0; i < WIDTH * WIDTH * HEIGHT * 6; i++)
    {
        int x = i / 6 % WIDTH, z = i / 6 / WIDTH % WIDTH, y = i / 6 / WIDTH / WIDTH, side = i % 2 ? -1 : 1, axis = i % 6 / 2;
        int normalX = axis == 0 ? side : 0, normalY = axis == 1 ? side : 0, normalZ = axis == 2 ? side : 0;
        int block = GetBlock(x, y, z);
        if (block && !GetBlock(x + normalX, y + normalY, z + normalZ))
            AddFace(&data, (RLPoint3F){ x + 0.5f + normalX * 0.5f, y + 0.5f + normalY * 0.5f, z + 0.5f + normalZ * 0.5f },
                (RLVector3F){ (float)normalX, (float)normalY, (float)normalZ }, (RLRectangle2F){ 0, 0, 1, 1 }, rlColorBrightness(colors[block], (x * 7 + y * 3 + z * 5) % 4 * 0.04f));
    }
    return exMakeMesh(data);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - voxels", RLWF_RESIZABLE))
        return 1;

    for (int z = 0; z < WIDTH; z++)
        for (int x = 0; x < WIDTH; x++)
        {
            int top = (int)(4 + sinf(x * 0.35f) * 1.8f + cosf(z * 0.3f) * 1.8f);
            for (int y = 0; y <= top; y++)
                Blocks[y][z][x] = (unsigned char)(y == top ? 3 : y > top - 2 ? 2 : 1);
        }
    RLMesh mesh = MakeBlocks();
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ WIDTH / 2, 20, WIDTH + 14 };
    camera.Target = (RLPoint3F){ WIDTH / 2, 3, WIDTH / 2 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.3f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        float turn = (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * 90 * rlGetFrameTime();
        rlOrbitCamera3D(&camera, turn, 0, powf(0.9f, rlGetMouseWheelMove().Y));

        // Goes along the ray in small steps, until there is a block. The place before it is free.
        RLRay ray = rlGetScreenToWorldRay(rlGetMousePosition(), &camera);
        RLVector3F step = rlVector3FScale(rlVector3FNormalize(ray.Direction), 0.03f);
        int hit[3] = { -1, 0, 0 }, before[3] = { -1, 0, 0 };
        RLPoint3F here = ray.Position;
        for (int i = 0; i < 2500; i++, here = rlVector3FAdd(here, step))
        {
            int x = (int)floorf(here.X), y = (int)floorf(here.Y), z = (int)floorf(here.Z);
            if (GetBlock(x, y, z))
            {
                hit[0] = x; hit[1] = y; hit[2] = z;
                break;
            }
            before[0] = x; before[1] = y; before[2] = z;
        }

        bool isFree = before[0] >= 0 && before[1] >= 0 && before[2] >= 0 && before[0] < WIDTH && before[1] < HEIGHT && before[2] < WIDTH;
        bool isTaking = hit[0] >= 0 && rlIsMouseButtonPressed(RLMB_LEFT), isPlacing = hit[0] >= 0 && isFree && rlIsMouseButtonPressed(RLMB_RIGHT);
        if (isTaking)
            Blocks[hit[1]][hit[2]][hit[0]] = 0;
        else if (isPlacing)
            Blocks[before[1]][before[2]][before[0]] = 4;
        if (isTaking || isPlacing)
        {
            rlDestroyMesh(mesh);
            mesh = MakeBlocks();
        }

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 130, 255 });
        rlDrawMesh(&mesh, NULL, NULL);
        rlEndLights();
        if (hit[0] >= 0)
            rlDrawCubeOutline((RLPoint3F){ hit[0] + 0.5f, hit[1] + 0.5f, hit[2] + 0.5f }, (RLVector3F){ 1.01f, 1.01f, 1.01f }, 3, WHITE);
        rlEndCamera3D();
        rlDrawText(NULL, "Left button: take a block, right button: place one, arrow keys: turn", (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyMesh(mesh);
    rlShutdown();
    return 0;
}
