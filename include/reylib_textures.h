#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"
#include "reylib_image.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif
    // How a texture looks when it is not drawn at its original size
    typedef enum RLTextureFilter
    {
        RLTF_LINEAR = 0,        // Smooth
        RLTF_NEAREST            // Hard pixels, for pixel art
    }RLTextureFilter;

    // What is outside of the texture, when the source rectangle is larger than it
    typedef enum RLTextureWrap
    {
        RLTW_CLAMP = 0,         // The color of the edge goes on
        RLTW_REPEAT,            // The texture starts again, for floors and backgrounds
        RLTW_MIRROR             // The same with every second one flipped
    }RLTextureWrap;

    typedef struct RLTexture
    {
        void* Texture;              // NULL if it could not be created
        RLRectangle2F Bounds;

        // These can be changed at any time
        RLTextureFilter Filter;
        RLTextureWrap Wrap;

        uint32_t MipmapCount;       // 1 is only the texture itself. 0 if it belongs to a render target.

        const RLImage* Image;       // Normally NULL, see rlMakeImageTexture
    }RLTexture;

    // To load textures from files, see reylib_io_image.h. Loading and destroying them works in any thread, everything else only in the main one.
    RL_API RLTexture rlLoadTextureFromImage(RLImage image);

    // Also stores smaller versions of the texture. They keep it from flickering when it is drawn much smaller,
    // for example when a camera zooms out. Takes a third more memory.
    RL_API RLTexture rlLoadTextureFromImageWithMipmaps(RLImage image);

    RL_API void rlDestroyTexture(RLTexture texture);

    // Replaces the pixels. For video, or a picture that is made in code. The image has to be as large as the texture.
    // Returns false on failure. The texture of a render target can not be updated, draw to it instead.
    RL_API bool rlUpdateTexture(RLTexture texture, RLImage image);

    // Replaces a part that is as large as the image, with its upper left corner at x and y. It has to fit in the texture.
    RL_API bool rlUpdateTextureArea(RLTexture texture, RLImage image, uint32_t x, uint32_t y);

    // Gets the pixels back from the GPU, also those of a render target. This is slow, as it waits for the GPU to finish.
    // Returns an image with NULL Pixels on failure. Destroy it with rlDestroyImage.
    RL_API RLImage rlLoadImageFromTexture(RLTexture texture);

    // For drawing one image to another, between rlBeginImage and rlEndImage. All functions that draw textures can use it there,
    // but not in the window or a render target. Nothing is copied, so the image has to stay where it is. Do not destroy the texture.
    RL_API RLTexture rlMakeImageTexture(const RLImage* image);

#if defined(__cplusplus)
}
#endif
