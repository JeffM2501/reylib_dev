#pragma once

#include "reylib_lib_utils.h"
#include "reylib_colors.h"
#include "reylib_geometry_types.h"
#include "reylib_textures.h"

// Text and fonts. All text is UTF-8.
//
//  - Fonts are passed by const pointer in C, in C++ also by const reference.
//    NULL is the built-in font, which has the ASCII characters and looks best at sizes that are multiples of 10,
//    and rough when it is rotated.
//  - To load fonts from files, see reylib_io_font.h.
//  - \n begins a new line, \t is as wide as 4 spaces.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // One character of a font
    typedef struct RLGlyph
    {
        uint32_t Codepoint;         // The Unicode number of the character

        RLRectangle2F Source;       // Where it is in the texture
        RLVector2F Offset;          // From the current position at the top of the line to the upper left corner
        float Advance;              // How far it moves the current position
    }RLGlyph;

    // Moves two characters closer together or further apart
    typedef struct RLKerning
    {
        uint32_t Left;
        uint32_t Right;
        float Advance;
    }RLKerning;

    // Glyphs and Kernings have to come from rlMemAlloc, rlDestroyFont frees them.
    // All sizes are for text that is drawn at Size, other sizes are scaled from there.
    typedef struct RLFont
    {
        RLTexture Texture;          // White, with the shape of the glyphs in the alpha channel

        float Size;                 // The size that the glyphs were made for, in pixels
        float LineHeight;           // The distance from one line to the next
        float LetterSpacing;        // Extra space between characters

        RLGlyph* Glyphs;            // Sorted by Codepoint
        uint32_t GlyphCount;

        RLKerning* Kernings;        // Sorted by Left, then by Right. Can be NULL.
        uint32_t KerningCount;
    }RLFont;

    // Before the app has started it can only be drawn to images, see rlBeginImage. Must not be destroyed.
    RL_API const RLFont* rlGetDefaultFont(void);

    // Also clears the structure, so doing it twice is safe
    RL_API void rlDestroyFont(RLFont* font);

    // Returns the replacement character or ? if the font does not have the character, and NULL if it has none of them
    RL_API const RLGlyph* rlGetGlyph(const RLFont* font, uint32_t codepoint);

    // The position is the upper left corner of the text, size is its height in pixels
    RL_API void rlDrawText(const RLFont* font, const char* text, RLPoint2F position, float size, RLColor color);

    // Rotation is clockwise in degrees. Center is the point to rotate around, relative to the upper left corner.
    RL_API void rlDrawTextRotated(const RLFont* font, const char* text, RLPoint2F position, float size, float rotation, RLPoint2F center, RLColor color);

    RL_API void rlDrawCodepoint(const RLFont* font, uint32_t codepoint, RLPoint2F position, float size, RLColor color);

    // The width of the longest line and the height of all lines
    RL_API RLVector2F rlMeasureText(const RLFont* font, const char* text, float size);

    // Draws the frames per second with the built-in font
    RL_API void rlDrawFPS(RLPoint2F position, RLColor color);

    // Returns the character that text points to and moves text behind it.
    // Returns 0 at the end of the text, and the replacement character 0xFFFD for bytes that are not valid.
    RL_API uint32_t rlGetNextCodepoint(const char** text);
    RL_API uint32_t rlGetCodepointCount(const char* text);

    // Writes the character and a 0 to buffer. Returns the number of bytes without the 0.
    RL_API uint32_t rlCodepointToUTF8(uint32_t codepoint, char buffer[5]);

#if defined(__cplusplus)
}

inline void rlDestroyFont(RLFont& font) { rlDestroyFont(&font); }
inline const RLGlyph* rlGetGlyph(const RLFont& font, uint32_t codepoint) { return rlGetGlyph(&font, codepoint); }
inline void rlDrawText(const RLFont& font, const char* text, RLPoint2F position, float size, RLColor color) { rlDrawText(&font, text, position, size, color); }
inline void rlDrawTextRotated(const RLFont& font, const char* text, RLPoint2F position, float size, float rotation, RLPoint2F center, RLColor color) { rlDrawTextRotated(&font, text, position, size, rotation, center, color); }
inline void rlDrawCodepoint(const RLFont& font, uint32_t codepoint, RLPoint2F position, float size, RLColor color) { rlDrawCodepoint(&font, codepoint, position, size, color); }
inline RLVector2F rlMeasureText(const RLFont& font, const char* text, float size) { return rlMeasureText(&font, text, size); }
#endif
