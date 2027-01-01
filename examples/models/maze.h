// A random maze as an image, and a mesh that is made from it
#pragma once

#include "faces.h"

static inline bool IsWall(RLImage map, int x, int y)
{
    return x < 0 || y < 0 || x >= (int)map.Width || y >= (int)map.Height || rlGetImagePixel(map, (uint32_t)x, (uint32_t)y).R > 128;
}

// White pixels are walls. The size has to be odd.
static inline RLImage MakeMaze(uint32_t size)
{
    RLImage map = rlNewImage(size, size, false, WHITE);
    RLPoint2F path[1024];
    int length = 1;
    path[0] = (RLPoint2F){ 1, 1 };
    rlSetImagePixel(map, 1, 1, BLACK);

    // Digs on in a random direction, and goes back where there is none left
    while (length > 0)
    {
        RLPoint2F here = path[length - 1];
        int first = exRandom(0, 3), i = 0;
        for (; i < 4; i++)
        {
            int direction = (first + i) % 4, x = direction == 0 ? 1 : direction == 1 ? -1 : 0, y = direction == 2 ? 1 : direction == 3 ? -1 : 0;
            int toX = (int)here.X + x * 2, toY = (int)here.Y + y * 2;
            if (toX < 1 || toY < 1 || toX >= (int)size - 1 || toY >= (int)size - 1 || !IsWall(map, toX, toY) || length >= 1024)
                continue;
            rlSetImagePixel(map, (uint32_t)(toX - x), (uint32_t)(toY - y), BLACK);
            rlSetImagePixel(map, (uint32_t)toX, (uint32_t)toY, BLACK);
            path[length++] = (RLPoint2F){ (float)toX, (float)toY };
            break;
        }
        if (i == 4)
            length--;
    }
    return map;
}

// Each pixel is a square of 1 x 1 on the ground. Only sides that can be seen are in the mesh.
static inline RLMesh MakeMazeMesh(RLImage map)
{
    const RLRectangle2F wall = { 0, 0, 0.5f, 1 }, floor = { 0.5f, 0, 0.5f, 1 };
    RLMeshData data = NewFaces(map.Width * map.Height * 5);
    for (int y = 0; y < (int)map.Height; y++)
    {
        for (int x = 0; x < (int)map.Width; x++)
        {
            bool isWall = IsWall(map, x, y);
            AddFace(&data, (RLPoint3F){ x + 0.5f, isWall ? 1.0f : 0.0f, y + 0.5f }, (RLVector3F){ 0, 1, 0 }, floor, isWall ? GRAY : WHITE);
            for (int i = 0; isWall && i < 4; i++)
            {
                int sideX = i == 0 ? 1 : i == 1 ? -1 : 0, sideY = i == 2 ? 1 : i == 3 ? -1 : 0;
                bool isOutside = x + sideX < 0 || y + sideY < 0 || x + sideX >= (int)map.Width || y + sideY >= (int)map.Height;
                if (isOutside || !IsWall(map, x + sideX, y + sideY))
                    AddFace(&data, (RLPoint3F){ x + 0.5f + sideX * 0.5f, 0.5f, y + 0.5f + sideY * 0.5f }, (RLVector3F){ (float)sideX, 0, (float)sideY }, wall, WHITE);
            }
        }
    }
    return exMakeMesh(data);
}

// Bricks on the left half, and the ground on the right
static inline RLTexture MakeMazeTexture(void)
{
    RLImage image = rlNewImage(128, 64, false, (RLColor){ 140, 130, 120, 255 });
    rlBeginImage(image);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            rlDrawRectangle((RLRectangle2F){ fmaxf(j * 32.0f - i % 2 * 16 + 1, 0), i * 16.0f + 1, fminf(30, 63 - fmaxf(j * 32.0f - i % 2 * 16 + 1, 0)), 14 }, rlColorBrightness((RLColor){ 170, 80, 60, 255 }, (i * 5 + j * 3) % 4 * 0.06f));
    rlDrawRectangle((RLRectangle2F){ 64, 0, 64, 64 }, (RLColor){ 90, 110, 80, 255 });
    for (int i = 0; i < 40; i++)
        rlDrawRectangle((RLRectangle2F){ 64.0f + i * 37 % 60, (float)(i * 23 % 60), 4, 4 }, (RLColor){ 80, 98, 70, 255 });
    rlEndImage();
    return exMakeTexture(image);
}
