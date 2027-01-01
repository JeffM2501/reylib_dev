#include "imgui_impl_reylib.h"

#if !defined(IMGUI_DISABLE)

#include <cfloat>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <vector>

// ImGui can be told to use other vertices, colors and indices, but reylib gets its vertices as they are
static_assert(sizeof(ImDrawVert) == sizeof(RLVertex2D) && offsetof(ImDrawVert, pos) == offsetof(RLVertex2D, Position)
    && offsetof(ImDrawVert, uv) == offsetof(RLVertex2D, TexCoord) && offsetof(ImDrawVert, col) == offsetof(RLVertex2D, Color), "ImDrawVert must have its normal layout");
static_assert(IM_COL32_R_SHIFT == 0 && IM_COL32_A_SHIFT == 24, "IMGUI_USE_BGRA_PACKED_COLOR does not work with reylib");

enum class FilterChoice
{
    FromTexture,
    Linear,
    Nearest
};

struct BackendData
{
    bool WasFocused = false;
    bool IsModifierDown[8] = {};            // From RLPK_LCTRL to RLPK_RGUI

    ImGuiMouseCursor Cursor = ImGuiMouseCursor_Arrow;
    bool HasHiddenCursor = false;           // To only show it again if the program did not hide it itself
    bool HasStartedTextInput = false;       // The same for text input

    FilterChoice Filter = FilterChoice::FromTexture;

    // What ImTextureID points to. A deque does not move them when it grows.
    std::deque<RLTexture> Textures;

    std::vector<uint32_t> Indices;
};

static BackendData* GetBackendData()
{
    return ImGui::GetCurrentContext() ? static_cast<BackendData*>(ImGui::GetIO().BackendPlatformUserData) : nullptr;
}

//----------------------------------------------------------------------------------
// Input
//----------------------------------------------------------------------------------

static ImGuiKey GetKeyFromPlace(RLKeyboardPhysicalKey key)
{
    if (key >= RLPK_A && key <= RLPK_Z)
        return ImGuiKey(ImGuiKey_A + (key - RLPK_A));
    if (key >= RLPK_1 && key <= RLPK_9)
        return ImGuiKey(ImGuiKey_1 + (key - RLPK_1));
    if (key >= RLPK_F1 && key <= RLPK_F12)
        return ImGuiKey(ImGuiKey_F1 + (key - RLPK_F1));
    if (key >= RLPK_F13 && key <= RLPK_F24)
        return ImGuiKey(ImGuiKey_F13 + (key - RLPK_F13));
    if (key >= RLPK_KP_1 && key <= RLPK_KP_9)
        return ImGuiKey(ImGuiKey_Keypad1 + (key - RLPK_KP_1));

    switch (key)
    {
    case RLPK_0: return ImGuiKey_0;
    case RLPK_RETURN: return ImGuiKey_Enter;
    case RLPK_ESCAPE: return ImGuiKey_Escape;
    case RLPK_BACKSPACE: return ImGuiKey_Backspace;
    case RLPK_TAB: return ImGuiKey_Tab;
    case RLPK_SPACE: return ImGuiKey_Space;
    case RLPK_MINUS: return ImGuiKey_Minus;
    case RLPK_EQUALS: return ImGuiKey_Equal;
    case RLPK_LEFTBRACKET: return ImGuiKey_LeftBracket;
    case RLPK_RIGHTBRACKET: return ImGuiKey_RightBracket;
    case RLPK_BACKSLASH: return ImGuiKey_Backslash;
    case RLPK_SEMICOLON: return ImGuiKey_Semicolon;
    case RLPK_APOSTROPHE: return ImGuiKey_Apostrophe;
    case RLPK_GRAVE: return ImGuiKey_GraveAccent;
    case RLPK_COMMA: return ImGuiKey_Comma;
    case RLPK_PERIOD: return ImGuiKey_Period;
    case RLPK_SLASH: return ImGuiKey_Slash;
    case RLPK_CAPSLOCK: return ImGuiKey_CapsLock;
    case RLPK_PRINTSCREEN: return ImGuiKey_PrintScreen;
    case RLPK_SCROLLLOCK: return ImGuiKey_ScrollLock;
    case RLPK_PAUSE: return ImGuiKey_Pause;
    case RLPK_INSERT: return ImGuiKey_Insert;
    case RLPK_HOME: return ImGuiKey_Home;
    case RLPK_PAGEUP: return ImGuiKey_PageUp;
    case RLPK_DELETE: return ImGuiKey_Delete;
    case RLPK_END: return ImGuiKey_End;
    case RLPK_PAGEDOWN: return ImGuiKey_PageDown;
    case RLPK_RIGHT: return ImGuiKey_RightArrow;
    case RLPK_LEFT: return ImGuiKey_LeftArrow;
    case RLPK_DOWN: return ImGuiKey_DownArrow;
    case RLPK_UP: return ImGuiKey_UpArrow;
    case RLPK_NUMLOCKCLEAR: return ImGuiKey_NumLock;
    case RLPK_KP_0: return ImGuiKey_Keypad0;
    case RLPK_KP_PERIOD: return ImGuiKey_KeypadDecimal;
    case RLPK_KP_DIVIDE: return ImGuiKey_KeypadDivide;
    case RLPK_KP_MULTIPLY: return ImGuiKey_KeypadMultiply;
    case RLPK_KP_MINUS: return ImGuiKey_KeypadSubtract;
    case RLPK_KP_PLUS: return ImGuiKey_KeypadAdd;
    case RLPK_KP_ENTER: return ImGuiKey_KeypadEnter;
    case RLPK_KP_EQUALS: return ImGuiKey_KeypadEqual;
    case RLPK_NONUSBACKSLASH: return ImGuiKey_Oem102;
    case RLPK_APPLICATION: return ImGuiKey_Menu;
    case RLPK_LCTRL: return ImGuiKey_LeftCtrl;
    case RLPK_LSHIFT: return ImGuiKey_LeftShift;
    case RLPK_LALT: return ImGuiKey_LeftAlt;
    case RLPK_LGUI: return ImGuiKey_LeftSuper;
    case RLPK_RCTRL: return ImGuiKey_RightCtrl;
    case RLPK_RSHIFT: return ImGuiKey_RightShift;
    case RLPK_RALT: return ImGuiKey_RightAlt;
    case RLPK_RGUI: return ImGuiKey_RightSuper;
    default: return ImGuiKey_None;
    }
}

