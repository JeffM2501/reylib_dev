#pragma once

#include "SDL3/SDL.h"

#include "reylib_gpu.h"

// Draws triangles into an image, in the same way as the GPU does without antialiasing

typedef struct ImageTarget
{
    RLImage Image;
    SDL_Rect Area;              // Only draws in here, has to be inside of the image
    RLBlendMode Blend;
}ImageTarget;

// Source has the pixels of the texture, both are NULL without one. Transform can be NULL too, the vertices are then in pixels of the image.
void DrawImageTriangles(const ImageTarget* target, const RLTexture* texture, const RLImage* source, const RLMatrix* transform, const RLGpuVertex* vertices, const uint32_t* indices, uint32_t indexCount);
