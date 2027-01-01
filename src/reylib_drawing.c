#include "reylib_drawing.h"
#include "reylib_gpu.h"
#include "reylib_math.h"
#include "reylib_memory.h"

#include <math.h>

void rlClearBackground(RLColor color)
{
    rlGpuClear(color);
}

void rlDrawRectangle(RLRectangle2F rectangle, RLColor color)
{
    rlDrawRectangleAtPosition(rectangle, RLPoint2FZeros, color);
}

void rlDrawRectangleAtPosition(RLRectangle2F rectangle, RLPoint2F point, RLColor color)
{
    float left = point.X + rectangle.X;
    float top = point.Y + rectangle.Y;
    float right = left + rectangle.Width;
    float bottom = top + rectangle.Height;

    const RLGpuVertex corners[4] =
    {
        { left, top, 0, 0, 0, color, { 0 } },
        { right, top, 0, 0, 0, color, { 0 } },
        { right, bottom, 0, 0, 0, color, { 0 } },
        { left, bottom, 0, 0, 0, color, { 0 } }
    };

    rlGpuDrawQuad(corners);
}

// Draws part of a texture to a rectangle, rotated clockwise in degrees around a pivot relative to the rectangle.
// A negative source width or height flips the texture.
static void MakeTextureQuad(RLGpuVertex corners[4], const RLTexture* texture, RLRectangle2F sourceRect, RLRectangle2F destRect, float rotation, RLPoint2F pivot, RLColor tint)
{
    float u0 = sourceRect.X / texture->Bounds.Width;
    float v0 = sourceRect.Y / texture->Bounds.Height;
    float u1 = (sourceRect.X + fabsf(sourceRect.Width)) / texture->Bounds.Width;
    float v1 = (sourceRect.Y + fabsf(sourceRect.Height)) / texture->Bounds.Height;

    if (sourceRect.Width < 0)
    {
        float temp = u0;
        u0 = u1;
        u1 = temp;
    }

    if (sourceRect.Height < 0)
    {
        float temp = v0;
        v0 = v1;
        v1 = temp;
    }

    const RLGpuVertex unrotated[4] =
    {
        { 0, 0, 0, u0, v0, tint, { 0 } },
        { destRect.Width, 0, 0, u1, v0, tint, { 0 } },
        { destRect.Width, destRect.Height, 0, u1, v1, tint, { 0 } },
        { 0, destRect.Height, 0, u0, v1, tint, { 0 } }
    };

    float sine = 0;
    float cosine = 1;
    if (rotation != 0)
    {
        float radians = rotation * (SDL_PI_F / 180.0f);
        sine = sinf(radians);
        cosine = cosf(radians);
    }

    for (int i = 0; i < 4; i++)
    {
        float x = unrotated[i].X - pivot.X;
        float y = unrotated[i].Y - pivot.Y;
        corners[i] = unrotated[i];
        corners[i].X = destRect.X + pivot.X + x * cosine - y * sine;
        corners[i].Y = destRect.Y + pivot.Y + x * sine + y * cosine;
    }
}

static void DrawTextureQuad(const RLTexture* texture, RLRectangle2F sourceRect, RLRectangle2F destRect, float rotation, RLPoint2F pivot, RLColor tint)
{
    if (texture->Texture == NULL && texture->Image == NULL)
        return;

    RLGpuVertex corners[4];
    MakeTextureQuad(corners, texture, sourceRect, destRect, rotation, pivot, tint);
    rlGpuDrawTexturedQuad(texture, corners, RLGD_NONE);
}

void rlDrawTexture(RLTexture texture, RLRectangle2F destRect, RLColor tint)
{
    DrawTextureQuad(&texture, texture.Bounds, destRect, 0, RLPoint2FZeros, tint);
}

void rlDrawTextureRect(RLTexture texture, RLRectangle2F sourceRect, RLRectangle2F destRect, RLColor tint)
{
    DrawTextureQuad(&texture, sourceRect, destRect, 0, RLPoint2FZeros, tint);
}