// What is written on the key matters, so that Ctrl+A is where the A is on a French keyboard.
// Keys without one of these characters, as on a Russian keyboard, count as the ones of a US keyboard in the same place.
static ImGuiKey GetKey(RLKeyboardPhysicalKey key)
{
    int character = int(rlGetLogicalKey(key));
    if (character >= 'a' && character <= 'z')
        return ImGuiKey(ImGuiKey_A + (character - 'a'));
    if (character >= '0' && character <= '9')
        return ImGuiKey(ImGuiKey_0 + (character - '0'));

    switch (character)
    {
    case '\'': return ImGuiKey_Apostrophe;
    case ',': return ImGuiKey_Comma;
    case '-': return ImGuiKey_Minus;
    case '.': return ImGuiKey_Period;
    case '/': return ImGuiKey_Slash;
    case ';': return ImGuiKey_Semicolon;
    case '=': return ImGuiKey_Equal;
    case '[': return ImGuiKey_LeftBracket;
    case '\\': return ImGuiKey_Backslash;
    case ']': return ImGuiKey_RightBracket;
    case '`': return ImGuiKey_GraveAccent;
    default: return GetKeyFromPlace(key);
    }
}

static void AddKeys(BackendData* data)
{
    ImGuiIO& io = ImGui::GetIO();

    for (uint32_t i = 0; i < rlGetKeyDownEventListSize(); i++)
    {
        bool isDown = false;
        RLKeyboardPhysicalKey key = rlGetKeyDownEventListItem(i, &isDown);

        // ImGui wants to know about Ctrl and the others before the keys they are used with. Left and right are 4 apart.
        if (key >= RLPK_LCTRL && key <= RLPK_RGUI)
        {
            static const ImGuiKey modifiers[4] = { ImGuiMod_Ctrl, ImGuiMod_Shift, ImGuiMod_Alt, ImGuiMod_Super };
            int modifier = (key - RLPK_LCTRL) % 4;
            data->IsModifierDown[key - RLPK_LCTRL] = isDown;
            io.AddKeyEvent(modifiers[modifier], data->IsModifierDown[modifier] || data->IsModifierDown[modifier + 4]);
        }

        io.AddKeyEvent(GetKey(key), isDown);
    }

    io.AddInputCharactersUTF8(rlGetTextInput());
}

