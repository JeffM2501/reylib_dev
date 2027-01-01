#pragma once

// The Nuklear user interface for reylib programs. An optional extra that is not part of the core library, see extras/README.md.
//
//     struct nk_context* ui = rlNuklearSetup(0);       // after rlInitApp
//
//     // every frame, between rlBeginFrame and rlEndFrame, after everything that is behind the user interface
//     rlNuklearBegin();
//     if (nk_begin(ui, "Window", nk_rect(20, 20, 200, 200), NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_TITLE))
//     {
//         nk_layout_row_dynamic(ui, 30, 1);
//         if (nk_button_label(ui, "Button"))
//             score++;
//     }
//     nk_end(ui);
//     rlNuklearEnd();
//
//     rlNuklearShutdown();                             // before rlShutdown
//
// Include this instead of nuklear.h, which looks different with other options than these.

#if defined(NK_NUKLEAR_H_) && !defined(REYLIB_NUKLEAR)
#error Include reylib_nuklear.h instead of nuklear.h
#endif
#define REYLIB_NUKLEAR

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_BOOL
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_UINT_DRAW_INDEX
#include "nuklear.h"

#include "reylib.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Starts Nuklear with its own font. A size of 0 is a good one for the scale that the user chose for the monitor, see rlGetWindowScale.
    // Returns NULL on failure. There is only one context, and it is valid until rlNuklearShutdown.
    struct nk_context* rlNuklearSetup(float fontSize);

    // Adds fonts to the atlas with the nk_font_atlas_add functions, and returns the one to begin with.
    // Multiply their sizes with density, which is more than 1 where a unit in the window has several pixels. They are then sharp, and as large as without it.
    typedef struct nk_font* (*RLNuklearFontCallback)(struct nk_font_atlas* atlas, float density);

    // The same with your own fonts. Keep them for nk_style_set_font if there are several.
    struct nk_context* rlNuklearSetupWithFonts(RLNuklearFontCallback loadFonts);

    // Also destroys the textures of the fonts
    void rlNuklearShutdown(void);

    // Hands the input of this frame to Nuklear. All windows come after it.
    void rlNuklearBegin(void);

    // Draws all windows to the window of the app or the current render target.
    // End cameras, blend modes and custom shaders before, they would also apply to Nuklear. Ends the scissor.
    void rlNuklearEnd(void);

    // True if the mouse is over a window or used by one, or if a text field is active. The game should then ignore the mouse or keyboard.
    bool rlNuklearWantsMouse(void);
    bool rlNuklearWantsKeyboard(void);

    // For nk_image, nk_button_image and styles. Nuklear only keeps the pointer: the texture has to stay in the same place
    // until rlNuklearEnd, or for as long as it is part of a style. It is drawn with its filter and wrap.
    struct nk_image rlNuklearImage(const RLTexture* texture);

    // Part of a texture, in its pixels
    struct nk_image rlNuklearImageRect(const RLTexture* texture, RLRectangle2F sourceRect);

#if defined(__cplusplus)
}
#endif
