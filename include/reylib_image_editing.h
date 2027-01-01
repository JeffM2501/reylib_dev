#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"
#include "reylib_image.h"
#include "reylib_text.h"

// Makes and changes images in CPU memory. Nothing here needs a window. To draw to an image, see rlBeginImage in reylib_render.h.
//
//  - Functions that return an image make a new one. Its Pixels are NULL on failure. Destroy it with rlDestroyImage.
//  - Functions that take a pointer to an image can change its size or format. What returns false has changed nothing.
//  - What is transparent does not show its hidden color at the edges when an image is resized, rotated or blurred.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Copies

    RL_API RLImage rlCopyImage(RLImage image);

    // Areas are rounded to whole pixels. What is outside of the image is left out, and there has to be something left.
    RL_API RLImage rlCopyImageArea(RLImage image, RLRectangle2F area);

    // One channel as a gray image: 0 is red, 1 green, 2 blue and 3 alpha
    RL_API RLImage rlCopyImageChannel(RLImage image, uint32_t channel);

    // New images

    // Just large enough for the text, with a transparent background. A NULL font is the built-in one.
    RL_API RLImage rlNewImageText(const RLFont* font, const char* text, float size, RLColor color);

    // Changes along the direction, from one side of the image to the other. 0 degrees is to the right, 90 is down.
    RL_API RLImage rlNewImageGradient(uint32_t width, uint32_t height, float direction, RLColor start, RLColor end);

    // From the middle to the nearest sides. Solid is how much of that has only the inner color, from 0 to 1.
    RL_API RLImage rlNewImageGradientRadial(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer);

    // The same with rectangles instead of circles, so that it reaches all sides
    RL_API RLImage rlNewImageGradientSquare(uint32_t width, uint32_t height, float solid, RLColor inner, RLColor outer);

    // First is the color in the upper left corner
    RL_API RLImage rlNewImageChecked(uint32_t width, uint32_t height, uint32_t checkWidth, uint32_t checkHeight, RLColor first, RLColor second);

    // These are gray, rlConvertImage gives them colors to draw with. The same seed makes the same image, also on other systems.

    // Single pixels that are black or white. Amount is how many are white, from 0 to 1.
    RL_API RLImage rlNewImageWhiteNoise(uint32_t width, uint32_t height, float amount, uint32_t seed);

    // Soft hills and valleys, for clouds and landscapes. HillSize is about how large they are, in pixels.
    // An image with another offset continues the first one, for example { width, 0 } is what comes to the right of it.
    RL_API RLImage rlNewImagePerlinNoise(uint32_t width, uint32_t height, RLPoint2F offset, float hillSize, uint32_t seed);

    // Like the cells of a plant: black in the middle of each, and lighter towards the next. CellSize is in pixels.
    RL_API RLImage rlNewImageCellular(uint32_t width, uint32_t height, uint32_t cellSize, uint32_t seed);

    // Size and format

    RL_API bool rlConvertImage(RLImage* image, RLPixelFormat format);

    // Smooth, for photos and for making anything smaller
    RL_API bool rlResizeImage(RLImage* image, uint32_t width, uint32_t height);

    // Keeps hard pixels, for pixel art
    RL_API bool rlResizeImageNearest(RLImage* image, uint32_t width, uint32_t height);

    // Changes the size of the image but not of the picture in it, whose upper left corner goes to x and y.
    // What is outside is cut off, and the background fills the rest.
    RL_API bool rlResizeImageCanvas(RLImage* image, uint32_t width, uint32_t height, int32_t x, int32_t y, RLColor background);

    // Keeps only the area, see rlCopyImageArea
    RL_API bool rlCropImage(RLImage* image, RLRectangle2F area);

    // Removes the transparent border. Everything with an alpha of at most threshold counts as transparent.
    RL_API bool rlCropImageBorder(RLImage* image, uint8_t threshold);

    // What is inside of that border. Width and height are 0 if nothing is.
    RL_API RLRectangle2F rlGetImageVisibleArea(RLImage image, uint8_t threshold);

    // Clockwise around the middle, in degrees. The image grows to fit, and the background fills the corners.
    RL_API bool rlRotateImage(RLImage* image, float rotation, RLColor background);

    // By 90 degrees, without any loss
    RL_API bool rlRotateImageRight(RLImage* image);
    RL_API bool rlRotateImageLeft(RLImage* image);

    RL_API void rlFlipImageHorizontal(RLImage image);   // Left and right change places
    RL_API void rlFlipImageVertical(RLImage image);

    // Colors

    // These do to all pixels what the functions in reylib_colors.h do to one
    RL_API void rlTintImage(RLImage image, RLColor tint);
    RL_API void rlBrightenImage(RLImage image, float factor);
    RL_API void rlContrastImage(RLImage image, float contrast);

    RL_API void rlInvertImage(RLImage image);           // Keeps the alpha

    // Only where the color and the alpha are exactly the same
    RL_API void rlReplaceImageColor(RLImage image, RLColor color, RLColor replacement);

    // Leaves fewer colors, and mixes pixels of them so that it does not show as much. Each channel gets from 1 to 8 bits,
    // the image keeps its format. For example 5, 6, 5 and 8 is for 16 bit colors.
    RL_API bool rlDitherImage(RLImage image, uint32_t redBits, uint32_t greenBits, uint32_t blueBits, uint32_t alphaBits);

    // Finds the different colors, in the order they appear, and returns how many there are. Stops when there is no more room.
    RL_API uint32_t rlGetImagePalette(RLImage image, RLColor* colors, uint32_t maxCount);

    // Transparency

    // Where the mask is black the image becomes transparent, and where it is white it stays. They have to be equally large.
    // Images without alpha get one.
    RL_API bool rlMaskImage(RLImage* image, RLImage mask);

    // Everything with an alpha of at most threshold gets the color
    RL_API void rlReplaceImageTransparency(RLImage image, RLColor color, uint8_t threshold);

    // For other programs that need the colors multiplied by the alpha. Textures of reylib do that on their own.
    RL_API void rlPremultiplyImage(RLImage image);

    // Filters

    // Radius is about how many pixels the colors spread
    RL_API bool rlBlurImage(RLImage image, float radius);

    // Every pixel becomes the sum of those around it, each times a number of the kernel. That has size rows of size numbers,
    // from the top left, and size has to be odd. For example 0, -1, 0, -1, 5, -1, 0, -1, 0 sharpens. Keeps the alpha.
    RL_API bool rlFilterImage(RLImage image, const float* kernel, uint32_t size);

#if defined(__cplusplus)
}
#endif