void rlDrawTextureAtPosition(RLTexture texture, RLPoint2F point, RLColor tint)
{
    rlDrawTextureRectAtPosition(texture, texture.Bounds, point, tint);
}

void rlDrawTextureRectAtPosition(RLTexture texture, RLRectangle2F sourceRect, RLPoint2F point, RLColor tint)
{
    RLRectangle2F destRect = { point.X, point.Y, fabsf(sourceRect.Width), fabsf(sourceRect.Height) };
    DrawTextureQuad(&texture, sourceRect, destRect, 0, RLPoint2FZeros, tint);
}

void rlDrawTextureAtTransform(RLTexture texture, RLTransform2D transform, RLPoint2F center, RLColor tint)
{
    rlDrawTextureRectAtTransform(texture, texture.Bounds, transform, center, tint);
}

void rlDrawTextureRectAtTransform(RLTexture texture, RLRectangle2F sourceRect, RLTransform2D transform, RLPoint2F center, RLColor tint)
{
    RLRectangle2F destRect =
    {
        transform.Translation.X,
        transform.Translation.Y,
        fabsf(sourceRect.Width * transform.Scale.X),
        fabsf(sourceRect.Height * transform.Scale.Y)
    };

    if (transform.Scale.X < 0)
        sourceRect.Width = -sourceRect.Width;
    if (transform.Scale.Y < 0)
        sourceRect.Height = -sourceRect.Height;

    DrawTextureQuad(&texture, sourceRect, destRect, transform.Rotation, center, tint);
}

// Where the parts of a nine-patch begin and end in one direction
static void GetNinePatchLines(float sourceStart, float sourceSize, float destStart, float destSize, float first, float last, float source[4], float dest[4])
{
    first = rlClamp(first, 0, sourceSize);
    last = rlClamp(last, 0, sourceSize - first);

    float scale = first + last > destSize ? destSize / (first + last) : 1;

    source[0] = sourceStart;
    source[1] = sourceStart + first;
    source[2] = sourceStart + sourceSize - last;
    source[3] = sourceStart + sourceSize;

    dest[0] = destStart;
    dest[1] = destStart + first * scale;
    dest[2] = destStart + destSize - last * scale;
    dest[3] = destStart + destSize;
}

void rlDrawTextureNinePatch(RLTexture texture, RLRectangle2F sourceRect, RLBorder border, RLRectangle2F destRect, RLColor tint)
{
    if (sourceRect.Width <= 0 || sourceRect.Height <= 0 || destRect.Width <= 0 || destRect.Height <= 0)
        return;

    float sourceX[4], sourceY[4], destX[4], destY[4];
    GetNinePatchLines(sourceRect.X, sourceRect.Width, destRect.X, destRect.Width, border.Left, border.Right, sourceX, destX);
    GetNinePatchLines(sourceRect.Y, sourceRect.Height, destRect.Y, destRect.Height, border.Top, border.Bottom, sourceY, destY);

    for (int y = 0; y < 3; y++)
    {
        for (int x = 0; x < 3; x++)
        {
            RLRectangle2F source = { sourceX[x], sourceY[y], sourceX[x + 1] - sourceX[x], sourceY[y + 1] - sourceY[y] };
            RLRectangle2F dest = { destX[x], destY[y], destX[x + 1] - destX[x], destY[y + 1] - destY[y] };

            if (source.Width > 0 && source.Height > 0 && dest.Width > 0 && dest.Height > 0)
                DrawTextureQuad(&texture, source, dest, 0, RLPoint2FZeros, tint);
        }
    }
}

