#include "reylib_image_drawing.h"
#include "reylib_image_pixels.h"
#include "reylib_math.h"

#include <float.h>
#include <math.h>

// What is further away than this is cut off, so that the numbers below stay small enough
#define FARTHEST 2097152.0f

// Positions are rounded to parts of a pixel, like on GPUs. Triangles that share an edge then never overlap or leave a gap.
#define PIXEL_PARTS 256

typedef struct Corner
{
    float X, Y;
    MixColor Color;
    double U, V;
}Corner;

typedef struct Painter
{
    const ImageTarget* Target;
    const RLTexture* Texture;
    const RLImage* Source;
    uint32_t PixelSize;
    uint32_t SourcePixelSize;
    float TextureArea[4];
}Painter;

// The usual way, which has to be fast
static inline void BlendPixelAlpha(uint8_t* pixel, RLPixelFormat format, MixVector color)
{
    MixVector below = ToMixVector(ReadPixel(pixel, format));
    WritePixel(pixel, format, FromMixVector(AddMix(MultiplyMix(below, MakeMix(1 - GetMixAlpha(color))), color)));
}

static void BlendPixel(uint8_t* pixel, RLPixelFormat format, RLBlendMode mode, MixColor color)
{
    MixColor result = color;
    if (mode != RLBM_REPLACE)
    {
        // Also keeps the hidden colors of transparent pixels
        if (color.A <= 0 && color.R <= 0 && color.G <= 0 && color.B <= 0)
            return;

        if (mode == RLBM_ALPHA)
        {
            BlendPixelAlpha(pixel, format, LoadMix(&color));
            return;
        }

        MixColor below = ToMixColor(ReadPixel(pixel, format));
        float rest = 1 - color.A;
        result.A = below.A;

        switch (mode)
        {
        case RLBM_ADD:
            result.R = below.R + color.R;
            result.G = below.G + color.G;
            result.B = below.B + color.B;
            break;

        case RLBM_MULTIPLY:
            result.R = below.R * (color.R + rest);
            result.G = below.G * (color.G + rest);
            result.B = below.B * (color.B + rest);
            break;

        case RLBM_SUBTRACT:
            result.R = below.R - color.R;
            result.G = below.G - color.G;
            result.B = below.B - color.B;
            break;

        default:
            break;
        }
    }

    WritePixel(pixel, format, FromMixColor(result));
}

//----------------------------------------------------------------------------------
// Textures
//----------------------------------------------------------------------------------

static uint32_t WrapPosition(double position, uint32_t size, RLTextureWrap wrap)
{
    if (wrap == RLTW_REPEAT || wrap == RLTW_MIRROR)
    {
        double repeats = (double)FloorToInteger(position / size);
        position -= repeats * size;
        if (wrap == RLTW_MIRROR && fmod(repeats, 2) != 0)
            position = size - 1 - position;
    }

    // Written so that it also holds for what is not a number
    if (!(position > 0))
        return 0;
    return position >= size - 1 ? size - 1 : (uint32_t)position;
}

static RLColor ReadTexture(const Painter* painter, double x, double y)
{
    const RLImage* source = painter->Source;
    uint32_t column = WrapPosition(x, source->Width, painter->Texture->Wrap);
    uint32_t row = WrapPosition(y, source->Height, painter->Texture->Wrap);

    size_t index = (size_t)row * source->Width + column;
    return ReadPixel((const uint8_t*)source->Pixels + index * painter->SourcePixelSize, source->Format);
}

static MixColor MixColors(MixColor a, MixColor b, float amount)
{
    float rest = 1 - amount;
    return (MixColor){ a.R * rest + b.R * amount, a.G * rest + b.G * amount, a.B * rest + b.B * amount, a.A * rest + b.A * amount };
}

static MixVector MixPixels(RLColor a, RLColor b, float amount)
{
    return AddMix(MultiplyMix(ToMixVector(a), MakeMix(1 - amount)), MultiplyMix(ToMixVector(b), MakeMix(amount)));
}

