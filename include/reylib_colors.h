#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

// Color, 4 components, R8G8B8A8 (32bit)
typedef struct RLColor
{
    unsigned char R;        // Color red value
    unsigned char G;        // Color green value
    unsigned char B;        // Color blue value
    unsigned char A;        // Color alpha value

#if defined(__cplusplus)
    // No constructors: C and C++ would then disagree on how functions return this type
    static constexpr RLColor FromFloats(float r, float g, float b, float a = 1.0f)
    {
        return RLColor{ (unsigned char)(r * 255), (unsigned char)(g * 255), (unsigned char)(b * 255), (unsigned char)(a * 255) };
    }
#endif
}RLColor;

static inline uint32_t rlColorToInt(RLColor color)
{
    return (((uint32_t)color.R << 24) | ((uint32_t)color.G << 16) | ((uint32_t)color.B << 8) | (uint32_t)color.A);
}

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // The opposite of rlColorToInt, 0xRRGGBBAA. For example rlColorFromInt(0xff8000ff) for orange.
    RL_API RLColor rlColorFromInt(uint32_t value);

    // Red, green, blue and alpha as X, Y, Z and W, from 0 to 1
    RL_API RLVector4F rlColorToVector(RLColor color);
    RL_API RLColor rlColorFromVector(RLVector4F color);

    // X is the hue from 0 to 360 degrees, Y the saturation and Z the value, both from 0 to 1. The alpha is left out.
    RL_API RLVector3F rlColorToHSV(RLColor color);
    RL_API RLColor rlColorFromHSV(float hue, float saturation, float value);

    // The same color with another alpha, from 0 to 1
    RL_API RLColor rlColorAlpha(RLColor color, float alpha);

    // Multiplies the colors, what the tint of a texture does
    RL_API RLColor rlColorTint(RLColor color, RLColor tint);

    // From -1 for black to 1 for white, 0 changes nothing. Keeps the alpha.
    RL_API RLColor rlColorBrightness(RLColor color, float factor);

    // From -1 for gray to 1 for the most contrast, 0 changes nothing. Keeps the alpha.
    RL_API RLColor rlColorContrast(RLColor color, float contrast);

    // From start at 0 to end at 1
    RL_API RLColor rlColorLerp(RLColor start, RLColor end, float amount);

    // What it looks like when a color is drawn on top of the background
    RL_API RLColor rlColorAlphaBlend(RLColor background, RLColor color);

#if defined(__cplusplus)
}
#endif

// Some Basic Colors
// NOTE: Custom raylib color palette for amazing visuals on WHITE background
#define LIGHTGRAY  CLITERAL(RLColor){ 200, 200, 200, 255 }   // Light Gray
#define GRAY       CLITERAL(RLColor){ 130, 130, 130, 255 }   // Gray
#define DARKGRAY   CLITERAL(RLColor){ 80, 80, 80, 255 }      // Dark Gray
#define YELLOW     CLITERAL(RLColor){ 253, 249, 0, 255 }     // Yellow
#define GOLD       CLITERAL(RLColor){ 255, 203, 0, 255 }     // Gold
#define ORANGE     CLITERAL(RLColor){ 255, 161, 0, 255 }     // Orange
#define PINK       CLITERAL(RLColor){ 255, 109, 194, 255 }   // Pink
#define RED        CLITERAL(RLColor){ 230, 41, 55, 255 }     // Red
#define MAROON     CLITERAL(RLColor){ 190, 33, 55, 255 }     // Maroon
#define GREEN      CLITERAL(RLColor){ 0, 228, 48, 255 }      // Green
#define LIME       CLITERAL(RLColor){ 0, 158, 47, 255 }      // Lime
#define DARKGREEN  CLITERAL(RLColor){ 0, 117, 44, 255 }      // Dark Green
#define SKYBLUE    CLITERAL(RLColor){ 102, 191, 255, 255 }   // Sky Blue
#define BLUE       CLITERAL(RLColor){ 0, 121, 241, 255 }     // Blue
#define DARKBLUE   CLITERAL(RLColor){ 0, 82, 172, 255 }      // Dark Blue
#define PURPLE     CLITERAL(RLColor){ 200, 122, 255, 255 }   // Purple
#define VIOLET     CLITERAL(RLColor){ 135, 60, 190, 255 }    // Violet
#define DARKPURPLE CLITERAL(RLColor){ 112, 31, 126, 255 }    // Dark Purple
#define BEIGE      CLITERAL(RLColor){ 211, 176, 131, 255 }   // Beige
#define BROWN      CLITERAL(RLColor){ 127, 106, 79, 255 }    // Brown
#define DARKBROWN  CLITERAL(RLColor){ 76, 63, 47, 255 }      // Dark Brown

#define WHITE      CLITERAL(RLColor){ 255, 255, 255, 255 }   // White
#define BLACK      CLITERAL(RLColor){ 0, 0, 0, 255 }         // Black
#define BLANK      CLITERAL(RLColor){ 0, 0, 0, 0 }           // Blank (Transparent)
#define MAGENTA    CLITERAL(RLColor){ 255, 0, 255, 255 }     // Magenta
#define RAYWHITE   CLITERAL(RLColor){ 245, 245, 245, 255 }   // My own White (raylib logo)