void rlDrawTriangles(const RLTexture* texture, const RLVertex2D* vertices, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount)
{
    indexCount -= indexCount % 3;
    if (!vertices || !indices || indexCount == 0)
        return;

    // User interfaces have all of their vertices in one array and draw a small part of them in each call
    uint32_t first = indices[0];
    uint32_t last = indices[0];
    for (uint32_t i = 1; i < indexCount; i++)
    {
        first = SDL_min(first, indices[i]);
        last = SDL_max(last, indices[i]);
    }

    if (last >= vertexCount)
        return;

    size_t usedCount = (size_t)(last - first) + 1;
    RLGpuVertex* gpuVertices = rlMemAlloc(usedCount * sizeof(RLGpuVertex) + indexCount * sizeof(uint32_t));
    if (!gpuVertices)
        return;

    for (size_t i = 0; i < usedCount; i++)
    {
        const RLVertex2D* vertex = &vertices[first + i];
        gpuVertices[i] = (RLGpuVertex){ vertex->Position.X, vertex->Position.Y, 0, vertex->TexCoord.X, vertex->TexCoord.Y, vertex->Color, { -1e9f, -1e9f, 1e9f, 1e9f } };
    }

    uint32_t* gpuIndices = (uint32_t*)(gpuVertices + usedCount);
    for (uint32_t i = 0; i < indexCount; i++)
        gpuIndices[i] = indices[i] - first;

    rlGpuDrawTriangles(texture, gpuVertices, (uint32_t)usedCount, gpuIndices, indexCount);
    rlMemFree(gpuVertices);
}

void rlDrawBillboard(RLTexture texture, RLPoint3F center, float height, RLColor tint)
{
    if (texture.Texture == NULL)
        return;

    RLVector2F size = { height * texture.Bounds.Width / texture.Bounds.Height, height };
    rlDrawBillboardRect(texture, texture.Bounds, center, size, tint);
}

void rlDrawBillboardRect(RLTexture texture, RLRectangle2F sourceRect, RLPoint3F center, RLVector2F size, RLColor tint)
{
    RLVector2F pivot = { 0.5f, 0.5f };
    rlDrawBillboardRotated(texture, sourceRect, center, size, RLVector3FZeros, pivot, 0, tint);
}

void rlDrawBillboardRotated(RLTexture texture, RLRectangle2F sourceRect, RLPoint3F position, RLVector2F size, RLVector3F up, RLVector2F pivot, float rotation, RLColor tint)
{
    const RLGpuView* view = rlGpuGetView();
    if (!view || texture.Texture == NULL)
        return;

    const float* m = view->View.M;
    RLVector3F right = { m[0], m[4], m[8] };
    RLVector3F back = { m[2], m[6], m[10] };

    if (rlVector3FLengthSqr(up) > 0)
    {
        // If the camera looks along the direction, only the edge would be visible, and every side is as good as another
        up = rlVector3FNormalize(up);
        RLVector3F side = rlVector3FCross(up, back);
        right = rlVector3FLengthSqr(side) > RL_EPSILON * RL_EPSILON ? rlVector3FNormalize(side) : right;
    }
    else
        up = (RLVector3F){ m[1], m[5], m[9] };

    // A transform moves it and makes it larger or smaller, but it still faces the camera
    const RLMatrix* transform = rlGpuGetTransform();
    if (transform)
    {
        position = rlVector3FTransform(position, transform);
        size = rlVector2FScale(size, rlGpuGetTransformScale() * view->UnitsPerPixel);
    }

    // First flat with the pivot at 0 and Y going down, then in the world
    RLPoint2F center = { pivot.X * size.X, pivot.Y * size.Y };
    RLRectangle2F area = { -center.X, -center.Y, size.X, size.Y };
    RLGpuVertex corners[4];
    MakeTextureQuad(corners, &texture, sourceRect, area, rotation, center, tint);

    for (int i = 0; i < 4; i++)
    {
        RLPoint3F corner = rlVector3FAdd(position, rlVector3FAdd(rlVector3FScale(right, corners[i].X), rlVector3FScale(up, -corners[i].Y)));
        corners[i].X = corner.X;
        corners[i].Y = corner.Y;
        corners[i].Z = corner.Z;
    }

    rlGpuDrawTexturedQuad(&texture, corners, RLGD_IN_WORLD);
}