// Returns true if it is exactly one pixel of the texture, which is then in single. Otherwise it is in mixed.
static bool SampleTexture(const Painter* painter, double u, double v, RLColor* single, MixVector* mixed)
{
    u = SDL_clamp(u, (double)painter->TextureArea[0], (double)painter->TextureArea[2]) * painter->Source->Width;
    v = SDL_clamp(v, (double)painter->TextureArea[1], (double)painter->TextureArea[3]) * painter->Source->Height;

    if (painter->Texture->Filter == RLTF_NEAREST)
    {
        *single = ReadTexture(painter, (double)FloorToInteger(u), (double)FloorToInteger(v));
        return true;
    }

    // Between the middles of four pixels. The steps are as fine as those of GPUs, so that the original size has no blur.
    double x = (double)FloorToInteger((u - 0.5) * PIXEL_PARTS + 0.5) / PIXEL_PARTS;
    double y = (double)FloorToInteger((v - 0.5) * PIXEL_PARTS + 0.5) / PIXEL_PARTS;
    double left = (double)FloorToInteger(x);
    double top = (double)FloorToInteger(y);
    float amountX = (float)(x - left);
    float amountY = (float)(y - top);

    if (amountX == 0 && amountY == 0)
    {
        *single = ReadTexture(painter, left, top);
        return true;
    }

    MixVector above = MixPixels(ReadTexture(painter, left, top), ReadTexture(painter, left + 1, top), amountX);
    MixVector below = MixPixels(ReadTexture(painter, left, top + 1), ReadTexture(painter, left + 1, top + 1), amountX);
    *mixed = AddMix(MultiplyMix(above, MakeMix(1 - amountY)), MultiplyMix(below, MakeMix(amountY)));
    return false;
}

//----------------------------------------------------------------------------------
// Triangles
//----------------------------------------------------------------------------------

// Positive on the inner side of the edge. Steps are for one pixel to the right.
typedef struct Edge
{
    int64_t X, Y;
    int64_t DirectionX, DirectionY;
    int64_t Step;
    int64_t Bias;
}Edge;

static Edge MakeEdge(int64_t fromX, int64_t fromY, int64_t toX, int64_t toY)
{
    Edge edge = { fromX, fromY, toX - fromX, toY - fromY, 0, 0 };
    edge.Step = -edge.DirectionY * PIXEL_PARTS;

    // A pixel exactly on an edge that two triangles share belongs to only one of them
    bool isTopOrLeft = edge.DirectionY < 0 || (edge.DirectionY == 0 && edge.DirectionX > 0);
    edge.Bias = isTopOrLeft ? 0 : 1;
    return edge;
}

static int64_t GetEdgeValue(const Edge* edge, int64_t x, int64_t y)
{
    return edge->DirectionX * (y - edge->Y) - edge->DirectionY * (x - edge->X);
}

static int64_t DivideDown(int64_t value, int64_t divisor)
{
    int64_t result = value / divisor;
    return value % divisor < 0 ? result - 1 : result;
}

// Where the pixels of a row begin or end at an edge. Going to the next row only needs additions, divisions are slow.
typedef struct EdgeRow
{
    int64_t Divisor;
    int64_t Place, Rest;            // The value of the edge divided by the divisor, without rounding
    int64_t PlaceStep, RestStep;    // What they change in every row
    bool IsFirst;
}EdgeRow;

static EdgeRow MakeEdgeRow(const Edge* edge, int64_t middleY)
{
    EdgeRow row = { 0 };
    row.IsFirst = edge->Step > 0;
    row.Divisor = SDL_max(1, row.IsFirst ? edge->Step : -edge->Step);

    int64_t value = GetEdgeValue(edge, PIXEL_PARTS / 2, middleY) - edge->Bias;
    row.Place = DivideDown(value, row.Divisor);
    row.Rest = value - row.Place * row.Divisor;

    int64_t step = edge->DirectionX * PIXEL_PARTS;
    row.PlaceStep = DivideDown(step, row.Divisor);
    row.RestStep = step - row.PlaceStep * row.Divisor;
    return row;
}

// Leaves the pixels of a row that are on the inner side, and goes to the next row
static inline void LimitRow(const Edge* edge, EdgeRow* row, int64_t* first, int64_t* last)
{
    if (edge->Step == 0)
    {
        if (row->Place < 0)
            *last = *first - 1;
    }
    else if (row->IsFirst)
        *first = SDL_max(*first, -row->Place);
    else
        *last = SDL_min(*last, row->Place);

    row->Place += row->PlaceStep;
    row->Rest += row->RestStep;
    if (row->Rest >= row->Divisor)
    {
        row->Place++;
        row->Rest -= row->Divisor;
    }
}

static bool IsSameColor(MixColor a, MixColor b)
{
    return a.R == b.R && a.G == b.G && a.B == b.B && a.A == b.A;
}

