#pragma once

// Dear ImGui for reylib programs, in the style of rlImGui. An optional extra that is not part of the core library, see extras/README.md.
//
//     rlImGuiSetup(true);              // after rlInitApp
//
//     // every frame, between rlBeginFrame and rlEndFrame, after everything that is behind the user interface
//     rlImGuiBegin();
//     ImGui::ShowDemoWindow();         // any ImGui functions
//     rlImGuiEnd();
//
//     rlImGuiShutdown();               // before rlShutdown
//
// Include imgui.h for the functions of ImGui itself. This header also works in C.
// To manage the ImGui context yourself, use imgui_impl_reylib.h instead.
//
// ImGui::GetIO().WantCaptureMouse and WantCaptureKeyboard tell when the game should ignore the mouse or keyboard.
// For gamepads, call rlInitGamepads and add ImGuiConfigFlags_NavEnableGamepad to ImGui::GetIO().ConfigFlags.

#include "reylib.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Creates the ImGui context, with the dark or the light colors. Everything is as large as the user chose for the monitor, see rlGetWindowScale.
    void rlImGuiSetup(bool darkTheme);

    // The same in two parts, to change something in between, such as ImGui::GetIO().ConfigFlags or the style
    void rlImGuiBeginInitImGui(void);
    void rlImGuiEndInitImGui(void);

    // Called by the setup to add fonts, with ImGui::GetIO().Fonts. Set it before. Without it there is the font of ImGui.
    void rlImGuiSetLoadFontsCallback(void (*callback)(void));

    // Also destroys the textures of the fonts
    void rlImGuiShutdown(void);

    // Starts a frame of ImGui with the input of this frame
    void rlImGuiBegin(void);

    // The same with a time in seconds since the last one, instead of rlGetFrameTime
    void rlImGuiBeginDelta(float deltaTime);

    // Draws everything since rlImGuiBegin to the window or the current render target.
    // End cameras, blend modes and custom shaders before, they would also apply to ImGui. Ends the scissor.
    void rlImGuiEnd(void);

    // Textures in ImGui windows, at the current position. They keep their filter and wrap.
    // Do not destroy them before rlImGuiEnd. Render targets do not have to be flipped.
    // For the functions of ImGui that want a texture, use ImGui_ImplReylib_GetTextureID in imgui_impl_reylib.h.

    void rlImGuiImage(RLTexture texture);
    void rlImGuiImageSize(RLTexture texture, RLVector2F size);

    // Part of a texture, in its pixels. A negative width or height flips it.
    void rlImGuiImageRect(RLTexture texture, RLVector2F size, RLRectangle2F sourceRect);

    // As large as fits into the rest of the window, without changing its shape. For the view of a game in an editor.
    void rlImGuiImageFit(RLTexture texture, bool center);

    // Returns true when it is clicked. The name has to be different for each button in a window, it is not shown.
    bool rlImGuiImageButton(const char* name, RLTexture texture);
    bool rlImGuiImageButtonSize(const char* name, RLTexture texture, RLVector2F size);

#if defined(__cplusplus)
}
#endif