static void AddMouseButton(RLMouseButton button, int imguiButton)
{
    ImGuiIO& io = ImGui::GetIO();
    bool isDown = rlIsMouseButtonDown(button);

    // Both can happen in one frame, and then how it is now tells which one was the last
    if (isDown ? rlIsMouseButtonReleased(button) : rlIsMouseButtonPressed(button))
        io.AddMouseButtonEvent(imguiButton, !isDown);
    if (rlIsMouseButtonPressed(button) || rlIsMouseButtonReleased(button))
        io.AddMouseButtonEvent(imguiButton, isDown);
}

static void AddMouse()
{
    ImGuiIO& io = ImGui::GetIO();

    if (io.WantSetMousePos && !rlIsCursorLocked())
        rlSetMousePosition({ io.MousePos.x, io.MousePos.y });

    // While it is locked it turns the camera of a game, and is nowhere
    bool isDragging = rlIsMouseButtonDown(RLMB_LEFT) || rlIsMouseButtonDown(RLMB_RIGHT) || rlIsMouseButtonDown(RLMB_MIDDLE);
    if (!rlIsCursorLocked() && (rlIsCursorInWindow() || isDragging))
    {
        RLPoint2F position = rlGetMousePosition();
        io.AddMousePosEvent(position.X, position.Y);
    }
    else
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);

    AddMouseButton(RLMB_LEFT, ImGuiMouseButton_Left);
    AddMouseButton(RLMB_RIGHT, ImGuiMouseButton_Right);
    AddMouseButton(RLMB_MIDDLE, ImGuiMouseButton_Middle);
    AddMouseButton(RLMB_BACK, 3);
    AddMouseButton(RLMB_FORWARD, 4);

    RLVector2F wheel = rlGetMouseWheelMove();
    io.AddMouseWheelEvent(-wheel.X, wheel.Y);
}

static void UpdateMouseCursor(BackendData* data)
{
    ImGuiIO& io = ImGui::GetIO();
    if ((io.ConfigFlags & ImGuiConfigFlags_NoMouseCursorChange) || rlIsCursorLocked())
        return;

    ImGuiMouseCursor cursor = ImGui::GetMouseCursor();
    bool isHidden = io.MouseDrawCursor || cursor == ImGuiMouseCursor_None;
    if (isHidden && !data->HasHiddenCursor)
        rlHideCursor();
    else if (!isHidden && data->HasHiddenCursor)
        rlShowCursor();
    data->HasHiddenCursor = isHidden;

    // Only when it changes, so that a program can have its own while the mouse is not over ImGui
    if (isHidden || cursor == data->Cursor)
        return;
    data->Cursor = cursor;

    switch (cursor)
    {
    case ImGuiMouseCursor_TextInput: rlSetMouseCursor(RLMC_TEXT); break;
    case ImGuiMouseCursor_ResizeAll: rlSetMouseCursor(RLMC_MOVE); break;
    case ImGuiMouseCursor_ResizeNS: rlSetMouseCursor(RLMC_RESIZE_NS); break;
    case ImGuiMouseCursor_ResizeEW: rlSetMouseCursor(RLMC_RESIZE_EW); break;
    case ImGuiMouseCursor_ResizeNESW: rlSetMouseCursor(RLMC_RESIZE_NESW); break;
    case ImGuiMouseCursor_ResizeNWSE: rlSetMouseCursor(RLMC_RESIZE_NWSE); break;
    case ImGuiMouseCursor_Hand: rlSetMouseCursor(RLMC_POINTER); break;
    case ImGuiMouseCursor_Wait: rlSetMouseCursor(RLMC_WAIT); break;
    case ImGuiMouseCursor_Progress: rlSetMouseCursor(RLMC_PROGRESS); break;
    case ImGuiMouseCursor_NotAllowed: rlSetMouseCursor(RLMC_NOT_ALLOWED); break;
    default: rlSetMouseCursor(RLMC_DEFAULT); break;
    }
}

