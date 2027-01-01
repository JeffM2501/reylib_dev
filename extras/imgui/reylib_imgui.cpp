#include "reylib_imgui.h"

#include "imgui_impl_reylib.h"

#include <cmath>

static ImGuiContext* Context = nullptr;
static void (*LoadFonts)() = nullptr;

// The ImGui functions of the program have to use the same context
static void UseContext()
{
    IM_ASSERT(Context != nullptr && "Call rlImGuiSetup first");
    ImGui::SetCurrentContext(Context);
}

// How much larger things have to be in the coordinates of the window. Where these are not pixels, the system already does a part of it.
static float GetUserInterfaceScale()
{
    RLVector2F size = rlGetWindowSize();
    RLVector2F pixels = rlGetWindowPixelSize();
    float density = size.X > 0 && pixels.X > 0 ? pixels.X / size.X : 1;
    return rlGetWindowScale() / density;
}

void rlImGuiSetLoadFontsCallback(void (*callback)(void))
{
    LoadFonts = callback;
}

void rlImGuiBeginInitImGui(void)
{
    if (!Context)
        Context = ImGui::CreateContext();
    UseContext();
}

void rlImGuiEndInitImGui(void)
{
    UseContext();

    if (LoadFonts)
        LoadFonts();

    float scale = GetUserInterfaceScale();
    ImGui::GetStyle().ScaleAllSizes(scale);
    ImGui::GetStyle().FontScaleDpi = scale;

    ImGui_ImplReylib_Init();
}

void rlImGuiSetup(bool darkTheme)
{
    rlImGuiBeginInitImGui();

    if (darkTheme)
        ImGui::StyleColorsDark();
    else
        ImGui::StyleColorsLight();

    rlImGuiEndInitImGui();
}

void rlImGuiShutdown(void)
{
    if (!Context)
        return;

    UseContext();
    ImGui_ImplReylib_Shutdown();
    ImGui::DestroyContext(Context);
    Context = nullptr;
}

void rlImGuiBegin(void)
{
    rlImGuiBeginDelta(rlGetFrameTime());
}

void rlImGuiBeginDelta(float deltaTime)
{
    UseContext();
    ImGui_ImplReylib_NewFrame(deltaTime);
    ImGui::NewFrame();
}

void rlImGuiEnd(void)
{
    UseContext();
    ImGui::Render();
    ImGui_ImplReylib_RenderDrawData(ImGui::GetDrawData());
}

void rlImGuiImage(RLTexture texture)
{
    rlImGuiImageSize(texture, { texture.Bounds.Width, texture.Bounds.Height });
}

void rlImGuiImageSize(RLTexture texture, RLVector2F size)
{
    rlImGuiImageRect(texture, size, texture.Bounds);
}

void rlImGuiImageRect(RLTexture texture, RLVector2F size, RLRectangle2F sourceRect)
{
    // Like rlDrawTextureRect: a negative size only flips, the position is still the upper left corner
    ImVec2 start(sourceRect.X / texture.Bounds.Width, sourceRect.Y / texture.Bounds.Height);
    ImVec2 end((sourceRect.X + fabsf(sourceRect.Width)) / texture.Bounds.Width, (sourceRect.Y + fabsf(sourceRect.Height)) / texture.Bounds.Height);
    if (sourceRect.Width < 0)
    {
        float temp = start.x;
        start.x = end.x;
        end.x = temp;
    }
    if (sourceRect.Height < 0)
    {
        float temp = start.y;
        start.y = end.y;
        end.y = temp;
    }

    UseContext();
    if (texture.Texture)
        ImGui::Image(ImGui_ImplReylib_GetTextureID(texture), ImVec2(size.X, size.Y), start, end);
    else
        ImGui::Dummy(ImVec2(size.X, size.Y));
}

void rlImGuiImageFit(RLTexture texture, bool center)
{
    UseContext();
    ImVec2 area = ImGui::GetContentRegionAvail();
    if (!texture.Texture || area.x <= 0 || area.y <= 0)
        return;

    float scale = fminf(area.x / texture.Bounds.Width, area.y / texture.Bounds.Height);
    RLVector2F size = { floorf(texture.Bounds.Width * scale), floorf(texture.Bounds.Height * scale) };

    if (center)
    {
        ImVec2 position = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImVec2(position.x + floorf((area.x - size.X) / 2), position.y + floorf((area.y - size.Y) / 2)));
    }

    rlImGuiImageSize(texture, size);
}

bool rlImGuiImageButton(const char* name, RLTexture texture)
{
    return rlImGuiImageButtonSize(name, texture, { texture.Bounds.Width, texture.Bounds.Height });
}

bool rlImGuiImageButtonSize(const char* name, RLTexture texture, RLVector2F size)
{
    UseContext();
    if (!texture.Texture)
        return ImGui::Button(name, ImVec2(size.X, size.Y));

    return ImGui::ImageButton(name, ImGui_ImplReylib_GetTextureID(texture), ImVec2(size.X, size.Y));
}
