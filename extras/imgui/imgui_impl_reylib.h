#pragma once

// Dear ImGui backend for reylib: window, input and drawing. It has the same functions as the backends that come with ImGui.
// Most programs do not need it, reylib_imgui.h does all of this for them. It is for those that have their own ImGui context.
//
// Needs ImGui 1.92 or newer.

#include "imgui.h"

#include "reylib.h"

#if !defined(IMGUI_DISABLE)

// After rlInitApp and ImGui::CreateContext
IMGUI_IMPL_API bool ImGui_ImplReylib_Init();

// Before ImGui::DestroyContext and rlShutdown
IMGUI_IMPL_API void ImGui_ImplReylib_Shutdown();

// Hands the input of this frame to ImGui. Call it right before ImGui::NewFrame.
// A deltaTime of less than 0 is rlGetFrameTime.
IMGUI_IMPL_API void ImGui_ImplReylib_NewFrame(float deltaTime = -1);

// Draws to the window or the current render target. Ends the scissor.
// A camera or custom shader also applies to ImGui, so end them before.
IMGUI_IMPL_API void ImGui_ImplReylib_RenderDrawData(ImDrawData* drawData);

// Makes a texture usable for ImGui::Image and the others that want an ImTextureRef, with its filter and wrap.
// Only valid until the next ImGui_ImplReylib_NewFrame, so get it every frame. The texture must still be there when ImGui is drawn.
IMGUI_IMPL_API ImTextureID ImGui_ImplReylib_GetTextureID(const RLTexture& texture);

#endif