static void AddGamepad()
{
    ImGuiIO& io = ImGui::GetIO();
    io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
    if (!(io.ConfigFlags & ImGuiConfigFlags_NavEnableGamepad))
        return;

    uint32_t gamepad = 0;
    while (gamepad < RL_MAX_GAMEPADS && !rlIsGamepadAvailable(gamepad))
        gamepad++;

    // Without one, the functions below say that nothing is pressed
    if (gamepad < RL_MAX_GAMEPADS)
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;

    static const struct { RLGamepadButton Button; ImGuiKey Key; } buttons[] =
    {
        { RLGB_START, ImGuiKey_GamepadStart }, { RLGB_BACK, ImGuiKey_GamepadBack },
        { RLGB_WEST, ImGuiKey_GamepadFaceLeft }, { RLGB_EAST, ImGuiKey_GamepadFaceRight },
        { RLGB_NORTH, ImGuiKey_GamepadFaceUp }, { RLGB_SOUTH, ImGuiKey_GamepadFaceDown },
        { RLGB_DPAD_LEFT, ImGuiKey_GamepadDpadLeft }, { RLGB_DPAD_RIGHT, ImGuiKey_GamepadDpadRight },
        { RLGB_DPAD_UP, ImGuiKey_GamepadDpadUp }, { RLGB_DPAD_DOWN, ImGuiKey_GamepadDpadDown },
        { RLGB_LEFT_SHOULDER, ImGuiKey_GamepadL1 }, { RLGB_RIGHT_SHOULDER, ImGuiKey_GamepadR1 },
        { RLGB_LEFT_STICK, ImGuiKey_GamepadL3 }, { RLGB_RIGHT_STICK, ImGuiKey_GamepadR3 }
    };
    for (const auto& button : buttons)
        io.AddKeyEvent(button.Key, rlIsGamepadButtonDown(gamepad, button.Button));

    RLVector2F left = rlGetGamepadStick(gamepad, RLGS_LEFT);
    RLVector2F right = rlGetGamepadStick(gamepad, RLGS_RIGHT);
    const struct { ImGuiKey Key; float Value; } axes[] =
    {
        { ImGuiKey_GamepadL2, rlGetGamepadAxis(gamepad, RLGA_LEFT_TRIGGER) }, { ImGuiKey_GamepadR2, rlGetGamepadAxis(gamepad, RLGA_RIGHT_TRIGGER) },
        { ImGuiKey_GamepadLStickLeft, -left.X }, { ImGuiKey_GamepadLStickRight, left.X },
        { ImGuiKey_GamepadLStickUp, -left.Y }, { ImGuiKey_GamepadLStickDown, left.Y },
        { ImGuiKey_GamepadRStickLeft, -right.X }, { ImGuiKey_GamepadRStickRight, right.X },
        { ImGuiKey_GamepadRStickUp, -right.Y }, { ImGuiKey_GamepadRStickDown, right.Y }
    };
    for (const auto& axis : axes)
    {
        float value = axis.Value > 0 ? axis.Value : 0;
        io.AddKeyAnalogEvent(axis.Key, value > 0.1f, value);
    }
}

static void StopTextInput(BackendData* data)
{
    if (data->HasStartedTextInput)
        rlStopTextInput();
    data->HasStartedTextInput = false;
}

// ImGui calls this when a text field becomes active, when its cursor moves, and when it is left
static void SetTextInput(ImGuiContext*, ImGuiViewport*, ImGuiPlatformImeData* ime)
{
    BackendData* data = GetBackendData();
    if (!ime->WantVisible && !ime->WantTextInput)
    {
        StopTextInput(data);
        return;
    }

    if (ime->WantVisible)
        rlSetTextInputArea({ ime->InputPos.x, ime->InputPos.y, 1, ime->InputLineHeight }, 0);

    if (!rlIsTextInputActive())
    {
        rlStartTextInput();
        data->HasStartedTextInput = true;
    }
}

//----------------------------------------------------------------------------------
// Textures
//----------------------------------------------------------------------------------

static ImTextureID MakeTextureID(const RLTexture* texture)
{
    return (ImTextureID)(intptr_t)texture;
}

// A part of the texture as an image of its own
static RLImage CopyPixels(ImTextureData* texture, int x, int y, int width, int height)
{
    RLImage image = {};
    image.Pixels = rlMemAlloc(size_t(width) * size_t(height) * 4);
    if (!image.Pixels)
        return image;

    image.Width = uint32_t(width);
    image.Height = uint32_t(height);
    image.Format = RLPF_RGBA8;

    for (int row = 0; row < height; row++)
    {
        const unsigned char* source = static_cast<const unsigned char*>(texture->GetPixelsAt(x, y + row));
        unsigned char* destination = static_cast<unsigned char*>(image.Pixels) + size_t(row) * size_t(width) * 4;

        if (texture->Format == ImTextureFormat_RGBA32)
        {
            memcpy(destination, source, size_t(width) * 4);
            continue;
        }

        // White that is as opaque as the one byte of the pixel says
        memset(destination, 255, size_t(width) * 4);
        for (int i = 0; i < width; i++)
            destination[i * 4 + 3] = source[i];
    }
    return image;
}