static void FillPixels(uint8_t* pixel, RLPixelFormat format, size_t count, RLColor color)
{
    uint32_t pixelSize = GetPixelSize(format);
    size_t size = count * pixelSize;
    size_t filled = SDL_min(count, 8) * pixelSize;
    for (size_t i = 0; i < filled; i += pixelSize)
        WritePixel(pixel + i, format, color);

    // Copies what is already there, twice as much every time
    while (filled < size)
    {
        size_t part = SDL_min(filled, size - filled);
        SDL_memcpy(pixel + filled, pixel, part);
        filled += part;
    }
}

static void DrawTriangle(const Painter* painter, const Corner* a, const Corner* b, const Corner* c)
{
    const ImageTarget* target = painter->Target;
    int64_t ax = llroundf(a->X * PIXEL_PARTS), ay = llroundf(a->Y * PIXEL_PARTS);
    int64_t bx = llroundf(b->X * PIXEL_PARTS), by = llroundf(b->Y * PIXEL_PARTS);
    int64_t cx = llroundf(c->X * PIXEL_PARTS), cy = llroundf(c->Y * PIXEL_PARTS);

    int64_t area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    if (area == 0)
        return;
    if (area < 0)
    {
        DrawTriangle(painter, a, c, b);
        return;
    }

    const Edge edgeA = MakeEdge(bx, by, cx, cy);    // Opposite of the corner
    const Edge edgeB = MakeEdge(cx, cy, ax, ay);
    const Edge edgeC = MakeEdge(ax, ay, bx, by);

    int64_t top = DivideDown(SDL_min(ay, SDL_min(by, cy)), PIXEL_PARTS);
    int64_t bottom = DivideDown(SDL_max(ay, SDL_max(by, cy)), PIXEL_PARTS);
    top = SDL_max(top, target->Area.y);
    bottom = SDL_min(bottom, target->Area.y + target->Area.h - 1);

    bool isOneColor = IsSameColor(a->Color, b->Color) && IsSameColor(a->Color, c->Color);
    bool isPlain = !painter->Source && isOneColor;
    bool isCovering = isPlain && (target->Blend == RLBM_REPLACE || (target->Blend == RLBM_ALPHA && a->Color.A >= 1));
    RLPixelFormat format = target->Image.Format;
    RLColor plain = FromMixColor(a->Color);

    // Opaque pixels of a texture that is not tinted are only copied
    bool canCopy = isOneColor && a->Color.R == 1 && a->Color.G == 1 && a->Color.B == 1 && a->Color.A == 1 && (target->Blend == RLBM_REPLACE || target->Blend == RLBM_ALPHA);

    const MixVector colorA = LoadMix(&a->Color);
    const MixVector changeB = SubtractMix(LoadMix(&b->Color), colorA);
    const MixVector changeC = SubtractMix(LoadMix(&c->Color), colorA);

    int64_t topMiddle = top * PIXEL_PARTS + PIXEL_PARTS / 2;
    EdgeRow rowA = MakeEdgeRow(&edgeA, topMiddle);
    EdgeRow rowB = MakeEdgeRow(&edgeB, topMiddle);
    EdgeRow rowC = MakeEdgeRow(&edgeC, topMiddle);

    for (int64_t y = top; y <= bottom; y++)
    {
        int64_t middleY = y * PIXEL_PARTS + PIXEL_PARTS / 2;
        int64_t first = target->Area.x;
        int64_t last = first + target->Area.w - 1;
        LimitRow(&edgeA, &rowA, &first, &last);
        LimitRow(&edgeB, &rowB, &first, &last);
        LimitRow(&edgeC, &rowC, &first, &last);
        if (first > last)
            continue;

        uint8_t* pixel = (uint8_t*)target->Image.Pixels + ((size_t)y * target->Image.Width + (size_t)first) * painter->PixelSize;
        if (isPlain)
        {
            if (isCovering)
                FillPixels(pixel, format, (size_t)(last - first + 1), plain);
            else
            {
                for (int64_t x = first; x <= last; x++, pixel += painter->PixelSize)
                    BlendPixel(pixel, format, target->Blend, a->Color);
            }
            continue;
        }

        // How much of b and c there is in a pixel, the rest is a
        int64_t middleX = first * PIXEL_PARTS + PIXEL_PARTS / 2;
        double amountB = (double)GetEdgeValue(&edgeB, middleX, middleY) / area;
        double amountC = (double)GetEdgeValue(&edgeC, middleX, middleY) / area;
        double stepB = (double)edgeB.Step / area;
        double stepC = (double)edgeC.Step / area;

        for (int64_t x = first; x <= last; x++, pixel += painter->PixelSize)
        {
            double partB = amountB + stepB * (x - first);
            double partC = amountC + stepC * (x - first);

            MixVector vector = colorA;
            if (!isOneColor)
                vector = AddMix(AddMix(colorA, MultiplyMix(changeB, MakeMix((float)partB))), MultiplyMix(changeC, MakeMix((float)partC)));

            if (painter->Source)
            {
                RLColor single;
                MixVector texel;
                if (SampleTexture(painter, a->U + (b->U - a->U) * partB + (c->U - a->U) * partC, a->V + (b->V - a->V) * partB + (c->V - a->V) * partC, &single, &texel))
                {
                    if (canCopy && single.A == 255)
                    {
                        WritePixel(pixel, format, single);
                        continue;
                    }
                    texel = ToMixVector(single);
                }
                vector = MultiplyMix(vector, texel);
            }

            MixColor color;
            StoreMix(&color, vector);
            BlendPixel(pixel, format, target->Blend, color);
        }
    }
}

