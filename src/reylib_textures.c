#include "reylib_textures.h"

#include "reylib_core_data.h"
#include "reylib_gpu.h"

static RLTexture LoadTexture(const RLImage* image, bool hasMipmaps)
{
    RLTexture texture = { 0 };

    SDL_GPUTexture* platformTexture = rlGpuCreateTexture(image, hasMipmaps, &texture.MipmapCount);
    if (platformTexture == NULL)
        return texture;

    texture.Bounds.X = 0;
    texture.Bounds.Y = 0;
    texture.Bounds.Width = (float)image->Width;
    texture.Bounds.Height = (float)image->Height;
    texture.Texture = platformTexture;

    return texture;
}

RLTexture rlLoadTextureFromImage(RLImage image)
{
    return LoadTexture(&image, false);
}

RLTexture rlLoadTextureFromImageWithMipmaps(RLImage image)
{
    return LoadTexture(&image, true);
}

bool rlUpdateTexture(RLTexture texture, RLImage image)
{
    if (image.Width != (uint32_t)texture.Bounds.Width || image.Height != (uint32_t)texture.Bounds.Height)
        return false;

    return rlGpuUpdateTexture(&texture, &image, 0, 0);
}

bool rlUpdateTextureArea(RLTexture texture, RLImage image, uint32_t x, uint32_t y)
{
    return rlGpuUpdateTexture(&texture, &image, x, y);
}

RLImage rlLoadImageFromTexture(RLTexture texture)
{
    return rlGpuReadTexture(&texture);
}

RLTexture rlMakeImageTexture(const RLImage* image)
{
    RLTexture texture = { 0 };
    if (!image || !image->Pixels)
        return texture;

    texture.Bounds.Width = (float)image->Width;
    texture.Bounds.Height = (float)image->Height;
    texture.Image = image;
    return texture;
}

void rlDestroyTexture(RLTexture texture)
{
    rlGpuReleaseTexture((SDL_GPUTexture*)texture.Texture);
}