static void DestroyTexture(ImTextureData* texture)
{
    RLTexture* data = static_cast<RLTexture*>(texture->BackendUserData);
    if (data)
    {
        rlDestroyTexture(*data);
        IM_DELETE(data);
    }

    texture->BackendUserData = nullptr;
    texture->SetTexID(ImTextureID_Invalid);
    texture->SetStatus(ImTextureStatus_Destroyed);
}

// For the textures of ImGui itself, which are its fonts. New characters are added to them when they are first needed.
static void UpdateTexture(ImTextureData* texture)
{
    if (texture->Status == ImTextureStatus_WantCreate)
    {
        RLImage image = CopyPixels(texture, 0, 0, texture->Width, texture->Height);
        RLTexture* data = IM_NEW(RLTexture)(rlLoadTextureFromImage(image));
        rlDestroyImage(image);

        // If it could not be created, what uses it is not drawn
        texture->BackendUserData = data;
        texture->SetTexID(MakeTextureID(data));
        texture->SetStatus(ImTextureStatus_OK);
    }
    else if (texture->Status == ImTextureStatus_WantUpdates)
    {
        ImTextureRect area = texture->UpdateRect;
        RLImage image = CopyPixels(texture, area.x, area.y, area.w, area.h);
        rlUpdateTextureArea(*static_cast<RLTexture*>(texture->BackendUserData), image, area.x, area.y);
        rlDestroyImage(image);
        texture->SetStatus(ImTextureStatus_OK);
    }
    else if (texture->Status == ImTextureStatus_WantDestroy && texture->UnusedFrames > 0)
        DestroyTexture(texture);
}

ImTextureID ImGui_ImplReylib_GetTextureID(const RLTexture& texture)
{
    BackendData* data = GetBackendData();
    IM_ASSERT(data != nullptr && "Call ImGui_ImplReylib_Init first");

    // ImGui can only draw things together if they have the same number
    for (const RLTexture& known : data->Textures)
    {
        if (known.Texture == texture.Texture && known.Filter == texture.Filter && known.Wrap == texture.Wrap)
            return MakeTextureID(&known);
    }

    data->Textures.push_back(texture);
    return MakeTextureID(&data->Textures.back());
}

//----------------------------------------------------------------------------------
// Drawing
//----------------------------------------------------------------------------------

// These are put between the draw commands of a window, see ImDrawList::AddCallback
static void UseFilterFromTexture(const ImDrawList*, const ImDrawCmd*)
{
    GetBackendData()->Filter = FilterChoice::FromTexture;
}

static void UseLinearFilter(const ImDrawList*, const ImDrawCmd*)
{
    GetBackendData()->Filter = FilterChoice::Linear;
}

static void UseNearestFilter(const ImDrawList*, const ImDrawCmd*)
{
    GetBackendData()->Filter = FilterChoice::Nearest;
}

static void DrawCommand(BackendData* data, const ImDrawList* list, const ImDrawCmd& command)
{
    RLTexture texture = *reinterpret_cast<const RLTexture*>((intptr_t)command.GetTexID());
    if (data->Filter != FilterChoice::FromTexture)
        texture.Filter = data->Filter == FilterChoice::Linear ? RLTF_LINEAR : RLTF_NEAREST;

    // They normally have 16 bits
    const ImDrawIdx* indices = list->IdxBuffer.Data + command.IdxOffset;
    data->Indices.assign(indices, indices + command.ElemCount);

    const RLVertex2D* vertices = reinterpret_cast<const RLVertex2D*>(list->VtxBuffer.Data + command.VtxOffset);
    uint32_t vertexCount = uint32_t(list->VtxBuffer.Size) - command.VtxOffset;
    rlDrawTriangles(&texture, vertices, vertexCount, data->Indices.data(), command.ElemCount);
}