// How far a corner is inside of one of the four sides of the area that can be drawn to
static double GetInside(const Corner* corner, int side)
{
    switch (side)
    {
    case 0:
        return (double)FARTHEST + corner->X;
    case 1:
        return (double)FARTHEST - corner->X;
    case 2:
        return (double)FARTHEST + corner->Y;
    default:
        return (double)FARTHEST - corner->Y;
    }
}

static Corner MixCorners(const Corner* a, const Corner* b, double amount)
{
    Corner result;
    result.X = (float)(a->X + ((double)b->X - a->X) * amount);
    result.Y = (float)(a->Y + ((double)b->Y - a->Y) * amount);
    result.Color = MixColors(a->Color, b->Color, (float)amount);
    result.U = a->U + (b->U - a->U) * amount;
    result.V = a->V + (b->V - a->V) * amount;
    return result;
}

// Every side can add one corner to the triangle
#define MAX_CORNERS 7

static void DrawLargeTriangle(const Painter* painter, const Corner corners[3])
{
    Corner points[MAX_CORNERS] = { corners[0], corners[1], corners[2] };
    uint32_t count = 3;

    for (int side = 0; side < 4; side++)
    {
        Corner kept[MAX_CORNERS];
        uint32_t keptCount = 0;
        for (uint32_t i = 0; i < count; i++)
        {
            const Corner* current = &points[i];
            const Corner* next = &points[(i + 1) % count];
            double inside = GetInside(current, side);
            double nextInside = GetInside(next, side);

            if (inside >= 0 && keptCount < MAX_CORNERS)
                kept[keptCount++] = *current;
            if ((inside >= 0) != (nextInside >= 0) && keptCount < MAX_CORNERS)
                kept[keptCount++] = MixCorners(current, next, inside / (inside - nextInside));
        }

        SDL_memcpy(points, kept, keptCount * sizeof(Corner));
        count = keptCount;
    }

    for (uint32_t i = 2; i < count; i++)
        DrawTriangle(painter, &points[0], &points[i - 1], &points[i]);
}

void DrawImageTriangles(const ImageTarget* target, const RLTexture* texture, const RLImage* source, const RLMatrix* transform, const RLGpuVertex* vertices, const uint32_t* indices, uint32_t indexCount)
{
    if (target->Area.w <= 0 || target->Area.h <= 0)
        return;

    Painter painter = { target, texture, source, GetPixelSize(target->Image.Format), source ? GetPixelSize(source->Format) : 0, { 0 } };

    for (uint32_t i = 0; i + 2 < indexCount; i += 3)
    {
        Corner corners[3];
        bool isPossible = true;
        bool isLarge = false;
        for (int j = 0; j < 3; j++)
        {
            const RLGpuVertex* vertex = &vertices[indices[i + j]];
            RLVector3F position = { vertex->X, vertex->Y, 0 };
            if (transform)
                position = rlVector3FTransform(position, transform);
            corners[j] = (Corner){ position.X, position.Y, ToMixColor(vertex->Color), vertex->U, vertex->V };

            // False for what is not a number, too
            isPossible = isPossible && fabsf(position.X) <= FLT_MAX && fabsf(position.Y) <= FLT_MAX;
            isLarge = isLarge || fabsf(position.X) > FARTHEST || fabsf(position.Y) > FARTHEST;
        }

        if (!isPossible)
            continue;

        SDL_memcpy(painter.TextureArea, vertices[indices[i]].TextureArea, sizeof(painter.TextureArea));
        if (isLarge)
            DrawLargeTriangle(&painter, corners);
        else
            DrawTriangle(&painter, &corners[0], &corners[1], &corners[2]);
    }
}
