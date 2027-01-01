#include "reylib_render.h"
#include "reylib_gpu.h"

static RLRenderTarget CreateRenderTarget(uint32_t width, uint32_t height, SDL_GPUSampleCount sampleCount)
{
    RLRenderTarget result = { 0 };

    RLGpuTarget* target = rlGpuCreateTarget(width, height, sampleCount);
    if (!target)
        return result;

    result.Target = target;
    result.Texture.Texture = target->Texture;
    result.Texture.Bounds.Width = (float)width;
    result.Texture.Bounds.Height = (float)height;
    result.SampleCount = 1u << target->SampleCount;     // SDL's values are the powers of two
    return result;
}

RLRenderTarget rlCreateRenderTarget(uint32_t width, uint32_t height)
{
    return CreateRenderTarget(width, height, rlGpuGetWindowSampleCount());
}

RLRenderTarget rlCreateRenderTargetMultisampled(uint32_t width, uint32_t height, uint32_t sampleCount)
{
    SDL_GPUSampleCount count = SDL_GPU_SAMPLECOUNT_1;
    if (sampleCount >= 8)
        count = SDL_GPU_SAMPLECOUNT_8;
    else if (sampleCount >= 4)
        count = SDL_GPU_SAMPLECOUNT_4;
    else if (sampleCount >= 2)
        count = SDL_GPU_SAMPLECOUNT_2;

    return CreateRenderTarget(width, height, count);
}

void rlDestroyRenderTarget(RLRenderTarget target)
{
    rlGpuDestroyTarget((RLGpuTarget*)target.Target);
}

void rlBeginRenderTarget(RLRenderTarget target)
{
    if (target.Target)
        rlGpuSetTarget((RLGpuTarget*)target.Target);
}

void rlEndRenderTarget(void)
{
    rlGpuSetTarget(NULL);
}

void rlBeginImage(RLImage image)
{
    rlGpuSetImage(&image);
}

void rlEndImage(void)
{
    rlGpuSetImage(NULL);
}

void rlBeginBlendMode(RLBlendMode mode)
{
    rlGpuSetBlendMode(mode);
}

void rlEndBlendMode(void)
{
    rlGpuSetBlendMode(RLBM_ALPHA);
}

void rlBeginScissor(RLRectangle2F area)
{
    rlGpuSetScissor(&area);
}

void rlEndScissor(void)
{
    rlGpuSetScissor(NULL);
}

RLImage rlTakeScreenshot(void)
{
    return rlGpuReadWindow();
}