void ImGui_ImplReylib_RenderDrawData(ImDrawData* drawData)
{
    BackendData* data = GetBackendData();
    IM_ASSERT(data != nullptr && "Call ImGui_ImplReylib_Init first");

    if (drawData->Textures)
    {
        for (ImTextureData* texture : *drawData->Textures)
            UpdateTexture(texture);
    }

    // Minimized
    if (drawData->DisplaySize.x <= 0 || drawData->DisplaySize.y <= 0)
        return;

    data->Filter = FilterChoice::FromTexture;

    for (const ImDrawList* list : drawData->CmdLists)
    {
        for (const ImDrawCmd& command : list->CmdBuffer)
        {
            RLRectangle2F area = { command.ClipRect.x, command.ClipRect.y, command.ClipRect.z - command.ClipRect.x, command.ClipRect.w - command.ClipRect.y };
            if (!command.UserCallback && (area.Width <= 0 || area.Height <= 0))
                continue;

            // Again for each one, as a callback can change it
            rlBeginScissor(area);

            if (command.UserCallback)
                command.UserCallback(list, &command);
            else if (command.ElemCount > 0)
                DrawCommand(data, list, command);
        }
    }

    rlEndScissor();
}

//----------------------------------------------------------------------------------
// Start, frame and end
//----------------------------------------------------------------------------------

static const char* GetClipboard(ImGuiContext*)
{
    return rlGetClipboardText();
}

static void SetClipboard(ImGuiContext*, const char* text)
{
    rlSetClipboardText(text);
}

bool ImGui_ImplReylib_Init()
{
    ImGuiIO& io = ImGui::GetIO();
    IMGUI_CHECKVERSION();
    IM_ASSERT(io.BackendPlatformUserData == nullptr && io.BackendRendererUserData == nullptr && "There already is a backend");

    BackendData* data = IM_NEW(BackendData)();
    io.BackendPlatformUserData = data;
    io.BackendRendererUserData = data;
    io.BackendPlatformName = "imgui_impl_reylib";
    io.BackendRendererName = "imgui_impl_reylib";
    io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors | ImGuiBackendFlags_HasSetMousePos | ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;

    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    platform.Platform_GetClipboardTextFn = GetClipboard;
    platform.Platform_SetClipboardTextFn = SetClipboard;
    platform.Platform_SetImeDataFn = SetTextInput;
#if IMGUI_VERSION_NUM >= 19280
    platform.DrawCallback_ResetRenderState = UseFilterFromTexture;
    platform.DrawCallback_SetSamplerFromTex = UseFilterFromTexture;
    platform.DrawCallback_SetSamplerLinear = UseLinearFilter;
    platform.DrawCallback_SetSamplerNearest = UseNearestFilter;
#endif
    return true;
}

void ImGui_ImplReylib_Shutdown()
{
    BackendData* data = GetBackendData();
    if (!data)
        return;

    StopTextInput(data);
    if (data->HasHiddenCursor)
        rlShowCursor();

    ImGuiIO& io = ImGui::GetIO();
    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();

    // The others also belong to another context
    for (ImTextureData* texture : platform.Textures)
    {
        if (texture->RefCount == 1)
            DestroyTexture(texture);
    }

    platform.ClearPlatformHandlers();
    platform.ClearRendererHandlers();

    io.BackendPlatformUserData = nullptr;
    io.BackendRendererUserData = nullptr;
    io.BackendPlatformName = nullptr;
    io.BackendRendererName = nullptr;
    io.BackendFlags &= ~(ImGuiBackendFlags_HasMouseCursors | ImGuiBackendFlags_HasSetMousePos | ImGuiBackendFlags_HasGamepad | ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures);
    IM_DELETE(data);
}

void ImGui_ImplReylib_NewFrame(float deltaTime)
{
    BackendData* data = GetBackendData();
    IM_ASSERT(data != nullptr && "Call ImGui_ImplReylib_Init first");
    data->Textures.clear();

    ImGuiIO& io = ImGui::GetIO();
    if (deltaTime < 0)
        deltaTime = rlGetFrameTime();
    io.DeltaTime = deltaTime > 0 ? deltaTime : 0.0001f;     // ImGui does not allow 0

    RLVector2F size = rlGetWindowSize();
    RLVector2F pixels = rlGetWindowPixelSize();
    io.DisplaySize = ImVec2(size.X, size.Y);
    if (size.X > 0 && size.Y > 0)
        io.DisplayFramebufferScale = ImVec2(pixels.X / size.X, pixels.Y / size.Y);

    bool isFocused = rlIsWindowFocused();
    if (isFocused != data->WasFocused)
        io.AddFocusEvent(isFocused);
    data->WasFocused = isFocused;

    AddKeys(data);
    AddMouse();
    AddGamepad();
    UpdateMouseCursor(data);
}

#endif
