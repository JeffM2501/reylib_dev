#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"
#include "reylib_textures.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // A texture that can be drawn to. Draw it like any other texture, it does not have to be flipped.
    // The texture belongs to the target, do not destroy it on its own.
    typedef struct RLRenderTarget
    {
        RLTexture Texture;
        void* Target;
        uint32_t SampleCount;   // Samples per pixel, 1 is without multisampling
    }RLRenderTarget;

    // Begins fully transparent, and keeps what is drawn to it until it is cleared.
    // Has the same antialiasing as the window, see RLWF_NO_ANTIALIASING.
    // Returns a target with a NULL Target and Texture.Texture on failure.
    RL_API RLRenderTarget rlCreateRenderTarget(uint32_t width, uint32_t height);

    // The same with its own number of samples per pixel, whatever the window uses: 1 for hard edges, 2, 4 or 8.
    // More samples make smoother edges, but take more memory and time.
    // If the GPU can not do that many it uses the next lower number it can do, SampleCount in the result has the real one.
    RL_API RLRenderTarget rlCreateRenderTargetMultisampled(uint32_t width, uint32_t height, uint32_t sampleCount);

    RL_API void rlDestroyRenderTarget(RLRenderTarget target);

    // Everything between these is drawn to the target instead of the window, including rlClearBackground.
    // It begins without a camera, blend mode or scissor. Those of the window come back at the end.
    // A second rlBeginRenderTarget replaces the first. A target can not be drawn to itself.
    RL_API void rlBeginRenderTarget(RLRenderTarget target);
    RL_API void rlEndRenderTarget(void);

    // Everything 2D between these is drawn to an image in CPU memory: rlClearBackground, shapes, splines, text and textures,
    // also with a 2D camera, blend mode or scissor. Works without a window and in all pixel formats.
    // For large pictures or many shapes a render target is much faster.
    //
    //  - Begins without a camera, blend mode or scissor. Those from before come back at the end.
    //  - Edges are not smoothed. For that, draw at twice the size and use rlResizeImage.
    //  - Images are drawn with rlMakeImageTexture. Other textures work too, but getting their pixels from the GPU is slow.
    //    The built-in font does not need that.
    //  - 3D and custom shaders do nothing.
    //  - A second rlBeginImage replaces the first, and so does a render target.
    RL_API void rlBeginImage(RLImage image);
    RL_API void rlEndImage(void);

    // How new colors are combined with the ones that are already there
    typedef enum RLBlendMode
    {
        RLBM_ALPHA = 0,         // Covers what is behind it, as much as alpha says
        RLBM_ADD,               // Adds light, for fire, glows and lasers
        RLBM_MULTIPLY,          // Darkens, for shadows and light maps
        RLBM_SUBTRACT,          // Takes light away
        RLBM_REPLACE,           // Ignores what is there and also replaces the alpha, to erase parts of a render target

        RLBM_MAX
    }RLBlendMode;

    RL_API void rlBeginBlendMode(RLBlendMode mode);
    RL_API void rlEndBlendMode(void);

    // Only draws inside of the area. It is in window coordinates, or those of the render target. Cameras do not move it.
    // Does not affect rlClearBackground. A second rlBeginScissor replaces the first.
    RL_API void rlBeginScissor(RLRectangle2F area);
    RL_API void rlEndScissor(void);

    // All of these also end with the frame

    // A picture of what was drawn to the window so far in this frame, in pixels, see rlGetWindowPixelSize.
    // Call it after drawing and before rlEndFrame. It is slow, as it waits for the GPU to finish.
    // Returns an image with NULL Pixels on failure. To save it to a file, see reylib_io_image_save.h.
    RL_API RLImage rlTakeScreenshot(void);

#if defined(__cplusplus)
}
#endif
