// Checks the public API from C++. Returns the number of failed checks.
// Run it from any folder, it needs a display and a GPU but no user input.

#include "reylib.h"

// This includes reylib_io_image.h, which has to work before its implementation
#define REYLIB_IO_MODEL_IMPLEMENTATION
#include "reylib_io_model.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
#include "reylib_io_image_save.h"

#define REYLIB_IO_FONT_IMPLEMENTATION
#include "reylib_io_font.h"

#define REYLIB_IO_AUDIO_IMPLEMENTATION
#include "reylib_io_audio.h"

#define REYLIB_IO_SHADER_IMPLEMENTATION
#include "reylib_io_shader.h"

// Made from the .hlsl files next to them with tools/make_shader.py
#include "shaders/plain.h"
#include "shaders/values.h"

#include "SDL3/SDL.h"

#include <cstdio>
#include <initializer_list>
#include <string>
#include <type_traits>

static int Failures = 0;

static void Check(bool passed, const char* name)
{
    printf("%s %s\n", passed ? "ok  " : "FAIL", name);
    if (!passed)
        Failures++;
}

// A name for a file, that is different every time the test runs. Two of them can then run in the same folder.
static std::string TestPath(const char* ending)
{
    static const Uint64 id = SDL_GetPerformanceCounter() ^ (Uint64)(uintptr_t)SDL_GetCurrentThreadID() << 40;
    return "api_test_" + std::to_string(id) + ending;
}

// A structure that is not an aggregate is returned differently by C and C++ on MSVC
static_assert(std::is_aggregate_v<RLColor> && std::is_trivial_v<RLColor>, "RLColor must stay a plain C structure");
static_assert(std::is_aggregate_v<RLVector2F> && std::is_trivial_v<RLVector2F>, "RLVector2F must stay a plain C structure");
static_assert(std::is_aggregate_v<RLRectangle2F> && std::is_trivial_v<RLRectangle2F>, "RLRectangle2F must stay a plain C structure");
static_assert(std::is_aggregate_v<RLImage> && std::is_trivial_v<RLImage>, "RLImage must stay a plain C structure");
static_assert(std::is_aggregate_v<RLTexture> && std::is_trivial_v<RLTexture> && std::is_trivial_v<RLImageAnimation>, "RLTexture must stay a plain C structure");
static_assert(std::is_aggregate_v<RLCamera2D> && std::is_trivial_v<RLCamera2D>, "RLCamera2D must stay a plain C structure");
static_assert(std::is_aggregate_v<RLFont> && std::is_trivial_v<RLFont>, "RLFont must stay a plain C structure");
static_assert(std::is_aggregate_v<RLWave> && std::is_trivial_v<RLWave>, "RLWave must stay a plain C structure");
static_assert(std::is_aggregate_v<RLSound> && std::is_trivial_v<RLSound>, "RLSound must stay a plain C structure");
static_assert(std::is_aggregate_v<RLMusic> && std::is_trivial_v<RLMusic>, "RLMusic must stay a plain C structure");
static_assert(std::is_aggregate_v<RLTransform2D> && std::is_trivial_v<RLTransform2D>, "RLTransform2D must stay a plain C structure");
static_assert(std::is_aggregate_v<RLMeshData> && std::is_trivial_v<RLMeshData>, "RLMeshData must stay a plain C structure");
static_assert(std::is_aggregate_v<RLMesh> && std::is_trivial_v<RLMesh>, "RLMesh must stay a plain C structure");
static_assert(std::is_aggregate_v<RLMaterial> && std::is_trivial_v<RLMaterial>, "RLMaterial must stay a plain C structure");
static_assert(std::is_aggregate_v<RLLight> && std::is_trivial_v<RLLight>, "RLLight must stay a plain C structure");
static_assert(std::is_aggregate_v<RLModelData> && std::is_trivial_v<RLModelData>, "RLModelData must stay a plain C structure");
static_assert(std::is_aggregate_v<RLPose> && std::is_trivial_v<RLPose> && std::is_trivial_v<RLAnimation> && std::is_trivial_v<RLBone> && std::is_trivial_v<RLTransform3D>, "Animations must stay plain C structures");
static_assert(std::is_aggregate_v<RLShaderData> && std::is_trivial_v<RLShaderData> && std::is_trivial_v<RLShader>, "Shaders must stay plain C structures");
static_assert(sizeof(RLVertexBones) == 24, "The GPU reads RLVertexBones");
static_assert(std::is_aggregate_v<RLModel> && std::is_trivial_v<RLModel>, "RLModel must stay a plain C structure");

static void PushKey(SDL_Scancode scancode, bool down)
{
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = scancode;
    event.key.down = down;
    SDL_PushEvent(&event);
}

static void TestTypes()
{
    RLColor gray = LIGHTGRAY;
    Check(gray.R == 200 && gray.A == 255, "color macros work in C++");
    Check(rlColorToInt(RLColor{ 1, 2, 3, 4 }) == 0x01020304u, "rlColorToInt");
    Check(RLColor::FromFloats(1, 0, 0).R == 255 && RLColor::FromFloats(1, 0, 0).A == 255, "RLColor::FromFloats");
    Check(RLVector2F::UnitX().X == 1 && RLVector2F{ 1.5f, 2 }.Y == 2, "RLVector2F");
    Check(RLTransform2D::FromTranslation({ 3, 4 }).Scale.X == 1, "RLTransform2D::FromTranslation");
}

static bool PixelIs(const RLImage& image, uint32_t index, std::initializer_list<int> channels)
{
    if (!image.Pixels || rlGetPixelFormatSize(image.Format) != channels.size())
        return false;

    const unsigned char* pixel = (const unsigned char*)image.Pixels + index * channels.size();
    for (int channel : channels)
    {
        if (*pixel++ != channel)
            return false;
    }
    return true;
}

static void TestImages()
{
    RLImage opaque = rlNewImage(4, 4, false, RLColor{ 10, 20, 30, 255 });
    Check(PixelIs(opaque, 15, { 10, 20, 30 }), "rlNewImage without alpha");
    rlDestroyImage(opaque);

    RLImage image = rlNewImage(64, 64, true, RLColor{ 1, 2, 3, 4 });
    Check(image.Width == 64 && PixelIs(image, 64 * 64 - 1, { 1, 2, 3, 4 }), "rlNewImage with alpha");

    RLTexture texture = rlLoadTextureFromImage(image);
    Check(texture.Texture != nullptr && texture.Bounds.Width == 64, "rlLoadTextureFromImage");
    rlDestroyTexture(texture);
    rlDestroyImage(image);

    RLImage empty = rlNewImage(0, 10, true, RED);
    RLImage huge = rlNewImage(0xffffffffu, 0xffffffffu, true, RED);
    Check(!empty.Pixels && !huge.Pixels, "rlNewImage refuses impossible sizes");
    Check(!rlLoadTextureFromImage(empty).Texture, "rlLoadTextureFromImage refuses an empty image");
}

static void TestImageLoading()
{
    // Smallest useful files: 2 x 1 pixels, binary grayscale and RGB
    static const unsigned char grayFile[] = { 'P', '5', ' ', '2', ' ', '1', ' ', '2', '5', '5', '\n', 0, 200 };
    static const unsigned char colorFile[] = { 'P', '6', ' ', '2', ' ', '1', ' ', '2', '5', '5', '\n', 1, 2, 3, 40, 50, 60 };
    const std::string name = TestPath(".tmp");
    const char* path = name.c_str();

    RLImage gray = rlLoadImageFromMemory(grayFile, sizeof(grayFile));
    Check(gray.Width == 2 && gray.Height == 1 && PixelIs(gray, 1, { 200 }), "rlLoadImageFromMemory grayscale");
    rlDestroyImage(gray);

    SDL_SaveFile(path, colorFile, sizeof(colorFile));
    RLImage color = rlLoadImageFile(path);
    Check(color.Width == 2 && PixelIs(color, 1, { 40, 50, 60 }), "rlLoadImageFile RGB");
    rlDestroyImage(color);

    RLTexture texture = rlLoadTexture(path);
    Check(texture.Texture && texture.Bounds.Width == 2, "rlLoadTexture");
    rlDestroyTexture(texture);
    SDL_RemovePath(path);

    RLImage missing = rlLoadImageFile("this file does not exist.png");
    Check(!missing.Pixels && missing.Width == 0 && missing.Format == RLPF_NONE, "rlLoadImageFile returns an empty image on failure");
    rlDestroyImage(missing);
    Check(!rlLoadTexture("this file does not exist.png").Texture, "rlLoadTexture returns an empty texture on failure");
    Check(!rlLoadImageFromMemory("junk", 4).Pixels && !rlLoadImageFromMemory(nullptr, 0).Pixels, "rlLoadImageFromMemory rejects bad data");
}

static void TestKeyboard()
{
    Check(rlGetPhysicalKey(RLVK_A) == RLPK_A && rlGetLogicalKey(rlGetPhysicalKey(RLVK_A)) == RLVK_A, "physical and logical key conversion");

    PushKey(SDL_SCANCODE_F5, true);
    rlEndFrame();
    bool down = false;
    Check(rlIsPhysicalKeyPressed(RLPK_F5) && rlIsLogicalKeyPressed(RLVK_F5), "key pressed");
    Check(rlGetKeyDownEventListSize() == 1 && rlGetKeyDownEventListItem(0, &down) == RLPK_F5 && down, "key event list");
    Check(rlGetKeyDownEventListItem(1000, &down) == RLPK_UNKNOWN && !down, "key event list bounds");

    PushKey(SDL_SCANCODE_F5, false);
    rlEndFrame();
    Check(rlIsPhysicalKeyReleased(RLPK_F5) && rlIsLogicalKeyReleased(RLVK_F5), "key released");

    rlEndFrame();
    Check(!rlIsPhysicalKeyReleased(RLPK_F5), "key release lasts one frame");

    PushKey(SDL_SCANCODE_F7, true);
    PushKey(SDL_SCANCODE_F7, false);
    rlEndFrame();
    Check(rlIsPhysicalKeyPressed(RLPK_F7) && rlIsLogicalKeyPressed(RLVK_F7) && rlIsPhysicalKeyReleased(RLPK_F7) && rlIsPhysicalKeyUp(RLPK_F7), "a key tap within one frame is not lost");
    rlEndFrame();
    Check(!rlIsPhysicalKeyPressed(RLPK_F7) && !rlIsPhysicalKeyReleased(RLPK_F7), "a key tap lasts one frame");

    PushKey(SDL_SCANCODE_F8, true);
    rlEndFrame();
    SDL_Event repeat = {};
    repeat.type = SDL_EVENT_KEY_DOWN;
    repeat.key.scancode = SDL_SCANCODE_F8;
    repeat.key.down = true;
    repeat.key.repeat = true;
    SDL_PushEvent(&repeat);
    rlEndFrame();
    Check(!rlIsPhysicalKeyPressed(RLPK_F8) && rlIsPhysicalKeyDown(RLPK_F8), "a key repeat is not a press");
    Check(rlIsPhysicalKeyRepeated(RLPK_F8) && rlIsLogicalKeyRepeated(RLVK_F8), "key repeated");
    rlEndFrame();
    Check(!rlIsPhysicalKeyRepeated(RLPK_F8), "a key repeat lasts one frame");
    PushKey(SDL_SCANCODE_F8, false);
    rlEndFrame();

    for (int i = 0; i < 100; i++)
        PushKey(SDL_SCANCODE_F6, i % 2 == 0);
    rlEndFrame();
    Check(rlGetKeyDownEventListSize() == 64, "key event list does not overflow");

    SDL_SetModState(SDL_KMOD_LCTRL);
    Check(rlIsKeyModifierDown(RLKey_MOD_CTRL) && !rlIsKeyModifierDown(RLKey_MOD_SHIFT) && !rlIsKeyModifierDown(RLKey_MOD_NONE), "any Ctrl key counts as Ctrl");
    SDL_SetModState(SDL_KMOD_NONE);
    Check(rlIsKeyModifierDown(RLKey_MOD_NONE), "no modifiers");
}

struct EventLog
{
    int KeyCount;
    int UserCount;
    bool WasKeyDown;
};

static void OnEvent(const SDL_Event* event, void* userData)
{
    EventLog* log = (EventLog*)userData;

    if (event->type == SDL_EVENT_KEY_DOWN && event->key.scancode == SDL_SCANCODE_F8)
    {
        log->KeyCount++;
        log->WasKeyDown = rlIsPhysicalKeyDown(RLPK_F8);
    }
    else if (event->type == SDL_EVENT_USER && event->user.code == 42)
    {
        log->UserCount++;
    }
}

static void PushUserEvent()
{
    SDL_Event event = {};
    event.type = SDL_EVENT_USER;
    event.user.code = 42;
    SDL_PushEvent(&event);
}

// main sets the callback before it starts the app
static void TestEventCallback(EventLog& log)
{
    log = EventLog{};
    PushKey(SDL_SCANCODE_F8, true);
    PushUserEvent();
    PushUserEvent();
    rlEndFrame();
    Check(log.KeyCount == 1 && log.UserCount == 2, "the event callback set before rlInitApp gets every event once");
    Check(log.WasKeyDown, "reylib handles an event before the event callback");

    rlSetEventCallback(nullptr, nullptr);
    PushKey(SDL_SCANCODE_F8, false);
    PushUserEvent();
    rlEndFrame();
    Check(log.UserCount == 2 && rlIsPhysicalKeyReleased(RLPK_F8), "turning the event callback off");
    rlEndFrame();
}

static void PushMouseButton(Uint8 button, bool down)
{
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = button;
    event.button.down = down;
    SDL_PushEvent(&event);
}

static void PushMouseMotion(float x, float y, float deltaX, float deltaY)
{
    SDL_Event event = {};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.x = x;
    event.motion.y = y;
    event.motion.xrel = deltaX;
    event.motion.yrel = deltaY;
    SDL_PushEvent(&event);
}

static void PushMouseWheel(float x, float y)
{
    SDL_Event event = {};
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.x = x;
    event.wheel.y = y;
    SDL_PushEvent(&event);
}

static void TestMouse()
{
    PushMouseButton(SDL_BUTTON_RIGHT, true);
    rlEndFrame();
    Check(rlIsMouseButtonPressed(RLMB_RIGHT) && rlIsMouseButtonDown(RLMB_RIGHT) && !rlIsMouseButtonDown(RLMB_LEFT), "mouse button pressed");
    rlEndFrame();
    Check(!rlIsMouseButtonPressed(RLMB_RIGHT) && rlIsMouseButtonDown(RLMB_RIGHT), "mouse button held");
    PushMouseButton(SDL_BUTTON_RIGHT, false);
    rlEndFrame();
    Check(rlIsMouseButtonReleased(RLMB_RIGHT) && rlIsMouseButtonUp(RLMB_RIGHT), "mouse button released");

    PushMouseButton(SDL_BUTTON_LEFT, true);
    PushMouseButton(SDL_BUTTON_LEFT, false);
    rlEndFrame();
    Check(rlIsMouseButtonPressed(RLMB_LEFT) && rlIsMouseButtonReleased(RLMB_LEFT) && rlIsMouseButtonUp(RLMB_LEFT), "a click within one frame is not lost");
    rlEndFrame();
    Check(!rlIsMouseButtonPressed(RLMB_LEFT) && !rlIsMouseButtonReleased(RLMB_LEFT), "a click lasts one frame");

    PushMouseButton(255, true);
    rlEndFrame();
    Check(!rlIsMouseButtonDown((RLMouseButton)255) && !rlIsMouseButtonDown((RLMouseButton)-1), "mouse button bounds");

    PushMouseMotion(50, 60, 5, 1);
    PushMouseMotion(55, 62, 5, 2);
    PushMouseWheel(0, 1);
    PushMouseWheel(-1, 0.5f);
    rlEndFrame();
    Check(rlGetMousePosition() == RLPoint2F{ 55, 62 }, "rlGetMousePosition");
    Check(rlGetMouseDelta() == RLVector2F{ 10, 3 }, "rlGetMouseDelta adds up over a frame");
    Check(rlGetMouseWheelMove() == RLVector2F{ -1, 1.5f }, "rlGetMouseWheelMove adds up over a frame");
}

// Uses SDL's dummy driver, which has a clipboard of its own, so that the real one is left alone
static void TestClipboard()
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    Check(SDL_InitSubSystem(SDL_INIT_VIDEO), "dummy video driver");

    Check(SDL_strcmp(rlGetClipboardText(), "") == 0, "an empty clipboard");
    Check(rlSetClipboardText("Gr\xC3\xBC\xC3\x9F" "e") && SDL_strcmp(rlGetClipboardText(), "Gr\xC3\xBC\xC3\x9F" "e") == 0, "clipboard text");
    Check(rlSetClipboardText(nullptr) && SDL_strcmp(rlGetClipboardText(), "") == 0, "clearing the clipboard");

    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

static void PushText(const char* text)
{
    SDL_Event event = {};
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.text = text;
    SDL_PushEvent(&event);
}

static void PushBackspace()
{
    SDL_Event event = {};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.scancode = SDL_SCANCODE_BACKSPACE;
    event.key.key = SDLK_BACKSPACE;
    event.key.down = true;
    SDL_PushEvent(&event);
}

static void TestTextInput()
{
    char text[8] = "";

    Check(!rlIsTextInputActive(), "text input is off at the start");
    PushBackspace();
    rlEndFrame();
    Check(!rlEditText(text, sizeof(text)) && rlGetTextInput()[0] == 0, "no text input while it is off");

    rlStartTextInput();
    Check(rlIsTextInputActive(), "rlStartTextInput");
    rlSetTextInputArea(RLRectangle2F{ 10, 10, 100, 20 }, 5);

    PushText("a\xC3\xA9");
    PushText("\xF0\x9F\x98\x80");
    rlEndFrame();
    Check(SDL_strcmp(rlGetTextInput(), "a\xC3\xA9\xF0\x9F\x98\x80") == 0, "rlGetTextInput adds up over a frame");
    Check(rlEditText(text, sizeof(text)) && SDL_strcmp(text, "a\xC3\xA9\xF0\x9F\x98\x80") == 0, "rlEditText adds typed text");

    PushText("b");
    rlEndFrame();
    Check(!rlEditText(text, sizeof(text)) && SDL_strlen(text) == 7, "rlEditText stops at the end of the buffer");

    PushBackspace();
    PushText("x");
    PushBackspace();
    PushBackspace();
    PushText("y");
    rlEndFrame();
    Check(rlEditText(text, sizeof(text)) && SDL_strcmp(text, "ay") == 0, "rlEditText keeps the order of keys and removes whole characters");

    for (int i = 0; i < 5; i++)
        PushBackspace();
    rlEndFrame();
    Check(rlEditText(text, sizeof(text)) && text[0] == 0, "rlEditText removes everything");
    Check(!rlEditText(text, sizeof(text)) && !rlEditText(nullptr, 8) && !rlEditText(text, 0), "rlEditText with nothing to do");

    rlEndFrame();
    Check(rlGetTextInput()[0] == 0, "text input lasts one frame");

    rlStopTextInput();
    Check(!rlIsTextInputActive(), "rlStopTextInput");
}

static float LastRumble[2] = {};

static bool SDLCALL OnRumble(void*, Uint16 low, Uint16 high)
{
    LastRumble[0] = low / 65535.0f;
    LastRumble[1] = high / 65535.0f;
    return true;
}

// A gamepad that only exists inside SDL
static SDL_JoystickID AttachGamepad(const char* name)
{
    SDL_VirtualJoystickDesc description;
    SDL_INIT_INTERFACE(&description);
    description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    description.naxes = SDL_GAMEPAD_AXIS_COUNT;
    description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    description.name = name;
    description.Rumble = OnRumble;
    return SDL_AttachVirtualJoystick(&description);
}

// There can be real gamepads too
static uint32_t FindGamepad(const char* name)
{
    for (uint32_t i = 0; i < RL_MAX_GAMEPADS; i++)
    {
        if (SDL_strcmp(rlGetGamepadName(i), name) == 0)
            return i;
    }
    return RL_MAX_GAMEPADS;
}

static void TestGamepads()
{
    Check(!SDL_WasInit(SDL_INIT_GAMEPAD) && !SDL_WasInit(SDL_INIT_JOYSTICK) && !rlAreGamepadsReady(), "gamepads and joysticks are off at the start");
    Check(!rlIsGamepadAvailable(0) && !rlIsGamepadButtonDown(0, RLGB_SOUTH) && rlGetGamepadAxis(0, RLGA_LEFT_X) == 0, "gamepad functions do nothing while they are off");

    // The window of this test is hidden, so it never has the focus
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    Check(rlInitGamepads() && rlInitGamepads() && rlAreGamepadsReady(), "rlInitGamepads");

    SDL_JoystickID id = AttachGamepad("reylib test");
    rlEndFrame();
    uint32_t pad = FindGamepad("reylib test");
    Check(pad < RL_MAX_GAMEPADS && rlIsGamepadAvailable(pad) && rlWasGamepadConnected(pad), "connecting a gamepad");
    if (pad >= RL_MAX_GAMEPADS)
        return;

    SDL_Joystick* joystick = SDL_OpenJoystick(id);
    rlEndFrame();
    Check(!rlWasGamepadConnected(pad), "connecting lasts one frame");

    SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true);
    rlEndFrame();
    Check(rlIsGamepadButtonPressed(pad, RLGB_SOUTH) && rlIsGamepadButtonDown(pad, RLGB_SOUTH) && !rlIsGamepadButtonDown(pad, RLGB_EAST), "gamepad button pressed");
    Check(rlGetGamepadButtonPressed(pad) == RLGB_SOUTH, "rlGetGamepadButtonPressed");
    rlEndFrame();
    Check(!rlIsGamepadButtonPressed(pad, RLGB_SOUTH) && rlIsGamepadButtonDown(pad, RLGB_SOUTH) && rlGetGamepadButtonPressed(pad) == RLGB_NONE, "gamepad button held");
    SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, false);
    rlEndFrame();
    Check(rlIsGamepadButtonReleased(pad, RLGB_SOUTH) && rlIsGamepadButtonUp(pad, RLGB_SOUTH), "gamepad button released");

    SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true);
    SDL_UpdateJoysticks();
    SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, false);
    rlEndFrame();
    Check(rlIsGamepadButtonPressed(pad, RLGB_DPAD_RIGHT) && rlIsGamepadButtonReleased(pad, RLGB_DPAD_RIGHT) && rlIsGamepadButtonUp(pad, RLGB_DPAD_RIGHT), "a gamepad tap within one frame is not lost");

    Check(!rlIsGamepadButtonDown(pad, (RLGamepadButton)-1) && !rlIsGamepadButtonDown(pad, RLGB_MAX) && !rlIsGamepadButtonDown(1000, RLGB_SOUTH)
        && rlGetGamepadAxis(pad, RLGA_MAX) == 0 && rlGetGamepadAxis(1000, RLGA_LEFT_X) == 0 && rlGetGamepadName(1000)[0] == 0, "gamepad bounds");
    Check(rlGetGamepadButtonName(pad, RLGB_SOUTH)[0] != 0 && SDL_strcmp(rlGetGamepadButtonName(pad, RLGB_RIGHT_TRIGGER), "Right trigger") == 0
        && SDL_strcmp(rlGetGamepadButtonName(pad, RLGB_MISC6), "Misc 6") == 0 && rlGetGamepadButtonName(pad, RLGB_NONE)[0] == 0, "gamepad button names");

    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX, -32768);
    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHTY, 32767);
    rlEndFrame();
    Check(rlGetGamepadAxis(pad, RLGA_LEFT_X) == -1 && rlGetGamepadAxis(pad, RLGA_RIGHT_Y) == 1 && rlGetGamepadAxis(pad, RLGA_LEFT_Y) == 0, "gamepad axes");
    Check(rlGetGamepadStick(pad, RLGS_LEFT) == RLVector2F{ -1, 0 } && rlGetGamepadStick(pad, RLGS_RIGHT) == RLVector2F{ 0, 1 }, "gamepad sticks");

    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTY, 32767);
    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHTY, 5000);
    rlEndFrame();
    Check(fabsf(rlVector2FLength(rlGetGamepadStick(pad, RLGS_LEFT)) - 1) < 0.001f, "a stick is not faster diagonally");
    Check(rlGetGamepadStick(pad, RLGS_RIGHT) == RLVector2FZeros && rlGetGamepadAxis(pad, RLGA_RIGHT_Y) > 0.1f, "stick dead zone");
    rlSetGamepadDeadZone(0);
    Check(fabsf(rlGetGamepadStick(pad, RLGS_RIGHT).Y - 5000 / 32767.0f) < 0.0001f, "rlSetGamepadDeadZone");
    rlSetGamepadDeadZone(0.2f);

    // Virtual triggers rest at the lowest number
    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767);
    rlEndFrame();
    Check(rlGetGamepadAxis(pad, RLGA_LEFT_TRIGGER) == 1 && rlIsGamepadButtonPressed(pad, RLGB_LEFT_TRIGGER), "trigger pulled");
    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -3000);
    rlEndFrame();
    Check(rlIsGamepadButtonDown(pad, RLGB_LEFT_TRIGGER), "a trigger near the middle does not flicker");
    SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768);
    rlEndFrame();
    Check(rlGetGamepadAxis(pad, RLGA_LEFT_TRIGGER) == 0 && rlIsGamepadButtonReleased(pad, RLGB_LEFT_TRIGGER), "trigger released");

    Check(rlSetGamepadVibration(pad, 0.5f, 5, 0.1f) && fabsf(LastRumble[0] - 0.5f) < 0.001f && LastRumble[1] == 1, "rlSetGamepadVibration");
    Check(!rlSetGamepadVibration(1000, 1, 1, 1), "vibration without a gamepad");

    SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_NORTH, true);
    rlEndFrame();
    SDL_CloseJoystick(joystick);
    SDL_DetachVirtualJoystick(id);
    rlEndFrame();
    Check(!rlIsGamepadAvailable(pad) && rlWasGamepadDisconnected(pad), "disconnecting a gamepad");
    Check(rlIsGamepadButtonReleased(pad, RLGB_NORTH) && rlIsGamepadButtonUp(pad, RLGB_NORTH) && rlGetGamepadAxis(pad, RLGA_LEFT_X) == 0, "disconnecting releases the buttons");

    // One more than there are numbers
    SDL_JoystickID ids[RL_MAX_GAMEPADS + 1] = {};
    char name[] = "reylib 0";
    for (SDL_JoystickID& extra : ids)
    {
        extra = AttachGamepad(name);
        name[7]++;
    }
    rlEndFrame();
    uint32_t available = 0;
    for (uint32_t i = 0; i < RL_MAX_GAMEPADS; i++)
        available += rlIsGamepadAvailable(i);
    Check(available == RL_MAX_GAMEPADS && FindGamepad("reylib 8") == RL_MAX_GAMEPADS, "more gamepads than numbers");

    uint32_t first = FindGamepad("reylib 0");
    uint32_t second = FindGamepad("reylib 1");
    SDL_DetachVirtualJoystick(ids[0]);
    rlEndFrame();
    Check(FindGamepad("reylib 1") == second && rlIsGamepadAvailable(first) && FindGamepad("reylib 0") == RL_MAX_GAMEPADS, "a free number goes to a waiting gamepad");

    for (SDL_JoystickID extra : ids)
        SDL_DetachVirtualJoystick(extra);
    rlEndFrame();

    // Not recognised as a gamepad until there is a mapping for it
    SDL_VirtualJoystickDesc description;
    SDL_INIT_INTERFACE(&description);
    description.type = SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    description.vendor_id = 0x1234;
    description.product_id = 0x5678;
    description.naxes = 2;
    description.nbuttons = 2;
    description.name = "reylib stick";
    id = SDL_AttachVirtualJoystick(&description);
    rlEndFrame();
    bool wasUnknown = FindGamepad("reylib mapped") == RL_MAX_GAMEPADS;

    char guid[33];
    SDL_GUIDToString(SDL_GetJoystickGUIDForID(id), guid, sizeof(guid));
    char mapping[200];
    SDL_snprintf(mapping, sizeof(mapping), "# comment\n%s,reylib mapped,a:b1,leftx:a0,platform:%s,\n", guid, SDL_GetPlatform());
    uint32_t added = rlAddGamepadMappings(mapping);
    rlEndFrame();
    pad = FindGamepad("reylib mapped");
    Check(wasUnknown && added == 1 && pad < RL_MAX_GAMEPADS, "rlAddGamepadMappings");

    joystick = SDL_OpenJoystick(id);
    SDL_SetJoystickVirtualButton(joystick, 1, true);
    rlEndFrame();
    Check(rlIsGamepadButtonPressed(pad, RLGB_SOUTH), "a mapped button");
    SDL_CloseJoystick(joystick);
    SDL_DetachVirtualJoystick(id);
    Check(rlAddGamepadMappings("junk") == 0 && rlAddGamepadMappings(nullptr) == 0, "rlAddGamepadMappings rejects bad data");

    rlShutdownGamepads();
    Check(!rlAreGamepadsReady() && !SDL_WasInit(SDL_INIT_GAMEPAD) && rlInitGamepads(), "restarting gamepads");
    // rlShutdown has to shut them down
}

static bool Near(const RLVector2F& a, const RLVector2F& b)
{
    return rlVector2FDistance(a, b) < 0.001f;
}

static void TestCamera()
{
    RLCamera2D camera{ { 100, 50 }, { 160, 100 }, 90, 2 };
    Check(Near(rlGetWorldToScreen2D(camera.Target, camera), camera.Offset), "the camera target appears at its offset");
    Check(Near(rlGetWorldToScreen2D(RLPoint2F{ 110, 50 }, camera), RLPoint2F{ 160, 120 }), "the camera turns clockwise and zooms");

    RLPoint2F point{ -37, 412 };
    camera.Rotation = 33;
    Check(Near(rlGetScreenToWorld2D(rlGetWorldToScreen2D(point, camera), camera), point), "rlGetScreenToWorld2D undoes rlGetWorldToScreen2D");
    Check(Near(rlVector2FTransform(point, rlGetCameraMatrix2D(camera)), rlGetWorldToScreen2D(point, camera)), "rlGetCameraMatrix2D");
    Check(rlGetWorldToScreen2D(point, RLCamera2DIdentity) == point, "RLCamera2DIdentity changes nothing");

    camera.Zoom = 0;
    Check(rlGetScreenToWorld2D(point, camera) == camera.Target, "rlGetScreenToWorld2D with a zoom of 0");
}

static void TestCollision()
{
    RLRectangle2F tile{ 0, 0, 10, 10 };
    Check(rlCheckCollisionRectangles(tile, RLRectangle2F{ 9, 9, 10, 10 }) && rlCheckCollisionRectangles(tile, RLRectangle2F{ 2, 2, 1, 1 }), "rlCheckCollisionRectangles");
    Check(!rlCheckCollisionRectangles(tile, RLRectangle2F{ 10, 0, 10, 10 }), "tiles next to each other do not collide");
    Check(rlGetCollisionRectangle(tile, RLRectangle2F{ 6, 7, 10, 10 }) == RLRectangle2F{ 6, 7, 4, 3 }
        && rlGetCollisionRectangle(tile, RLRectangle2F{ 20, 0, 5, 5 }) == RLRectangle2F{ 0, 0, 0, 0 }, "rlGetCollisionRectangle");

    Check(rlCheckCollisionCircles({ 0, 0 }, 5, { 8, 0 }, 4) && !rlCheckCollisionCircles({ 0, 0 }, 5, { 9, 0 }, 4), "rlCheckCollisionCircles");
    Check(rlCheckCollisionCircleRectangle({ 13, 5 }, 4, tile) && rlCheckCollisionCircleRectangle({ 5, 5 }, 1, tile)
        && !rlCheckCollisionCircleRectangle({ 13, 13 }, 4, tile), "rlCheckCollisionCircleRectangle, also at the corners");
    Check(rlCheckCollisionCircleLine({ 5, 3 }, 4, { 0, 0 }, { 10, 0 }) && !rlCheckCollisionCircleLine({ 15, 0 }, 4, { 0, 0 }, { 10, 0 }), "rlCheckCollisionCircleLine");

    Check(rlCheckCollisionPointRectangle({ 0, 0 }, tile) && !rlCheckCollisionPointRectangle({ 10, 5 }, tile), "rlCheckCollisionPointRectangle");
    Check(rlCheckCollisionPointCircle({ 3, 3 }, { 0, 0 }, 5) && !rlCheckCollisionPointCircle({ 4, 4 }, { 0, 0 }, 5), "rlCheckCollisionPointCircle");
    Check(rlCheckCollisionPointTriangle({ 2, 2 }, { 0, 0 }, { 10, 0 }, { 0, 10 }) && rlCheckCollisionPointTriangle({ 2, 2 }, { 0, 0 }, { 0, 10 }, { 10, 0 })
        && !rlCheckCollisionPointTriangle({ 6, 6 }, { 0, 0 }, { 10, 0 }, { 0, 10 }), "rlCheckCollisionPointTriangle, in both directions");
    Check(rlCheckCollisionPointLine({ 5, 2 }, { 0, 0 }, { 10, 0 }, 2) && !rlCheckCollisionPointLine({ 13, 0 }, { 0, 0 }, { 10, 0 }, 2), "rlCheckCollisionPointLine");

    const RLPoint2F arrow[] = { { 0, 0 }, { 10, 5 }, { 0, 10 }, { 4, 5 } };
    Check(rlCheckCollisionPointPolygon({ 6, 5 }, arrow, 4) && !rlCheckCollisionPointPolygon({ 2, 5 }, arrow, 4) && !rlCheckCollisionPointPolygon({ 2, 5 }, nullptr, 4), "rlCheckCollisionPointPolygon with a dent");
}

static void TestLineCollision()
{
    RLPoint2F point{};
    Check(rlCheckCollisionLines({ 0, 0 }, { 10, 10 }, { 0, 10 }, { 10, 0 }, &point) && Near(point, { 5, 5 }), "crossing lines");
    Check(!rlCheckCollisionLines({ 0, 0 }, { 4, 4 }, { 0, 10 }, { 10, 0 }, nullptr), "lines that end before they cross");
    Check(rlCheckCollisionLines({ 0, 0 }, { 10, 0 }, { 10, 0 }, { 10, 5 }, &point) && Near(point, { 10, 0 }), "lines that touch at their ends");
    Check(!rlCheckCollisionLines({ 0, 0 }, { 10, 0 }, { 0, 1 }, { 10, 1 }, nullptr), "parallel lines");
    Check(rlCheckCollisionLines({ 0, 0 }, { 10, 0 }, { 20, 0 }, { 6, 0 }, &point) && Near(point, { 6, 0 })
        && !rlCheckCollisionLines({ 0, 0 }, { 10, 0 }, { 20, 0 }, { 11, 0 }, nullptr), "lines on top of each other");
    Check(rlCheckCollisionLines({ 3, 3 }, { 3, 3 }, { 0, 0 }, { 10, 10 }, &point) && Near(point, { 3, 3 })
        && !rlCheckCollisionLines({ 3, 4 }, { 3, 4 }, { 0, 0 }, { 10, 10 }, nullptr)
        && !rlCheckCollisionLines({ 1, 1 }, { 1, 1 }, { 2, 2 }, { 2, 2 }, nullptr), "lines without a length");
}

static void TestSplinePoints()
{
    RLPoint2F a{ 0, 0 }, b{ 10, 0 }, c{ 20, 10 }, d{ 30, 10 };
    Check(Near(rlGetSplinePointCatmullRom(a, b, c, d, 0), b) && Near(rlGetSplinePointCatmullRom(a, b, c, d, 1), c), "Catmull-Rom splines go through their points");
    Check(Near(rlGetSplinePointBasis(a, b, c, d, 1), rlGetSplinePointBasis(b, c, d, a, 0)), "basis splines connect");
    Check(Near(rlGetSplinePointBezierQuadratic(a, b, c, 0.5f), { 10, 2.5f }), "rlGetSplinePointBezierQuadratic");
    Check(Near(rlGetSplinePointBezierCubic(a, b, c, d, 0), a) && Near(rlGetSplinePointBezierCubic(a, b, c, d, 1), d)
        && Near(rlGetSplinePointBezierCubic(a, b, c, d, 0.5f), { 15, 5 }), "rlGetSplinePointBezierCubic");
}

static bool DecodesTo(const char* text, std::initializer_list<uint32_t> codepoints)
{
    for (uint32_t codepoint : codepoints)
    {
        if (rlGetNextCodepoint(&text) != codepoint)
            return false;
    }
    return rlGetNextCodepoint(&text) == 0;
}

static void TestUTF8()
{
    Check(DecodesTo("A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80", { 'A', 0xE9, 0x20AC, 0x1F600 }), "UTF-8 with 1 to 4 bytes");
    Check(DecodesTo("a\x80" "b", { 'a', 0xFFFD, 'b' }) && DecodesTo("\xFF", { 0xFFFD }), "UTF-8 bytes that can not begin a character");
    Check(DecodesTo("\xE2\x82", { 0xFFFD }) && DecodesTo("\xF0", { 0xFFFD }) && DecodesTo("\xE2" "A", { 0xFFFD, 'A' }), "UTF-8 that is cut off");
    Check(DecodesTo("\xC0\x80", { 0xFFFD }) && DecodesTo("\xED\xA0\x80", { 0xFFFD }) && DecodesTo("\xF4\x90\x80\x80", { 0xFFFD }), "UTF-8 for numbers that are not allowed");
    Check(rlGetCodepointCount("h\xC3\xA9llo") == 5 && rlGetCodepointCount("") == 0 && rlGetCodepointCount(nullptr) == 0, "rlGetCodepointCount");

    bool same = true;
    for (uint32_t codepoint = 1; codepoint <= 0x10FFFF; codepoint += codepoint < 0x3000 ? 1 : 97)
    {
        if (codepoint >= 0xD800 && codepoint <= 0xDFFF)
            continue;

        char buffer[5];
        const char* text = buffer;
        uint32_t size = rlCodepointToUTF8(codepoint, buffer);
        same = same && rlGetNextCodepoint(&text) == codepoint && text == buffer + size && *text == 0;
    }
    Check(same, "rlCodepointToUTF8 and back");
}

static void TestText()
{
    const RLFont* font = rlGetDefaultFont();
    Check(font && font->Texture.Texture && font->GlyphCount == 95, "rlGetDefaultFont");
    if (!font)
        return;

    Check(rlGetGlyph(font, 'g')->Codepoint == 'g' && rlGetGlyph(font, 0x4E00)->Codepoint == '?', "rlGetGlyph, also for missing characters");

    RLVector2F size = rlMeasureText(nullptr, "00", 10);
    Check(size == RLVector2F{ 12, 12 } && rlMeasureText(nullptr, "00", 20) == RLVector2F{ 24, 24 }, "rlMeasureText scales with the size");
    Check(rlMeasureText(nullptr, "0\n000\n00", 10) == RLVector2F{ 18, 36 }, "rlMeasureText with several lines");
    Check(rlMeasureText(nullptr, "", 10) == RLVector2F{ 0, 12 } && rlMeasureText(nullptr, nullptr, 10) == RLVector2F{ 0, 0 }, "rlMeasureText without text");

    // A made up font shares the glyphs, but changes how they are placed
    RLKerning kernings[] = { { '0', '1', -2 }, { '1', '0', -3 } };
    RLFont custom = *font;
    custom.Kernings = kernings;
    custom.KerningCount = 2;
    Check(rlMeasureText(custom, "0101", 10).X == rlMeasureText(font, "0101", 10).X - 7, "kerning");
    custom.KerningCount = 0;
    custom.LetterSpacing = 5;
    Check(rlMeasureText(custom, "000", 10).X == 28, "letter spacing goes between characters");

    RLFont empty = {};
    rlDrawText(empty, "text", { 0, 0 }, 10, RED);
    rlDrawText(nullptr, nullptr, { 0, 0 }, 10, RED);
    rlDrawTextRotated(nullptr, "text", { 0, 0 }, -5, 45, { 0, 0 }, RED);
    Check(rlMeasureText(empty, "text", 10) == RLVector2F{ 0, 0 }, "an empty font draws nothing");
    rlDestroyFont(&empty);
    rlDestroyFont(const_cast<RLFont*>(font));
    Check(font->GlyphCount == 95, "the built-in font can not be destroyed");
}

static void TestFontLoading()
{
    unsigned char junk[4096] = {};
    Check(!rlLoadFont("this file does not exist.ttf", 20).Texture.Texture && !rlLoadFont(nullptr, 20).Texture.Texture, "rlLoadFont returns an empty font on failure");
    Check(!rlLoadFontFromMemory(junk, sizeof(junk), 20, nullptr, 0).Texture.Texture && !rlLoadFontFromMemory(nullptr, 0, 20, nullptr, 0).Texture.Texture, "rlLoadFontFromMemory rejects data that is not a font");

#if defined(_WIN32)
    // A path that is not in the character set of the system, with a font that every Windows has
    const std::string name = TestPath("\xC3\xA9\xE4\xBD\xA0\xF0\x9F\x98\x80.ttf");
    const char* path = name.c_str();
    SDL_CopyFile("C:/Windows/Fonts/arial.ttf", path);
    RLFont font = rlLoadFont(path, 20);
    Check(font.Texture.Texture && font.GlyphCount > 0, "a font path with letters of many languages");
    rlDestroyFont(font);
    SDL_RemovePath(path);
#endif

    // Claims to have a table that is far outside of the data
    const unsigned char broken[28] = { 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 'c', 'm', 'a', 'p', 0, 0, 0, 0, 0x7f, 0, 0, 0, 0, 0, 1, 0 };
    Check(!rlLoadFontFromMemory(broken, sizeof(broken), 20, nullptr, 0).Texture.Texture, "rlLoadFontFromMemory rejects a font that is cut off");
}

static void TestRenderTargets()
{
    RLRenderTarget target = rlCreateRenderTarget(64, 32);
    Check(target.Target && target.Texture.Texture && target.Texture.Bounds.Width == 64 && target.Texture.Bounds.Height == 32, "rlCreateRenderTarget");

    RLRenderTarget empty = rlCreateRenderTarget(0, 32);
    Check(!empty.Target && !empty.Texture.Texture && !rlCreateRenderTarget(1000000, 32).Target, "rlCreateRenderTarget returns an empty target on failure");

    for (uint32_t wanted : { 0u, 1u, 2u, 3u, 4u, 8u, 1000u })
    {
        RLRenderTarget multisampled = rlCreateRenderTargetMultisampled(16, 16, wanted);
        uint32_t samples = multisampled.SampleCount;
        bool isPowerOfTwo = samples != 0 && (samples & (samples - 1)) == 0;
        Check(multisampled.Target && isPowerOfTwo && samples <= (wanted > 1 ? wanted : 1) && samples <= 8, "rlCreateRenderTargetMultisampled");
        rlDestroyRenderTarget(multisampled);
    }
    Check(!rlCreateRenderTargetMultisampled(0, 16, 4).Target && rlCreateRenderTargetMultisampled(0, 16, 4).SampleCount == 0, "rlCreateRenderTargetMultisampled returns an empty target on failure");

    // Only has to survive, what it draws is checked with a GPU readback elsewhere
    for (int frame = 0; frame < 3; frame++)
    {
        rlBeginFrame();
        rlBeginRenderTarget(target);
        rlClearBackground(BLANK);
        rlBeginBlendMode(RLBM_ADD);
        rlBeginScissor({ 4, 4, 20, 20 });
        rlDrawRectangle({ 0, 0, 64, 32 }, RED);
        rlDrawTexture(target.Texture, { 0, 0, 10, 10 }, WHITE);
        rlEndScissor();
        rlEndBlendMode();
        rlEndRenderTarget();

        rlClearBackground(BLACK);
        rlDrawTexture(target.Texture, { 0, 0, 64, 32 }, WHITE);
        rlBeginRenderTarget(empty);
        rlEndRenderTarget();
        rlEndFrame();
    }

    // Left active on purpose
    rlBeginFrame();
    rlBeginRenderTarget(target);
    rlDestroyRenderTarget(target);
    rlDrawRectangle({ 0, 0, 64, 32 }, RED);
    rlEndFrame();
    rlDestroyRenderTarget(empty);
    Check(rlCreateRenderTarget(8, 8).Target != nullptr, "drawing works after a target is destroyed while it is active");
}

static uint32_t ReadOnes(void* userData, float* samples, uint32_t frameCount)
{
    for (uint32_t i = 0; i < frameCount; i++)
        samples[i] = 1;

    *(uint32_t*)userData += frameCount;
    return frameCount;
}

static void TestAudio()
{
    Check(!rlIsAudioReady(), "audio is off by default");

    RLWave wave = rlNewWave(4800, 48000, 2);
    Check(wave.Samples && wave.FrameCount == 4800 && wave.Samples[9599] == 0, "rlNewWave");
    Check(!rlNewWave(0, 48000, 2).Samples && !rlNewWave(10, 48000, 5).Samples && !rlNewWave(10, 1, 1).Samples, "rlNewWave returns an empty wave on failure");

    RLSound sound = rlLoadSoundFromWave(wave);
    Check(sound.Sound && sound.Length > 0.099f && sound.Length < 0.101f, "rlLoadSoundFromWave");
    Check(rlPlaySound(sound) == 0, "sounds are silent without audio");

    // Does not make a noise and does not need a device
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    Check(rlInitAudio() && rlIsAudioReady(), "rlInitAudio");

    RLVoice first = rlPlaySoundWithOptions(sound, 0.5f, 1, -1, true);
    RLVoice second = rlPlaySoundWithOptions(sound, 0.5f, 1, 1, true);
    Check(first && second && first != second && rlIsVoicePlaying(first) && rlIsVoicePlaying(second), "a sound can overlap itself");

    rlStopVoice(first);
    rlPauseVoice(second);
    Check(!rlIsVoicePlaying(first) && !rlIsSoundPlaying(sound), "rlStopVoice and rlPauseVoice");
    rlResumeVoice(second);
    Check(rlIsVoicePlaying(second), "rlResumeVoice");
    rlDestroySound(sound);
    Check(!rlIsVoicePlaying(second), "destroying a sound stops it");

    uint32_t framesRead = 0;
    RLAudioSource source = {};
    source.UserData = &framesRead;
    source.SampleRate = 48000;
    source.Channels = 1;
    source.Read = ReadOnes;

    RLMusic music = rlLoadMusicFromSource(source);
    rlPlayMusic(music);
    Check(music.Music && rlIsMusicPlaying(music), "rlPlayMusic");
    for (int i = 0; i < 200 && rlGetMusicTime(music) == 0; i++)
        SDL_Delay(5);
    Check(rlGetMusicTime(music) > 0, "music plays without an update");
    rlStopMusic(music);
    Check(framesRead > 0 && !rlIsMusicPlaying(music), "rlStopMusic");

    rlShutdownAudio();
    rlDestroyMusic(music);
    rlDestroyWave(wave);

    unsigned char junk[4096] = {};
    Check(!rlLoadWave("this file does not exist.wav").Samples && !rlLoadSound(nullptr).Sound && !rlLoadMusic("this file does not exist.ogg").Music, "audio files that are missing");
    Check(!rlLoadWaveFromMemory(junk, sizeof(junk)).Samples && !rlLoadMusicFromMemory(junk, sizeof(junk)).Music, "audio files that are damaged");

    // Two 8 bit frames
    static const unsigned char file[] = { 'R', 'I', 'F', 'F', 38, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x40, 0x1f, 0, 0, 0x40, 0x1f, 0, 0, 1, 0, 8, 0, 'd', 'a', 't', 'a', 2, 0, 0, 0, 0, 255 };
    RLWave loaded = rlLoadWaveFromMemory(file, sizeof(file));
    const std::string name = TestPath("\xC3\xA9\xE4\xBD\xA0\xF0\x9F\x98\x80.wav");
    const char* path = name.c_str();
    SDL_SaveFile(path, file, sizeof(file));
    RLWave fromFile = rlLoadWave(path);
    RLSound effect = rlLoadSound(path);
    RLMusic song = rlLoadMusic(path);
    Check(fromFile.FrameCount == 2 && effect.Sound && song.Music, "audio paths with letters of many languages");
    rlDestroyWave(fromFile);
    rlDestroySound(effect);
    rlDestroyMusic(song);
    SDL_RemovePath(path);

    Check(loaded.FrameCount == 2 && loaded.SampleRate == 8000 && loaded.Channels == 1 && loaded.Samples[0] == -1 && loaded.Samples[1] > 0.99f, "rlLoadWaveFromMemory");
    rlDestroyWave(loaded);
}

// The window stays hidden, so this leaves out what can only be done to one that is shown
static void TestWindow()
{
    SDL_Window* window = (SDL_Window*)rlGetWindowHandle();
    Check(rlIsWindowReady() && window, "rlGetWindowHandle");

    uint32_t flags = rlGetWindowFlags();
    Check((flags & RLWF_RESIZABLE) && (flags & RLWF_HIDDEN) && !(flags & (RLWF_FULLSCREEN | RLWF_UNDECORATED | RLWF_TOPMOST)), "rlGetWindowFlags");
    Check(rlIsWindowHidden() && !rlIsWindowFullscreen() && !rlIsWindowMinimized() && !rlIsWindowMaximized() && !rlIsWindowFocused(), "window state");

    rlSetWindowTitle("Gr\xC3\xBC\xC3\x9F" "e");
    Check(SDL_strcmp(SDL_GetWindowTitle(window), "Gr\xC3\xBC\xC3\x9F" "e") == 0, "rlSetWindowTitle");
    rlSetWindowTitle(nullptr);
    Check(SDL_strcmp(SDL_GetWindowTitle(window), "") == 0, "an empty title");

    rlEndFrame();
    rlSetWindowSize(RLVector2F{ 400, 300 });
    Check(rlGetWindowSize() == RLVector2F{ 400, 300 }, "rlSetWindowSize works right away");
    rlEndFrame();
    Check(rlWasWindowResized() && rlGetWindowSize() == RLVector2F{ 400, 300 }, "rlSetWindowSize counts as a resize");
    rlEndFrame();
    Check(!rlWasWindowResized(), "a resize lasts one frame");
    rlSetWindowSize(RLVector2F{ 0, -5 });
    Check(rlGetWindowSize() == RLVector2F{ 400, 300 }, "rlSetWindowSize refuses impossible sizes");
    Check(rlGetWindowPixelSize().X >= 400 && rlGetWindowScale() > 0, "rlGetWindowPixelSize and rlGetWindowScale");

    rlSetWindowSizeLimits(RLVector2F{ 500, 350 }, RLVector2F{ 600, 450 });
    Check(rlGetWindowSize() == RLVector2F{ 500, 350 }, "the smallest window size");
    rlSetWindowSize(RLVector2F{ 700, 700 });
    Check(rlGetWindowSize() == RLVector2F{ 600, 450 }, "the largest window size");
    rlSetWindowSizeLimits(RLVector2F{ 650, 500 }, RLVector2FZeros);
    Check(rlGetWindowSize() == RLVector2F{ 650, 500 }, "changing the limits to larger ones");
    rlSetWindowSizeLimits(RLVector2FZeros, RLVector2FZeros);
    rlSetWindowSize(RLVector2F{ 320, 200 });
    Check(rlGetWindowSize() == RLVector2F{ 320, 200 }, "no window size limits");

    RLPoint2F position = rlGetWindowPosition();
    position.X += 20;
    position.Y += 10;
    rlSetWindowPosition(position);
    Check(rlGetWindowPosition() == position, "rlSetWindowPosition");
    rlEndFrame();
    // X11 only moves a hidden window when it is shown, so the event for it comes later
    if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "x11") != 0)
        Check(rlWasWindowMoved(), "rlSetWindowPosition counts as a move");

    rlSetWindowOpacity(0.5f);
    Check(fabsf(SDL_GetWindowOpacity(window) - 0.5f) < 0.01f, "rlSetWindowOpacity");
    rlSetWindowOpacity(7);
    Check(SDL_GetWindowOpacity(window) == 1, "rlSetWindowOpacity limits");

    rlSetWindowFlags(RLWF_UNDECORATED | RLWF_TOPMOST, true);
    flags = rlGetWindowFlags();
    Check((flags & RLWF_UNDECORATED) && (flags & RLWF_TOPMOST) && (flags & RLWF_RESIZABLE), "turning window flags on");
    rlSetWindowFlags(RLWF_UNDECORATED | RLWF_TOPMOST | RLWF_RESIZABLE, false);
    flags = rlGetWindowFlags();
    Check(!(flags & (RLWF_UNDECORATED | RLWF_TOPMOST | RLWF_RESIZABLE)) && (flags & RLWF_HIDDEN), "turning window flags off");
    rlSetWindowFlags(RLWF_RESIZABLE, true);

    flags = rlGetWindowFlags();
    rlSetWindowFlags(RLWF_HIGHDPI | RLWF_NO_ANTIALIASING, !(flags & RLWF_NO_ANTIALIASING));
    Check(rlGetWindowFlags() == flags, "flags that can only be chosen at the start");

    // Not every system can turn vsync off, but on always works
    rlSetWindowFlags(RLWF_NO_VSYNC, false);
    Check(!(rlGetWindowFlags() & RLWF_NO_VSYNC), "turning vsync on");
    rlEndFrame();
    rlSetWindowFlags(RLWF_NO_VSYNC, true);
    Check((rlGetWindowFlags() & RLWF_NO_VSYNC) == (flags & RLWF_NO_VSYNC), "turning vsync off");
    rlEndFrame();

    RLImage icons[2] = { rlNewImage(16, 16, false, RED), rlNewImage(32, 32, true, BLUE) };
    unsigned char grayPixels[] = { 0, 100, 200, 255 };
    RLImage gray = { grayPixels, 2, 2, RLPF_GRAY8 };
    RLImage empty = {};
    Check(rlSetWindowIcon(icons[0]) && rlSetWindowIcon(gray) && rlSetWindowIcons(icons, 2), "window icons");
    Check(!rlSetWindowIcon(empty) && !rlSetWindowIcons(icons, 0) && !rlSetWindowIcons(nullptr, 1), "window icons refuse empty images");
    rlDestroyImage(icons[0]);
    rlDestroyImage(icons[1]);

    // An event is waiting already, so this returns
    rlSetEventWaiting(true);
    PushKey(SDL_SCANCODE_F9, true);
    rlEndFrame();
    Check(rlIsPhysicalKeyPressed(RLPK_F9), "rlSetEventWaiting still gets the event");
    rlSetEventWaiting(false);
}

static void TestMonitors()
{
    uint32_t count = rlGetMonitorCount();
    Check(count > 0, "rlGetMonitorCount");

    bool areComplete = true;
    for (uint32_t i = 0; i < count; i++)
    {
        RLMonitor monitor = rlGetMonitor(i);
        printf("     monitor %u: %s, %.0f x %.0f at %.0f, %.0f, %.0f x %.0f pixels, %.2f Hz, scale %.2f\n", i, monitor.Name,
            monitor.Bounds.Width, monitor.Bounds.Height, monitor.Bounds.X, monitor.Bounds.Y, monitor.PixelSize.X, monitor.PixelSize.Y, monitor.RefreshRate, monitor.Scale);
        areComplete = areComplete && monitor.Name && monitor.Bounds.Width > 0 && monitor.PixelSize.X >= monitor.Bounds.Width && monitor.Scale > 0
            && monitor.UsableArea.Width > 0 && monitor.UsableArea.Height <= monitor.Bounds.Height;

        rlSetWindowMonitor(i);
        RLPoint2F center = rlGetWindowPosition() + rlGetWindowSize() * 0.5f;
        RLPoint2F expected = { monitor.UsableArea.X + monitor.UsableArea.Width / 2, monitor.UsableArea.Y + monitor.UsableArea.Height / 2 };
        areComplete = areComplete && rlGetWindowMonitor() == i && rlVector2FDistance(center, expected) < 100;
    }
    Check(areComplete, "monitors, and centering the window on them");
    SDL_Rect primary = {};
    SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &primary);
    Check(rlGetMonitor(0).Bounds == RLRectangle2F{ (float)primary.x, (float)primary.y, (float)primary.w, (float)primary.h }, "monitor 0 is the main one");

    RLMonitor missing = rlGetMonitor(1000);
    Check(missing.Name && missing.Name[0] == 0 && missing.Bounds.Width == 0, "a monitor that does not exist");
    uint32_t before = rlGetWindowMonitor();
    rlSetWindowMonitor(1000);
    Check(rlGetWindowMonitor() == before, "rlSetWindowMonitor bounds");
    rlSetWindowMonitor(0);
}

static void TestColors()
{
    Check(rlColorFromInt(0x01020304) == RLColor{ 1, 2, 3, 4 } && rlColorToInt(rlColorFromInt(0xfedcba98)) == 0xfedcba98, "rlColorFromInt");

    bool isExact = true;
    int largestError = 0;
    for (int i = 0; i < 256 * 256; i++)
    {
        RLColor color = { (unsigned char)i, (unsigned char)(i >> 8), (unsigned char)(i * 7), 255 };
        isExact = isExact && rlColorFromVector(rlColorToVector(color)) == color;

        RLVector3F hsv = rlColorToHSV(color);
        RLColor back = rlColorFromHSV(hsv.X, hsv.Y, hsv.Z);
        int error = SDL_max(SDL_abs(back.R - color.R), SDL_max(SDL_abs(back.G - color.G), SDL_abs(back.B - color.B)));
        largestError = SDL_max(largestError, error);
    }
    Check(isExact, "rlColorToVector and back");
    Check(largestError == 0, "rlColorToHSV and back");

    RLVector3F orange = rlColorToHSV(RLColor{ 255, 128, 0, 255 });
    Check(fabsf(orange.X - 30) < 0.2f && orange.Y == 1 && orange.Z == 1, "rlColorToHSV");
    Check(rlColorFromHSV(240, 1, 1) == RLColor{ 0, 0, 255, 255 } && rlColorFromHSV(-120, 1, 1) == RLColor{ 0, 0, 255, 255 } && rlColorFromHSV(600, 1, 1) == RLColor{ 0, 0, 255, 255 }, "the hue goes around");

    RLColor color = { 100, 200, 50, 80 };
    Check(rlColorAlpha(color, 0.5f) == RLColor{ 100, 200, 50, 128 } && rlColorAlpha(color, 9).A == 255, "rlColorAlpha");
    Check(rlColorTint(color, WHITE) == color && rlColorTint(color, RLColor{ 0, 128, 255, 255 }) == RLColor{ 0, 100, 50, 80 }, "rlColorTint");
    Check(rlColorBrightness(color, 0) == color && rlColorBrightness(color, 1) == RLColor{ 255, 255, 255, 80 } && rlColorBrightness(color, -0.5f) == RLColor{ 50, 100, 25, 80 }, "rlColorBrightness");
    Check(rlColorContrast(color, 0) == color && rlColorContrast(color, -1) == RLColor{ 128, 128, 128, 80 } && rlColorContrast(color, 1) == RLColor{ 18, 255, 0, 80 }, "rlColorContrast");
    Check(rlColorLerp(BLACK, WHITE, 0.5f) == RLColor{ 128, 128, 128, 255 } && rlColorLerp(RED, BLUE, 0) == RED && rlColorLerp(RED, BLUE, 2) == BLUE, "rlColorLerp");
    Check(rlColorAlphaBlend(BLUE, RED) == RED && rlColorAlphaBlend(BLUE, BLANK) == BLUE && rlColorAlphaBlend(BLANK, color) == color && rlColorAlphaBlend(BLANK, BLANK) == BLANK
        && rlColorAlphaBlend(BLACK, RLColor{ 255, 255, 255, 51 }) == RLColor{ 51, 51, 51, 255 }, "rlColorAlphaBlend");

    RLImage image = rlNewImage(3, 2, true, BLANK);
    rlSetImagePixel(image, 2, 1, color);
    rlSetImagePixel(image, 3, 0, RED);
    rlSetImagePixel(image, 0, 2, RED);
    Check(rlGetImagePixel(image, 2, 1) == color && rlGetImagePixel(image, 0, 1) == BLANK && rlGetImagePixel(image, 3, 0) == BLANK && rlGetImagePixel(image, 0, 2) == BLANK, "image pixels");
    rlDestroyImage(image);

    unsigned char pixels[2] = {};
    RLImage gray = { pixels, 1, 1, RLPF_GRAY_ALPHA8 };
    rlSetImagePixel(gray, 0, 0, RLColor{ 255, 0, 0, 9 });
    Check(rlGetImagePixel(gray, 0, 0) == RLColor{ 76, 76, 76, 9 }, "gray image pixels");
}

static bool IsNear(const RLColor& a, const RLColor& b, int tolerance = 2)
{
    return SDL_abs(a.R - b.R) <= tolerance && SDL_abs(a.G - b.G) <= tolerance && SDL_abs(a.B - b.B) <= tolerance && SDL_abs(a.A - b.A) <= tolerance;
}

// The color at a place in the window, which is not a pixel on every screen
static RLColor At(const RLImage& screenshot, float x, float y)
{
    float scale = screenshot.Width / rlGetWindowSize().X;
    return rlGetImagePixel(screenshot, (uint32_t)(x * scale), (uint32_t)(y * scale));
}

static void TestScreenshot()
{
    rlClearBackground(BLUE);
    rlDrawRectangle(RLRectangle2F{ 10, 20, 30, 40 }, RED);
    RLImage first = rlTakeScreenshot();
    Check(first.Pixels && first.Format == RLPF_RGB8 && first.Width == (uint32_t)rlGetWindowPixelSize().X && first.Height == (uint32_t)rlGetWindowPixelSize().Y, "rlTakeScreenshot");
    Check(At(first, 11, 21) == RED && At(first, 38, 58) == RED && At(first, 8, 21) == BLUE && At(first, 41, 30) == BLUE && At(first, 319, 199) == BLUE, "a screenshot has what was drawn");

    // What comes later must land on top of the same picture
    rlDrawRectangle(RLRectangle2F{ 100, 100, 10, 10 }, RLColor{ 255, 255, 255, 128 });
    RLImage second = rlTakeScreenshot();
    Check(At(second, 11, 21) == RED && At(second, 8, 21) == BLUE && IsNear(At(second, 105, 105), rlColorLerp(BLUE, WHITE, 128 / 255.0f)), "drawing goes on after a screenshot");
    RLImage third = rlTakeScreenshot();
    Check(second.Pixels && third.Pixels && SDL_memcmp(second.Pixels, third.Pixels, (size_t)third.Width * third.Height * 3) == 0, "a screenshot does not change the frame");
    rlEndFrame();
    rlDestroyImage(first);
    rlDestroyImage(second);
    rlDestroyImage(third);

    // The background color stays for the next frame, and what was drawn does not
    RLImage empty = rlTakeScreenshot();
    Check(At(empty, 11, 21) == BLUE, "a screenshot of an empty frame");
    rlDestroyImage(empty);

    // Taken while drawing to a target with a camera and a scissor, which have to go on
    RLRenderTarget target = rlCreateRenderTarget(40, 40);
    rlBeginRenderTarget(target);
    rlClearBackground(BLANK);
    rlBeginScissor(RLRectangle2F{ 0, 0, 20, 40 });
    rlDrawRectangle(RLRectangle2F{ 0, 0, 40, 10 }, RLColor{ 200, 100, 50, 128 });
    rlDestroyImage(rlTakeScreenshot());
    rlDrawRectangle(RLRectangle2F{ 0, 20, 40, 10 }, GREEN);
    rlEndRenderTarget();
    RLImage inside = rlLoadImageFromTexture(target.Texture);
    Check(inside.Width == 40 && inside.Format == RLPF_RGBA8 && IsNear(rlGetImagePixel(inside, 5, 5), RLColor{ 200, 100, 50, 128 }) && rlGetImagePixel(inside, 5, 25) == GREEN
        && rlGetImagePixel(inside, 30, 25) == BLANK && rlGetImagePixel(inside, 5, 15) == BLANK, "rlLoadImageFromTexture of a render target");
    Check(!rlUpdateTexture(target.Texture, inside), "a render target can not be updated");
    rlDestroyImage(inside);
    rlDestroyRenderTarget(target);
    rlEndFrame();
}

// Four pixels: red and green above blue and white
static RLImage CreateFourColors()
{
    RLImage image = rlNewImage(2, 2, true, RED);
    rlSetImagePixel(image, 1, 0, GREEN);
    rlSetImagePixel(image, 0, 1, BLUE);
    rlSetImagePixel(image, 1, 1, WHITE);
    return image;
}

static void TestTextureOptions()
{
    RLImage image = CreateFourColors();
    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    Check(texture.MipmapCount == 1 && texture.Wrap == RLTW_CLAMP, "texture options at the start");

    RLImage back = rlLoadImageFromTexture(texture);
    Check(back.Pixels && SDL_memcmp(back.Pixels, image.Pixels, 16) == 0, "rlLoadImageFromTexture");
    rlDestroyImage(back);

    // Every texture pixel is 10 x 10 in the window, and there is one more than the texture has on each side
    rlClearBackground(BLACK);
    RLRectangle2F source = { -1, -1, 5, 5 };
    rlDrawTextureRect(texture, source, RLRectangle2F{ 0, 0, 50, 50 }, WHITE);
    texture.Wrap = RLTW_REPEAT;
    rlDrawTextureRect(texture, source, RLRectangle2F{ 60, 0, 50, 50 }, WHITE);
    texture.Wrap = RLTW_MIRROR;
    rlDrawTextureRect(texture, source, RLRectangle2F{ 120, 0, 50, 50 }, WHITE);
    RLImage screen = rlTakeScreenshot();

    const RLColor colors[4] = { RED, GREEN, BLUE, WHITE };
    static const int clamped[5] = { 0, 0, 1, 1, 1 };
    static const int repeated[5] = { 1, 0, 1, 0, 1 };
    static const int mirrored[5] = { 0, 0, 1, 1, 0 };
    int wrong[3] = {};
    for (int y = 0; y < 5; y++)
    {
        for (int x = 0; x < 5; x++)
        {
            wrong[0] += At(screen, x * 10.0f + 5, y * 10.0f + 5) != colors[clamped[y] * 2 + clamped[x]];
            wrong[1] += At(screen, x * 10.0f + 65, y * 10.0f + 5) != colors[repeated[y] * 2 + repeated[x]];
            wrong[2] += At(screen, x * 10.0f + 125, y * 10.0f + 5) != colors[mirrored[y] * 2 + mirrored[x]];
        }
    }
    Check(wrong[0] == 0, "RLTW_CLAMP");
    Check(wrong[1] == 0, "RLTW_REPEAT");
    Check(wrong[2] == 0, "RLTW_MIRROR");
    rlDestroyImage(screen);
    rlEndFrame();

    // A part inside of the texture must not show the other side of it, even when it repeats
    texture.Wrap = RLTW_REPEAT;
    texture.Filter = RLTF_LINEAR;
    rlClearBackground(BLACK);
    rlDrawTextureRect(texture, RLRectangle2F{ 0, 0, 1, 1 }, RLRectangle2F{ 0, 0, 50, 50 }, WHITE);
    screen = rlTakeScreenshot();
    Check(At(screen, 0, 0) == RED && At(screen, 49, 49) == RED, "a repeating texture does not bleed");
    rlDestroyImage(screen);
    rlEndFrame();
    texture.Wrap = RLTW_CLAMP;
    texture.Filter = RLTF_NEAREST;

    // Drawn, changed and drawn again in one frame
    RLImage pixel = rlNewImage(1, 1, false, MAGENTA);
    rlClearBackground(BLACK);
    rlDrawTexture(texture, RLRectangle2F{ 0, 0, 20, 20 }, WHITE);
    Check(rlUpdateTextureArea(texture, pixel, 1, 0), "rlUpdateTextureArea");
    rlDrawTexture(texture, RLRectangle2F{ 30, 0, 20, 20 }, WHITE);
    screen = rlTakeScreenshot();
    Check(At(screen, 15, 5) == GREEN && At(screen, 5, 5) == RED, "an update does not change what was already drawn");
    Check(At(screen, 45, 5) == MAGENTA && At(screen, 35, 5) == RED && At(screen, 45, 15) == WHITE, "an update changes only its area");
    rlDestroyImage(screen);
    rlEndFrame();

    Check(!rlUpdateTextureArea(texture, pixel, 2, 0) && !rlUpdateTextureArea(texture, pixel, 0, 0xffffffffu) && !rlUpdateTexture(texture, pixel), "updates have to fit");
    Check(rlUpdateTexture(texture, image), "rlUpdateTexture");
    back = rlLoadImageFromTexture(texture);
    Check(back.Pixels && SDL_memcmp(back.Pixels, image.Pixels, 16) == 0, "rlUpdateTexture replaces everything");
    rlDestroyImage(back);
    rlDestroyImage(pixel);
    rlDestroyImage(image);
    rlDestroyTexture(texture);

    RLImage none = {};
    RLTexture missing = {};
    Check(!rlUpdateTexture(missing, none) && !rlLoadImageFromTexture(missing).Pixels, "texture functions without a texture");
}

static void TestMipmaps()
{
    // Black and white pixels next to each other, which are gray from far away
    RLImage image = rlNewImage(256, 256, false, BLACK);
    for (uint32_t y = 0; y < 256; y++)
    {
        for (uint32_t x = y % 2; x < 256; x += 2)
            rlSetImagePixel(image, x, y, WHITE);
    }

    RLTexture plain = rlLoadTextureFromImage(image);
    RLTexture smooth = rlLoadTextureFromImageWithMipmaps(image);
    Check(smooth.Texture && smooth.MipmapCount == 9, "rlLoadTextureFromImageWithMipmaps");

    // Every 8th pixel is always the same color
    rlClearBackground(RED);
    plain.Filter = RLTF_NEAREST;
    rlDrawTexture(plain, RLRectangle2F{ 0, 0, 32, 32 }, WHITE);
    rlDrawTexture(smooth, RLRectangle2F{ 40, 0, 32, 32 }, WHITE);
    RLImage screen = rlTakeScreenshot();
    int notGray = 0;
    for (int y = 0; y < 32; y++)
    {
        for (int x = 0; x < 32; x++)
            notGray += !IsNear(At(screen, x + 40.0f, (float)y), RLColor{ 128, 128, 128, 255 });
    }
    Check(notGray == 0 && !IsNear(At(screen, 16, 16), RLColor{ 128, 128, 128, 255 }, 50), "mipmaps smooth a texture that is drawn much smaller");
    rlDestroyImage(screen);
    rlEndFrame();

    RLImage green = rlNewImage(256, 256, false, GREEN);
    Check(rlUpdateTexture(smooth, green), "updating a texture with mipmaps");
    rlDrawTexture(smooth, RLRectangle2F{ 0, 0, 32, 32 }, WHITE);
    screen = rlTakeScreenshot();
    Check(IsNear(At(screen, 16, 16), GREEN), "an update also changes the mipmaps");
    rlDestroyImage(screen);
    rlEndFrame();

    rlDestroyImage(green);
    rlDestroyImage(image);
    rlDestroyTexture(plain);
    rlDestroyTexture(smooth);
}

static void TestNinePatch()
{
    // 9 x 9 pixels in 3 x 3 colors
    const RLColor colors[9] = { RED, GREEN, BLUE, YELLOW, WHITE, PURPLE, ORANGE, LIME, PINK };
    RLImage image = rlNewImage(9, 9, false, BLACK);
    for (uint32_t i = 0; i < 81; i++)
        rlSetImagePixel(image, i % 9, i / 9, colors[i / 27 * 3 + i % 9 / 3]);
    RLTexture texture = rlLoadTextureFromImage(image);
    rlDestroyImage(image);

    rlClearBackground(BLACK);
    RLBorder border = { 3, 3, 3, 3 };
    rlDrawTextureNinePatch(texture, texture.Bounds, border, RLRectangle2F{ 10, 10, 60, 40 }, WHITE);
    rlDrawTextureNinePatch(texture, texture.Bounds, border, RLRectangle2F{ 100, 10, 4, 40 }, WHITE);
    rlDrawTextureNinePatch(texture, texture.Bounds, RLBorder{ 3, 0, 3, 0 }, RLRectangle2F{ 120, 10, 60, 9 }, WHITE);
    rlDrawTextureNinePatch(texture, texture.Bounds, border, RLRectangle2F{ 200, 10, -5, 40 }, WHITE);
    RLImage screen = rlTakeScreenshot();

    int wrong = 0;
    for (int y = 0; y < 40; y++)
    {
        for (int x = 0; x < 60; x++)
        {
            int column = x < 3 ? 0 : x < 57 ? 1 : 2;
            int row = y < 3 ? 0 : y < 37 ? 1 : 2;
            wrong += At(screen, x + 10.0f, y + 10.0f) != colors[row * 3 + column];
        }
    }
    Check(wrong == 0, "rlDrawTextureNinePatch");
    Check(At(screen, 9, 20) == BLACK && At(screen, 70, 20) == BLACK, "a nine-patch stays inside of its rectangle");
    Check(At(screen, 100, 11) == RED && At(screen, 103, 11) == BLUE && At(screen, 101, 30) == YELLOW && At(screen, 102, 30) == PURPLE, "a nine-patch smaller than its border");
    Check(At(screen, 121, 11) == RED && At(screen, 150, 11) == GREEN && At(screen, 150, 14) == WHITE && At(screen, 178, 17) == PINK, "a nine-patch with only two borders");
    rlDestroyImage(screen);
    rlDestroyTexture(texture);
    rlEndFrame();
}

static void TestTriangles()
{
    // Red on the left, blue on the right
    RLImage image = rlNewImage(2, 1, false, RED);
    rlSetImagePixel(image, 1, 0, BLUE);
    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    rlDestroyImage(image);

    // The first one is not used, and would cover everything
    const RLVertex2D vertices[] =
    {
        { { -1000, -1000 }, { 0, 0 }, PINK },
        { { 10, 10 }, { 0, 0 }, WHITE }, { { 50, 10 }, { 1, 0 }, WHITE }, { { 50, 50 }, { 1, 1 }, WHITE }, { { 10, 50 }, { 0, 1 }, WHITE },
        { { 60, 10 }, { 0, 0 }, GREEN }, { { 100, 10 }, { 0, 0 }, GREEN }, { { 60, 50 }, { 0, 0 }, GREEN }
    };
    const uint32_t square[] = { 1, 2, 3, 1, 3, 4 };
    const uint32_t triangle[] = { 7, 6, 5, 0, 1 };      // The last two are not a whole triangle
    const uint32_t wrong[] = { 0, 2, 8 };

    rlClearBackground(BLACK);
    rlDrawTriangles(&texture, vertices, 8, square, 6);
    rlDrawTriangles(nullptr, vertices, 8, triangle, 5);
    rlDrawTriangles(nullptr, vertices, 8, wrong, 3);
    rlDrawTriangles(nullptr, vertices, 8, square, 0);
    rlDrawTriangles(nullptr, nullptr, 0, nullptr, 3);
    RLImage screen = rlTakeScreenshot();
    Check(At(screen, 15, 30) == RED && At(screen, 45, 30) == BLUE && At(screen, 9, 30) == BLACK && At(screen, 51, 30) == BLACK, "rlDrawTriangles with a texture");
    Check(At(screen, 65, 15) == GREEN && At(screen, 95, 45) == BLACK, "rlDrawTriangles without a texture");
    rlDestroyImage(screen);
    rlEndFrame();

    RLImage target = rlNewImage(60, 60, true, BLANK);
    rlBeginImage(target);
    rlDrawTriangles(&texture, vertices, 8, square, 6);
    rlEndImage();
    Check(rlGetImagePixel(target, 15, 30) == RED && rlGetImagePixel(target, 45, 30) == BLUE && rlGetImagePixel(target, 55, 30) == BLANK, "rlDrawTriangles to an image");
    rlDestroyImage(target);
    rlDestroyTexture(texture);
}

static void TestImageSaving()
{
    RLImage image = rlNewImage(37, 21, true, BLANK);
    for (uint32_t i = 0; i < 37 * 21; i++)
        rlSetImagePixel(image, i % 37, i / 37, RLColor{ (unsigned char)(i * 3), (unsigned char)(i / 5), (unsigned char)(i * 7), (unsigned char)(i * 11) });

    // Also a path that is not in the character set of every system
    for (const char* ending : { "\xC3\xA9\xE4\xBD\xA0.PNG", ".tga" })
    {
        const std::string name = TestPath(ending);
        const char* path = name.c_str();
        bool isSaved = rlSaveImage(image, path);
        SDL_PathInfo info;
        bool isThere = SDL_GetPathInfo(path, &info);
        RLImage loaded = rlLoadImageFile(path);
        Check(isSaved && isThere && loaded.Width == 37 && loaded.Height == 21 && loaded.Format == RLPF_RGBA8 && SDL_memcmp(loaded.Pixels, image.Pixels, 37 * 21 * 4) == 0, ending);
        rlDestroyImage(loaded);
        SDL_RemovePath(path);
    }
    rlDestroyImage(image);

    RLImage opaque = rlNewImage(16, 16, false, SKYBLUE);
    const std::string bitmapPath = TestPath(".bmp"), photoPath = TestPath(".jpg");
    bool isSaved = rlSaveImage(opaque, bitmapPath.c_str()) && rlSaveImage(opaque, photoPath.c_str());
    RLImage bitmap = rlLoadImageFile(bitmapPath.c_str());
    RLImage photo = rlLoadImageFile(photoPath.c_str());
    Check(isSaved && rlGetImagePixel(bitmap, 9, 9) == SKYBLUE && IsNear(rlGetImagePixel(photo, 9, 9), SKYBLUE, 4), "saving BMP and JPG");
    rlDestroyImage(bitmap);
    rlDestroyImage(photo);
    SDL_RemovePath(bitmapPath.c_str());
    SDL_RemovePath(photoPath.c_str());

    RLImage empty = {};
    Check(!rlSaveImage(opaque, "api_test_image.xyz") && !rlSaveImage(opaque, "png") && !rlSaveImage(opaque, nullptr) && !rlSaveImage(empty, "api_test_image.png")
        && !rlSaveImage(opaque, "no such folder/image.png"), "rlSaveImage refuses what it can not save");
    rlDestroyImage(opaque);
}

static bool IsNear3D(RLVector3F a, RLVector3F b, float tolerance = 0.001f)
{
    return rlVector3FDistance(a, b) <= tolerance;
}

static void TestCamera3D()
{
    // The window is 320 x 200. With 90 degrees, as much is visible above the target as it is away.
    RLCamera3D camera = {};
    camera.Position = { 0, 0, 10 };
    camera.FieldOfView = 90;
    RLVector2F size = { 320, 200 };

    Check(IsNear3D(rlGetWorldToView3D(RLPoint3F{ 0, 0, 0 }, camera, size), RLVector3F{ 160, 100, 10 }), "the target is in the middle");
    Check(IsNear3D(rlGetWorldToView3D(RLPoint3F{ 5, 10, 0 }, camera, size), RLVector3F{ 210, 0, 10 }), "rlGetWorldToView3D");
    Check(rlGetWorldToView3D(RLPoint3F{ 0, 0, 12 }, camera, size).Z < 0, "behind the camera");

    RLRay ray = rlGetViewToWorldRay(RLPoint2F{ 210, 0 }, camera, size);
    Check(IsNear3D(ray.Position, camera.Position) && IsNear3D(ray.Direction, rlVector3FNormalize(RLVector3F{ 5, 10, -10 })), "rlGetViewToWorldRay");

    camera.Projection = RLCP_ORTHOGRAPHIC;
    camera.FieldOfView = 20;
    ray = rlGetViewToWorldRay(RLPoint2F{ 210, 0 }, camera, size);
    Check(IsNear3D(ray.Position, RLPoint3F{ 5, 10, 10 }) && IsNear3D(ray.Direction, RLVector3F{ 0, 0, -1 }), "an orthographic ray");
    Check(IsNear3D(rlGetWorldToView3D(RLPoint3F{ 5, 10, -90 }, camera, size), RLVector3F{ 210, 0, 100 }), "an orthographic position");

    // Both directions and the matrices have to agree, for cameras that look anywhere
    bool isSame = true;
    for (int i = 0; i < 200; i++)
    {
        RLCamera3D any = {};
        any.Position = { rlWrap(i * 7.3f, -9, 9), rlWrap(i * 3.1f, -9, 9), rlWrap(i * 5.7f, -9, 9) };
        any.Target = { 1, 2, 3 };
        any.Up = { rlWrap(i * 0.3f, -1, 1), 1, 0 };
        any.FieldOfView = 20.0f + i / 2;
        any.Projection = i % 2 ? RLCP_ORTHOGRAPHIC : RLCP_PERSPECTIVE;

        RLPoint2F pixel = { rlWrap(i * 37.0f, 0, 320), rlWrap(i * 23.0f, 0, 200) };
        RLRay through = rlGetViewToWorldRay(pixel, any, size);
        RLPoint3F point = through.Position + through.Direction * 5;
        RLVector3F back = rlGetWorldToView3D(point, any, size);
        isSame = isSame && fabsf(back.X - pixel.X) < 0.05f && fabsf(back.Y - pixel.Y) < 0.05f && back.Z > 0;

        RLMatrix matrix = rlGetCameraProjectionMatrix3D(any, 1.6f) * rlGetCameraViewMatrix3D(any);
        RLVector4F clip = rlVector4FTransform(RLVector4F{ point.X, point.Y, point.Z, 1 }, matrix);
        isSame = isSame && fabsf((clip.X / clip.W + 1) * 160 - pixel.X) < 0.05f && fabsf((1 - clip.Y / clip.W) * 100 - pixel.Y) < 0.05f && clip.Z > 0 && clip.Z < clip.W;
    }
    Check(isSame, "camera rays, positions and matrices agree");

    // Straight down is no problem, and neither is a camera without any values
    camera = {};
    camera.Position = { 0, 10, 0 };
    RLVector3F below = rlGetWorldToView3D(RLPoint3F{ 0, 0, 0 }, camera, size);
    RLVector3F nothing = rlGetWorldToView3D(RLPoint3F{ 0, 0, -1 }, RLCamera3D{}, RLVector2F{ 0, 0 });
    Check(IsNear3D(below, RLVector3F{ 160, 100, 10 }) && nothing.X == 0.5f && nothing.Z == 1, "unusual cameras");

    camera = {};
    camera.Position = { 0, 0, 10 };
    rlTurnCamera3D(camera, 90, 0);
    Check(IsNear3D(camera.Position, RLPoint3F{ 0, 0, 10 }) && IsNear3D(camera.Target, RLPoint3F{ 10, 0, 10 }), "rlTurnCamera3D to the right");
    rlTurnCamera3D(camera, 0, 45);
    Check(camera.Target.X > 7 && IsNear3D(camera.Target, RLPoint3F{ 7.0711f, 7.0711f, 10 }), "rlTurnCamera3D up");
    rlMoveCamera3D(camera, RLVector3F{ 1, 2, 3 }, true);
    Check(IsNear3D(camera.Position, RLPoint3F{ 3, 2, 11 }) && IsNear3D(camera.Target, RLPoint3F{ 10.0711f, 9.0711f, 11 }), "rlMoveCamera3D on the ground");
    rlMoveCamera3D(camera, RLVector3F{ 0, 0, 10 }, false);
    Check(IsNear3D(camera.Position, RLPoint3F{ 10.0711f, 9.0711f, 11 }), "rlMoveCamera3D in the air");
    rlTurnCamera3D(camera, 0, 500);
    Check(camera.Target.Y - camera.Position.Y > 9.99f && camera.Target.X > camera.Position.X, "rlTurnCamera3D does not turn over");

    camera = {};
    camera.Position = { 0, 0, 10 };
    rlOrbitCamera3D(camera, 90, 0, 0.5f);
    Check(IsNear3D(camera.Position, RLPoint3F{ -5, 0, 0 }) && camera.Target == RLPoint3F{ 0, 0, 0 }, "rlOrbitCamera3D");
    rlOrbitCamera3D(camera, 0, -90, 1);
    Check(camera.Position.Y > 4.99f && camera.Position.X < 0, "rlOrbitCamera3D from above");
}

// The distance to each kind of closed shape
enum Shape { SHAPE_SPHERE, SHAPE_CUBE, SHAPE_CONE, SHAPE_CAPSULE, SHAPE_COUNT };

static float GetShapeDistance(int shape, RLVector3F p)
{
    if (shape == SHAPE_SPHERE)
        return rlVector3FDistance(p, RLVector3F{ -1.5f, 0.5f, 0 }) - 1;

    if (shape == SHAPE_CUBE)
    {
        RLVector3F q = { fabsf(p.X - 1) - 0.75f, fabsf(p.Y) - 0.5f, fabsf(p.Z - 0.5f) - 1 };
        RLVector3F outside = rlVector3FMax(q, RLVector3FZeros);
        return rlVector3FLength(outside) + fminf(fmaxf(q.X, fmaxf(q.Y, q.Z)), 0);
    }

    if (shape == SHAPE_CAPSULE)
    {
        RLVector3F a = { -1, -1.5f, 1 }, b = { 2, -1, -1 };
        float along = rlClamp(rlVector3FDot(p - a, b - a) / rlVector3FLengthSqr(b - a), 0, 1);
        return rlVector3FDistance(p, a + (b - a) * along) - 0.4f;
    }

    // From (0, 1, 0) with a radius of 1 to (0, 3, 0) with a radius of 0.25
    RLVector2F q = { sqrtf(p.X * p.X + p.Z * p.Z), p.Y - 2 };
    RLVector2F corner = { 0.25f, 1 }, slope = { -0.75f, 2 };
    RLVector2F cap = { q.X - fminf(q.X, q.Y < 0 ? 1 : 0.25f), fabsf(q.Y) - 1 };
    RLVector2F side = q - corner + slope * rlClamp(rlVector2FDot(corner - q, slope) / rlVector2FLengthSqr(slope), 0, 1);
    float sign = side.X < 0 && cap.Y < 0 ? -1.0f : 1.0f;
    return sign * sqrtf(fminf(rlVector2FLengthSqr(cap), rlVector2FLengthSqr(side)));
}

static const RLColor ShapeColors[SHAPE_COUNT + 1] = { RED, GREEN, BLUE, YELLOW, BLACK };

// The number of the shape a ray meets first
static int TraceShapes(RLRay ray)
{
    float distance = 0;
    for (int step = 0; step < 200 && distance < 40; step++)
    {
        RLVector3F position = ray.Position + ray.Direction * distance;
        float nearest = 100;
        int found = SHAPE_COUNT;
        for (int i = 0; i < SHAPE_COUNT; i++)
        {
            float next = GetShapeDistance(i, position);
            if (next < nearest)
            {
                nearest = next;
                found = i;
            }
        }

        if (nearest < 0.002f)
            return found;
        distance += nearest;
    }
    return SHAPE_COUNT;
}

static void DrawShape(int shape, RLColor color)
{
    switch (shape)
    {
    case SHAPE_SPHERE: rlDrawSphere(RLPoint3F{ -1.5f, 0.5f, 0 }, 1, color); break;
    case SHAPE_CUBE: rlDrawCube(RLPoint3F{ 1, 0, 0.5f }, RLVector3F{ 1.5f, 1, 2 }, color); break;
    case SHAPE_CONE: rlDrawCylinder(RLPoint3F{ 0, 1, 0 }, RLPoint3F{ 0, 3, 0 }, 1, 0.25f, color); break;
    case SHAPE_CAPSULE: rlDrawCapsule(RLPoint3F{ -1, -1.5f, 1 }, RLPoint3F{ 2, -1, -1 }, 0.4f, color); break;
    }
}

// Draws overlapping shapes and compares every pixel with rays that are followed through the same scene
static void TestShapes3D()
{
    RLRenderTarget target = rlCreateRenderTarget(160, 100);
    int wrong = 0, covered[SHAPE_COUNT + 1] = {};
    for (int view = 0; view < 8; view++)
    {
        RLCamera3D camera = {};
        camera.Position = { 0, 0, 7 };
        camera.FieldOfView = 60;
        if (view % 2)
        {
            camera.Projection = RLCP_ORTHOGRAPHIC;
            camera.FieldOfView = 7;
        }
        rlOrbitCamera3D(camera, view * 50.0f, view * 30.0f - 90, 1);

        rlBeginRenderTarget(target);
        rlClearBackground(BLACK);
        rlBeginCamera3D(camera);
        // In another order every time, which must not matter
        for (int i = 0; i < SHAPE_COUNT; i++)
            DrawShape((i + view) % SHAPE_COUNT, ShapeColors[(i + view) % SHAPE_COUNT]);
        rlEndCamera3D();
        rlEndRenderTarget();

        RLImage image = rlLoadImageFromTexture(target.Texture);
        static int expected[100][160];
        for (int y = 0; y < 100; y++)
        {
            for (int x = 0; x < 160; x++)
                expected[y][x] = TraceShapes(rlGetViewToWorldRay(RLPoint2F{ x + 0.5f, y + 0.5f }, camera, RLVector2F{ 160, 100 }));
        }

        for (int y = 1; y < 99; y++)
        {
            for (int x = 1; x < 159; x++)
            {
                // Edges are smooth, so they can have any color
                bool isEdge = false;
                for (int i = 0; i < 9; i++)
                    isEdge = isEdge || expected[y - 1 + i / 3][x - 1 + i % 3] != expected[y][x];
                if (isEdge)
                    continue;

                covered[expected[y][x]]++;
                wrong += rlGetImagePixel(image, x, y) != ShapeColors[expected[y][x]];
            }
        }
        rlDestroyImage(image);
        rlEndFrame();
    }
    Check(wrong == 0, "3D shapes are where rays meet them");
    Check(covered[0] > 1000 && covered[1] > 1000 && covered[2] > 1000 && covered[3] > 1000 && covered[4] > 1000, "every 3D shape can be seen");
    rlDestroyRenderTarget(target);
    rlEndFrame();
}

static void TestDrawing3D()
{
    // 20 pixels are one unit, and the origin is at 160, 100
    RLCamera3D flat = {};
    flat.Position = { 0, 0, 10 };
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;

    rlSetWindowSize(RLVector2F{ 320, 200 });
    rlClearBackground(BLACK);
    rlDrawCube(RLPoint3F{ 0, 0, 0 }, RLVector3F{ 100, 100, 100 }, RED);
    rlDrawLine3D(RLPoint3F{ 0, 0, 0 }, RLPoint3F{ 100, 100, 0 }, 5, RED);
    rlBeginTransform3D(rlMatrixTranslate(50, 50, 0));
    rlDrawRectangle(RLRectangle2F{ 0, 0, 10, 10 }, LIME);
    rlEndTransform3D();
    RLImage image = rlTakeScreenshot();
    Check(At(image, 160, 100) == BLACK && At(image, 5, 5) == LIME, "3D shapes need a 3D camera");
    rlDestroyImage(image);

    // Drawn before and after a screenshot, and behind something from before it
    rlBeginCamera3D(flat);
    rlDrawCube(RLPoint3F{ 0, 0, 0 }, RLVector3F{ 2, 2, 2 }, RED);
    rlDestroyImage(rlTakeScreenshot());
    rlDrawCube(RLPoint3F{ 1, 0, -3 }, RLVector3F{ 2, 2, 2 }, GREEN);
    rlEndCamera3D();
    rlDrawRectangle(RLRectangle2F{ 155, 95, 10, 10 }, BLUE);
    image = rlTakeScreenshot();
    Check(At(image, 150, 110) == RED && At(image, 175, 110) == RED && At(image, 190, 110) == GREEN && At(image, 205, 110) == BLACK, "near things hide far ones, also after a screenshot");
    Check(At(image, 160, 100) == BLUE, "2D is on top of 3D");
    rlDestroyImage(image);

    // A render target in between must not forget the distances either
    RLRenderTarget target = rlCreateRenderTarget(40, 40);
    rlBeginCamera3D(flat);
    rlBeginRenderTarget(target);
    rlDrawRectangle(RLRectangle2F{ 0, 0, 40, 40 }, PINK);
    rlEndRenderTarget();
    rlDrawCube(RLPoint3F{ 0, 0, -3 }, RLVector3F{ 2, 4, 2 }, YELLOW);
    image = rlTakeScreenshot();
    Check(At(image, 150, 110) == RED && At(image, 150, 130) == YELLOW, "the camera goes on after a render target");
    rlDestroyImage(image);

    rlClearDepth();
    rlDrawCube(RLPoint3F{ 0, 0, -3 }, RLVector3F{ 1, 1, 1 }, WHITE);
    image = rlTakeScreenshot();
    Check(At(image, 152, 108) == WHITE && At(image, 145, 115) == RED, "rlClearDepth");
    rlDestroyImage(image);
    rlEndCamera3D();
    rlEndFrame();

    // The distances of the last frame are gone. A mirrored cube must not show its inside.
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawCube(RLPoint3F{ 0, 0, -5 }, RLVector3F{ 1, 1, 1 }, GREEN);
    RLMatrix transform = rlMatrixTranslate(-4, 0, 0) * rlMatrixScale(-1, 2, 1);
    rlBeginTransform3D(transform);
    rlDrawCube(RLPoint3F{ 0, 0, 0 }, RLVector3F{ 1, 1, 1 }, RLColor{ 255, 255, 255, 128 });
    rlDrawCube(RLPoint3F{ 0, 0, 2 }, RLVector3F{ 0.5f, 0.5f, 0.5f }, ORANGE);
    rlDrawLine3D(RLPoint3F{ 0, 2, 0 }, RLPoint3F{ -2, 2, 0 }, 4, PURPLE);
    rlEndTransform3D();
    rlDrawTriangle3D(RLPoint3F{ 3, -1, 0 }, RLPoint3F{ 3, 1, 0 }, RLPoint3F{ 5, -1, 0 }, SKYBLUE);
    rlDrawTriangle3D(RLPoint3F{ 3, 2, 0 }, RLPoint3F{ 5, 2, 0 }, RLPoint3F{ 3, 4, 0 }, PINK);
    rlDrawPoint3D(RLPoint3F{ 0, -4, 0 }, 10, GOLD);
    rlDrawRectangle(RLRectangle2F{ -1, 3, 2, 1 }, MAROON);
    image = rlTakeScreenshot();
    Check(At(image, 160, 100) == GREEN, "every frame begins without distances");
    Check(IsNear(At(image, 72, 85), RLColor{ 128, 128, 128, 255 }) && At(image, 80, 100) == ORANGE && At(image, 80, 78) == BLACK, "rlBeginTransform3D");
    Check(At(image, 100, 20) == PURPLE && At(image, 100, 23) == BLACK && At(image, 100, 16) == BLACK, "lines have the same thickness with a transform");
    Check(At(image, 225, 115) == SKYBLUE && At(image, 225, 55) == PINK, "3D triangles have two sides");
    Check(At(image, 157, 177) == GOLD && At(image, 163, 183) == GOLD && At(image, 153, 180) == BLACK && At(image, 167, 180) == BLACK, "rlDrawPoint3D");
    Check(At(image, 160, 30) == MAROON && At(image, 160, 45) == BLACK, "2D drawing in 3D");
    rlDestroyImage(image);

    // A 2D camera ends the one for 3D
    rlBeginCamera2D(RLCamera2DIdentity);
    rlDrawRectangle(RLRectangle2F{ 0, 0, 10, 10 }, RED);
    rlEndCamera2D();
    rlDrawRectangle(RLRectangle2F{ 10, 0, 10, 10 }, GREEN);
    image = rlTakeScreenshot();
    Check(At(image, 5, 5) == RED && At(image, 15, 5) == GREEN, "a 2D camera after a 3D camera");
    rlDestroyImage(image);
    rlEndFrame();

    // Lines on a surface, seen at an angle, and one that begins behind the camera
    RLCamera3D camera = {};
    camera.Position = { 0, 3, 6 };
    rlClearBackground(BLACK);
    rlBeginCamera3D(camera);
    rlDrawPlane(RLPoint3F{ 0, 0, 0 }, RLVector2F{ 100, 100 }, DARKBLUE);
    rlDrawLine3D(RLPoint3F{ -50, 0, 0 }, RLPoint3F{ 50, 0, 0 }, 6, WHITE);
    rlDrawLine3D(RLPoint3F{ 0, 0, 0 }, RLPoint3F{ 0, 0, 50 }, 4, RED);
    rlDrawLine3D(RLPoint3F{ 0, -1, -50 }, RLPoint3F{ 0, -1, 50 }, 4, GREEN);
    rlDrawLine3D(RLPoint3F{ 0, 0, 10 }, RLPoint3F{ 0, 0, 50 }, 4, YELLOW);
    image = rlTakeScreenshot();
    int whites = 0, others = 0;
    for (int x = 0; x < 320; x++)
    {
        whites += At(image, (float)x, 98) == WHITE;
        whites += At(image, (float)x, 101) == WHITE || At(image, (float)x, 101) == RED;
        others += At(image, (float)x, 95) == DARKBLUE;
        others += At(image, (float)x, 105) == DARKBLUE;
    }
    Check(whites == 640 && others >= 634, "a line on a surface does not sink into it");
    Check(At(image, 160, 199) == RED && At(image, 160, 150) == RED && At(image, 170, 199) == DARKBLUE, "a line that goes behind the camera");
    rlDestroyImage(image);
    rlDestroyRenderTarget(target);
    rlEndFrame();

    // The front of an outline must be the same with and without the filled shape
    RLImage outlines[2];
    for (int i = 0; i < 2; i++)
    {
        RLColor fill = i ? BLACK : BLANK;
        rlClearBackground(BLACK);
        rlBeginCamera3D(camera);
        if (i)
        {
            rlDrawSphere(RLPoint3F{ -2, 0, 0 }, 1, fill);
            rlDrawCylinder(RLPoint3F{ 0, -1, 0 }, RLPoint3F{ 0, 1, 0 }, 0.8f, 0.4f, fill);
            rlDrawCapsule(RLPoint3F{ 2, -0.5f, 0 }, RLPoint3F{ 2, 0.5f, 0 }, 0.7f, fill);
        }
        rlDrawSphereOutline(RLPoint3F{ -2, 0, 0 }, 1, 4, 6, 1, WHITE);
        rlDrawCylinderOutline(RLPoint3F{ 0, -1, 0 }, RLPoint3F{ 0, 1, 0 }, 0.8f, 0.4f, 5, 1, WHITE);
        rlDrawCapsuleOutline(RLPoint3F{ 2, -0.5f, 0 }, RLPoint3F{ 2, 0.5f, 0 }, 0.7f, 2, 6, 1, WHITE);
        rlEndCamera3D();
        outlines[i] = rlTakeScreenshot();
        rlEndFrame();
    }

    // Follows the equator of the sphere and the lower ring of the cylinder, on the side of the camera
    int missing = 0;
    for (int i = 1; i < 40; i++)
    {
        float angle = i * RL_PI / 40;
        RLVector3F places[2] =
        {
            rlGetWorldToScreen3D(RLPoint3F{ cosf(angle) - 2, 0, sinf(angle) }, camera),
            rlGetWorldToScreen3D(RLPoint3F{ cosf(angle) * 0.8f, -1, sinf(angle) * 0.8f }, camera)
        };
        for (const RLVector3F& place : places)
        {
            RLColor open = At(outlines[0], floorf(place.X), floorf(place.Y));
            RLColor filled = At(outlines[1], floorf(place.X), floorf(place.Y));
            missing += open.R < 40 || !IsNear(open, filled, 40);
        }
    }
    Check(missing <= 8, "outlines follow round shapes");
    printf("     %d of 78 places on the outlines are hidden\n", missing);
    rlDestroyImage(outlines[0]);
    rlDestroyImage(outlines[1]);

    // Must not crash
    rlBeginCamera3D(camera);
    rlDrawGrid(0, 1, GRAY);
    rlDrawGrid(11, 1, GRAY);
    rlDrawSphere(RLPoint3F{ 0, 0, 0 }, 0, RED);
    rlDrawSphere(camera.Position, 1000, RED);
    rlDrawSphere(RLPoint3F{ 0, 0, 0 }, -1, RED);
    rlDrawSphereOutline(RLPoint3F{ 0, 0, 0 }, 1, 0, 0, 1, RED);
    rlDrawSphereOutline(RLPoint3F{ 0, 0, 0 }, 1, 1000, 1000, 1, RED);
    rlDrawCylinder(RLPoint3F{ 0, 0, 0 }, RLPoint3F{ 0, 0, 0 }, 1, 1, RED);
    rlDrawCylinderOutline(RLPoint3F{ 0, 0, 0 }, RLPoint3F{ 0, 0, 0 }, 0, 0, 0, 1, RED);
    rlDrawCapsuleOutline(RLPoint3F{ 0, 0, 0 }, RLPoint3F{ 0, 1, 0 }, 1, 1000, 1000, 1, RED);
    rlDrawCircle3D(RLPoint3F{ 0, 0, 0 }, 1, RLVector3F{ 0, 0, 0 }, RED);
    rlDrawCircleOutline3D(RLPoint3F{ 0, 0, 0 }, 1, RLVector3F{ 0, 1, 0 }, -1, RED);
    rlDrawCubeOutline(RLPoint3F{ 0, 0, 0 }, RLVector3F{ -1, 0, 1 }, 1, RED);
    rlDrawTriangleStrip3D(nullptr, 5, RED);
    rlDrawRay(RLRay{ { 0, 0, 0 }, { 0, 0, 0 } }, 1, RED);
    rlEndFrame();
    Check(true, "3D shapes with unusual sizes");
}

static void TestCollision3D()
{
    RLBoundingBox box = { { 0, 0, 0 }, { 2, 2, 2 } };
    Check(rlCheckCollisionSpheres({ 0, 0, 0 }, 1, { 0, 0, 1.9f }, 1) && !rlCheckCollisionSpheres({ 0, 0, 0 }, 1, { 0, 0, 2 }, 1), "rlCheckCollisionSpheres");
    Check(rlCheckCollisionBoxes(box, RLBoundingBox{ { 1, 1, 1 }, { 3, 3, 3 } }) && !rlCheckCollisionBoxes(box, RLBoundingBox{ { 0, 0, 2 }, { 2, 2, 4 } })
        && !rlCheckCollisionBoxes(box, RLBoundingBox{ { 0, -3, 0 }, { 2, -1, 2 } }), "rlCheckCollisionBoxes");
    Check(rlCheckCollisionSphereBox({ 2.5f, 1, 1 }, 0.6f, box) && rlCheckCollisionSphereBox({ 1, 1, 1 }, 0.1f, box) && !rlCheckCollisionSphereBox({ 2.5f, 2.5f, 1 }, 0.6f, box), "rlCheckCollisionSphereBox");

    RLRayCollision hit = rlGetRayCollisionSphere(RLRay{ { 5, 0, 0 }, { -3, 0, 0 } }, { 0, 0, 0 }, 1);
    Check(hit.Hit && hit.Distance == 4 && hit.Point == RLPoint3F{ 1, 0, 0 } && hit.Normal == RLVector3F{ 1, 0, 0 }, "rlGetRayCollisionSphere");
    hit = rlGetRayCollisionSphere(RLRay{ { 0, 0, 0 }, { 1, 0, 0 } }, { 0, 0, 0 }, 1);
    Check(hit.Hit && hit.Distance == 1 && hit.Normal == RLVector3F{ -1, 0, 0 }, "a ray out of a sphere");

    hit = rlGetRayCollisionBox(RLRay{ { 1, 5, 1 }, { 0, -1, 0 } }, box);
    Check(hit.Hit && hit.Distance == 3 && hit.Point == RLPoint3F{ 1, 2, 1 } && hit.Normal == RLVector3F{ 0, 1, 0 }, "rlGetRayCollisionBox");
    hit = rlGetRayCollisionBox(RLRay{ { 1, 1, 1 }, { 0, 0, 1 } }, box);
    Check(hit.Hit && hit.Distance == 1 && hit.Normal == RLVector3F{ 0, 0, -1 }, "a ray out of a box");

    hit = rlGetRayCollisionPlane(RLRay{ { 1, 4, 0 }, { 0, -2, 0 } }, { 0, 1, 0 }, { 0, -5, 0 });
    Check(hit.Hit && hit.Distance == 3 && hit.Point == RLPoint3F{ 1, 1, 0 } && hit.Normal == RLVector3F{ 0, 1, 0 }, "rlGetRayCollisionPlane");

    RLRay away = { { 1, 5, 1 }, { 0, 1, 0 } };
    RLRay none = { { 1, 5, 1 }, { 0, 0, 0 } };
    RLRay along = { { -5, 0, 0 }, { 1, 0, 0 } };
    bool isMissed = true;
    for (const RLRay& ray : { away, none })
    {
        isMissed = isMissed && !rlGetRayCollisionSphere(ray, { 1, 0, 1 }, 1).Hit && !rlGetRayCollisionBox(ray, box).Hit && !rlGetRayCollisionPlane(ray, { 0, 0, 0 }, { 0, 1, 0 }).Hit
            && !rlGetRayCollisionTriangle(ray, { 0, 0, 0 }, { 9, 0, 0 }, { 0, 0, 9 }).Hit;
    }
    Check(isMissed, "rays only go forward, and need a direction");
    Check(!rlGetRayCollisionPlane(along, { 0, 0, 0 }, { 0, 1, 0 }).Hit && !rlGetRayCollisionTriangle(along, { 0, 0, 0 }, { 9, 0, 0 }, { 0, 0, 9 }).Hit
        && !rlGetRayCollisionTriangle(away, { 1, 9, 1 }, { 1, 9, 1 }, { 1, 9, 1 }).Hit && !rlGetRayCollisionPlane(along, { 0, 0, 0 }, { 0, 0, 0 }).Hit, "rays along flat things and empty shapes");

    // Many rays against the distance to the same shapes, and triangles against where the corners are
    int wrong = 0, hits = 0, triangleHits = 0, gaps = 0;
    SDL_srand(1);
    auto random = []() { return SDL_randf() * 8 - 4; };
    for (int i = 0; i < 20000; i++)
    {
        RLRay ray = { { random(), random(), random() }, { random(), random(), random() } };
        RLVector3F direction = rlVector3FNormalize(ray.Direction);
        RLRayCollision results[2] = { rlGetRayCollisionSphere(ray, { -1.5f, 0.5f, 0 }, 1), rlGetRayCollisionBox(ray, RLBoundingBox{ { 0.25f, -0.5f, -0.5f }, { 1.75f, 0.5f, 1.5f } }) };
        for (int shape = 0; shape < 2; shape++)
        {
            // Go along the ray in steps that can not jump over the surface
            float side = GetShapeDistance(shape, ray.Position) < 0 ? -1.0f : 1.0f;
            float distance = 0, left = 1;
            for (int step = 0; step < 300 && distance < 20 && left > 0.0005f; step++)
            {
                left = GetShapeDistance(shape, ray.Position + direction * distance) * side;
                distance += left;
            }

            // Too close to an edge to tell
            if (left > 0.0005f && left < 0.01f)
                continue;

            bool isHit = left <= 0.0005f;
            const RLRayCollision& result = results[shape];
            hits += isHit;
            if (isHit != result.Hit)
            {
                // The steps stop a little before the surface, so they also find rays that just miss it
                wrong += result.Hit || fabsf(GetShapeDistance(shape, ray.Position + direction * (distance + 0.01f))) > 0.02f;
                continue;
            }
            if (!isHit)
                continue;

            RLVector3F before = result.Point + result.Normal * 0.01f;
            wrong += fabsf(GetShapeDistance(shape, result.Point)) > 0.001f || GetShapeDistance(shape, before) * side < 0 || rlVector3FDot(result.Normal, direction) > 0.001f
                || fabsf(rlVector3FDistance(result.Point, ray.Position) - result.Distance) > 0.001f;
        }

        RLPoint3F a = { random(), random(), random() }, b = { random(), random(), random() }, c = { random(), random(), random() };
        RLRayCollision plane = rlGetRayCollisionPlane(ray, a, rlVector3FCross(b - a, c - a));
        RLRayCollision triangle = rlGetRayCollisionTriangle(ray, a, b, c);
        RLVector3F weights = rlVector3FBarycenter(plane.Point, a, b, c);
        float smallest = fminf(weights.X, fminf(weights.Y, weights.Z));
        triangleHits += triangle.Hit;
        if (triangle.Hit && !plane.Hit)
            wrong++;
        else if (plane.Hit && fabsf(smallest) > 0.01f)
            wrong += triangle.Hit != (smallest > 0) || (triangle.Hit && !IsNear3D(triangle.Point, plane.Point, 0.01f));

        // Straight at the line between both halves of a quad
        RLPoint3F d = a + c - b;
        RLPoint3F middle = rlVector3FLerp(a, c, SDL_randf());
        gaps += !rlGetRayCollisionQuad(RLRay{ ray.Position, middle - ray.Position }, a, b, c, d).Hit;
    }
    printf("     %d shapes and %d triangles were hit, %d rays are wrong, %d went through a gap\n", hits, triangleHits, wrong, gaps);
    Check(wrong == 0 && hits > 1000 && triangleHits > 500, "20000 rays hit what they should");
    Check(gaps <= 2, "a quad has no gap in the middle");

    RLRayCollision corner = rlGetRayCollisionQuad(RLRay{ { 0.1f, 1, 0.9f }, { 0, -1, 0 } }, { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 });
    Check(corner.Hit && corner.Normal == RLVector3F{ 0, 1, 0 } && !rlGetRayCollisionQuad(RLRay{ { 1.1f, 1, 0.5f }, { 0, -1, 0 } }, { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 }).Hit, "rlGetRayCollisionQuad");
}

static void TestBillboards()
{
    RLImage image = CreateFourColors();
    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    rlSetImagePixel(image, 1, 0, BLANK);
    RLTexture hole = rlLoadTextureFromImage(image);
    hole.Filter = RLTF_NEAREST;
    rlDestroyImage(image);

    // 20 pixels are one unit, and the origin is at 160, 100
    rlSetWindowSize(RLVector2F{ 320, 200 });
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;

    // From any direction it looks the same
    int wrong = 0;
    for (int view = 0; view < 6; view++)
    {
        flat.Position = { 10, view * 8.0f - 20, view * 5.0f - 10 };
        rlClearBackground(BLACK);
        rlDrawBillboard(texture, RLPoint3F{ 0, 0, 0 }, 100, WHITE);     // Not in 3D
        rlBeginCamera3D(flat);
        rlDrawBillboard(texture, RLPoint3F{ 0, 0, 0 }, 4, WHITE);
        rlEndCamera3D();
        RLImage screen = rlTakeScreenshot();
        wrong += At(screen, 122, 62) != RED || At(screen, 197, 62) != GREEN || At(screen, 122, 137) != BLUE || At(screen, 197, 137) != WHITE;
        wrong += At(screen, 158, 98) != RED || At(screen, 162, 102) != WHITE || At(screen, 118, 100) != BLACK || At(screen, 202, 100) != BLACK || At(screen, 160, 58) != BLACK;
        rlDestroyImage(screen);
        rlEndFrame();
    }
    Check(wrong == 0, "rlDrawBillboard");

    // From 45 degrees above, the upright one looks shorter
    flat.Position = { 0, 10, 10 };
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawBillboardRotated(texture, texture.Bounds, RLPoint3F{ 0, 0, 0 }, RLVector2F{ 4, 4 }, RLVector3F{ 0, 2, 0 }, RLVector2F{ 0.5f, 1 }, 0, WHITE);
    rlDrawBillboardRotated(texture, texture.Bounds, RLPoint3F{ 5, 0, 0 }, RLVector2F{ 2, 4 }, RLVector3F{ 0, 0, 0 }, RLVector2F{ 0, 0 }, 90, WHITE);
    rlDrawBillboardRect(texture, RLRectangle2F{ 0, 0, -1, 1 }, RLPoint3F{ -5, 0, 0 }, RLVector2F{ 1, 1 }, RLColor{ 255, 255, 255, 128 });
    RLMatrix transform = rlMatrixTranslate(-5, 0, 0) * rlMatrixRotateZ(1) * rlMatrixScale(2, 2, 2);
    rlBeginTransform3D(transform);
    rlDrawBillboardRect(texture, RLRectangle2F{ 0, 0, -2, 2 }, RLPoint3F{ 0, 0, -2.5f }, RLVector2F{ 1, 1 }, WHITE);
    rlEndTransform3D();
    RLImage screen = rlTakeScreenshot();
    float top = 100 - 80 * 0.7071f;
    Check(At(screen, 122, top + 2) == RED && At(screen, 122, top - 2) == BLACK && At(screen, 197, 98) == WHITE && At(screen, 160, 102) == BLACK, "an upright billboard on the ground");
    // The upper left corner is at 260, 100. Turned clockwise, the texture hangs to the lower left of it.
    Check(At(screen, 258, 102) == RED && At(screen, 258, 137) == GREEN && At(screen, 182, 102) == BLUE && At(screen, 262, 102) == BLACK, "a rotated billboard");
    Check(IsNear(At(screen, 60, 100), RLColor{ 115, 21, 28, 255 }, 1), "part of a texture as a billboard");
    float behind = 100 - 100 * 0.7071f;
    Check(At(screen, 42, behind - 17) == GREEN && At(screen, 77, behind - 17) == RED && At(screen, 42, behind + 17) == WHITE && At(screen, 82, behind) == BLACK, "a transform moves and scales a flipped billboard");
    rlDestroyImage(screen);
    rlEndFrame();

    // Something behind a hole that is drawn later can be seen through it, and nowhere else
    flat.Position = { 0, 0, 10 };
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawBillboard(hole, RLPoint3F{ 0, 0, 0 }, 4, WHITE);
    rlDrawCube(RLPoint3F{ 0, 0, -5 }, RLVector3F{ 3, 3, 3 }, PURPLE);
    rlEndCamera3D();
    screen = rlTakeScreenshot();
    Check(At(screen, 170, 90) == PURPLE && At(screen, 150, 90) == RED && At(screen, 170, 110) == WHITE && At(screen, 197, 62) == BLACK, "the empty part of a billboard hides nothing");
    rlDestroyImage(screen);
    rlEndFrame();

    rlBeginCamera3D(flat);
    rlDrawBillboard(RLTexture{}, RLPoint3F{ 0, 0, 0 }, 4, WHITE);
    rlDrawBoundingBox(RLBoundingBox{ { -1, -1, -1 }, { 1, 2, 1 } }, 2, WHITE);
    screen = rlTakeScreenshot();
    Check(At(screen, 160, 60) == WHITE && At(screen, 160, 120) == WHITE && At(screen, 140, 90) == WHITE && At(screen, 180, 90) == WHITE && At(screen, 160, 90) == BLACK, "rlDrawBoundingBox");
    rlDestroyImage(screen);
    rlEndFrame();

    rlDestroyTexture(texture);
    rlDestroyTexture(hole);
}

// All triangles have to face the way their normals point, and closed meshes have to have the right volume
static bool IsGoodMesh(const RLMeshData& data, float volume, float tolerance)
{
    if (!data.Vertices || !data.Indices || data.IndexCount % 3 != 0)
        return false;

    int wrong = 0;
    for (uint32_t i = 0; i < data.VertexCount; i++)
    {
        const RLVertex& vertex = data.Vertices[i];
        wrong += fabsf(rlVector3FLength(vertex.Normal) - 1) > 0.001f || vertex.Color != WHITE;
        wrong += vertex.TexCoord.X < 0 || vertex.TexCoord.X > 1 || vertex.TexCoord.Y < 0 || vertex.TexCoord.Y > 1;
    }

    double sum = 0;
    for (uint32_t i = 0; i < data.IndexCount; i += 3)
    {
        const RLVertex& a = data.Vertices[data.Indices[i]];
        const RLVertex& b = data.Vertices[data.Indices[i + 1]];
        const RLVertex& c = data.Vertices[data.Indices[i + 2]];
        RLVector3F cross = rlVector3FCross(b.Position - a.Position, c.Position - a.Position);
        sum += rlVector3FDot(a.Position, rlVector3FCross(b.Position, c.Position)) / 6;
        if (rlVector3FLength(cross) > 0.00001f)
            wrong += rlVector3FDot(cross, a.Normal) <= 0 || rlVector3FDot(cross, b.Normal) <= 0 || rlVector3FDot(cross, c.Normal) <= 0;
    }

    if (wrong > 0 || fabs(sum - volume) > volume * tolerance)
        printf("     %d wrong, volume %f instead of %f\n", wrong, sum, volume);
    return wrong == 0 && fabs(sum - volume) <= volume * tolerance;
}

static bool HasBounds(const RLMeshData& data, RLPoint3F min, RLPoint3F max)
{
    RLBoundingBox bounds = rlGetMeshDataBounds(data);
    return IsNear3D(bounds.Min, min) && IsNear3D(bounds.Max, max);
}

static void TestMeshData()
{
    RLMeshData data = rlNewMeshDataCube(RLVector3F{ 2, 3, 4 });
    Check(IsGoodMesh(data, 24, 0.0001f) && HasBounds(data, { -1, -1.5f, -2 }, { 1, 1.5f, 2 }), "rlNewMeshDataCube");
    rlDestroyMeshData(data);

    data = rlNewMeshDataSphere(2, 32, 64);
    Check(IsGoodMesh(data, 4.0f / 3 * RL_PI * 8, 0.01f) && HasBounds(data, { -2, -2, -2 }, { 2, 2, 2 }), "rlNewMeshDataSphere");
    rlDestroyMeshData(data);

    data = rlNewMeshDataCylinder(1, 1, 3, 64);
    bool isGood = IsGoodMesh(data, RL_PI * 3, 0.01f) && HasBounds(data, { -1, 0, -1 }, { 1, 3, 1 });
    rlDestroyMeshData(data);
    data = rlNewMeshDataCylinder(1, 0, 3, 64);
    isGood = isGood && IsGoodMesh(data, RL_PI, 0.01f);
    rlDestroyMeshData(data);
    data = rlNewMeshDataCylinder(0, 1, 3, 64);
    Check(isGood && IsGoodMesh(data, RL_PI, 0.01f), "rlNewMeshDataCylinder, also as a cone");
    rlDestroyMeshData(data);

    data = rlNewMeshDataTorus(3, 1, 32, 64);
    Check(IsGoodMesh(data, 2 * RL_PI * RL_PI * 3, 0.01f) && HasBounds(data, { -4, -1, -4 }, { 4, 1, 4 }), "rlNewMeshDataTorus");
    rlDestroyMeshData(data);

    data = rlNewMeshDataPlane(RLVector2F{ 4, 6 }, 2, 3);
    Check(IsGoodMesh(data, 0, 0) && HasBounds(data, { -2, 0, -3 }, { 2, 0, 3 }) && data.VertexCount == 12 && data.IndexCount == 36, "rlNewMeshDataPlane");
    rlDestroyMeshData(data);

    // Rises evenly to the right, so the normals are the same everywhere
    RLImage image = rlNewImage(6, 3, false, BLACK);
    for (uint32_t i = 0; i < 18; i++)
    {
        uint8_t height = (uint8_t)(i % 6 * 51);
        rlSetImagePixel(image, i % 6, i / 6, RLColor{ height, height, height, 255 });
    }
    data = rlNewMeshDataHeightmap(image, RLVector3F{ 10, 5, 4 });
    isGood = data.VertexCount == 18 && HasBounds(data, { -5, 0, -2 }, { 5, 5, 2 });
    for (uint32_t i = 0; i < data.VertexCount; i++)
        isGood = isGood && IsNear3D(data.Vertices[i].Normal, rlVector3FNormalize({ -0.5f, 1, 0 })) && fabsf(data.Vertices[i].Position.Y - (data.Vertices[i].Position.X + 5) / 2) < 0.001f;
    Check(isGood, "rlNewMeshDataHeightmap");
    rlDestroyMeshData(data);
    rlDestroyImage(image);

    RLImage small = rlNewImage(1, 5, false, BLACK);
    Check(!rlNewMeshDataHeightmap(small, RLVector3F{ 1, 1, 1 }).Vertices && !rlNewMeshDataHeightmap(RLImage{}, RLVector3F{ 1, 1, 1 }).Vertices
        && !rlNewMeshData(0, 3).Vertices && !rlNewMeshData(UINT32_MAX, 3).Vertices, "mesh data that is too small or too large");
    rlDestroyImage(small);

    data = rlNewMeshDataSphere(1, 0, 0);
    Check(data.VertexCount == 12 && rlGetMeshDataBounds(RLMeshData{}).Max == RLPoint3F{ 0, 0, 0 }, "the smallest sphere, and no bounds");

    data.Indices[4] = data.VertexCount;
    Check(!rlLoadMeshFromData(data).Mesh && !rlLoadMeshFromData(RLMeshData{}).Mesh, "wrong indices make no mesh");
    rlDestroyMeshData(data);
}

static RLMesh MakeMesh(RLMeshData data)
{
    RLMesh mesh = rlLoadMeshFromData(data);
    rlDestroyMeshData(data);
    return mesh;
}

static void TestMeshes()
{
    RLImage image = CreateFourColors();
    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    rlSetImagePixel(image, 1, 0, BLANK);
    RLTexture hole = rlLoadTextureFromImage(image);
    hole.Filter = RLTF_NEAREST;
    rlDestroyImage(image);

    // 20 pixels are one unit, and the origin is at 160, 100
    rlSetWindowSize(RLVector2F{ 320, 200 });
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;
    flat.Position = { 0, 0, 10 };

    RLMesh cube = MakeMesh(rlNewMeshDataCube(RLVector3F{ 2, 2, 2 }));
    RLMesh plane = MakeMesh(rlNewMeshDataPlane(RLVector2F{ 2, 2 }, 1, 1));
    RLMesh ball = MakeMesh(rlNewMeshDataSphere(1, 16, 32));
    Check(cube.Mesh && cube.VertexCount == 24 && cube.IndexCount == 36 && cube.Bounds.Max == RLPoint3F{ 1, 1, 1 }, "rlLoadMeshFromData");

    RLMaterial textured = RLMaterialDefault;
    textured.Texture = texture;
    RLMaterial red = RLMaterialDefault;
    red.Color = RED;

    // The texture is upright from all four sides
    int wrong = 0;
    for (int side = 0; side < 4; side++)
    {
        rlClearBackground(BLACK);
        rlDrawMesh(&cube, NULL, NULL);      // Not in 3D
        rlBeginCamera3D(flat);
        rlDrawMesh(cube, textured, rlMatrixRotateY(side * RL_PI / 2));
        rlEndCamera3D();
        RLImage screen = rlTakeScreenshot();
        wrong += At(screen, 142, 82) != RED || At(screen, 177, 82) != GREEN || At(screen, 142, 117) != BLUE || At(screen, 177, 117) != WHITE;
        wrong += At(screen, 138, 100) != BLACK || At(screen, 182, 100) != BLACK || At(screen, 160, 78) != BLACK || At(screen, 160, 122) != BLACK;
        rlDestroyImage(screen);
        rlEndFrame();
    }
    Check(wrong == 0, "rlDrawMesh with a texture");

    // Shapes, meshes and text in turn, which all need other buffers
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawCube(RLPoint3F{ -5, 0, 0 }, RLVector3F{ 2, 2, 2 }, GREEN);
    rlDrawMesh(&cube, &red, NULL);
    rlDrawCube(RLPoint3F{ 0, 0, 2 }, RLVector3F{ 1, 1, 1 }, BLUE);          // In front of the mesh
    rlDrawCube(RLPoint3F{ 0.5f, 0, -3 }, RLVector3F{ 2, 2, 2 }, YELLOW);    // Behind it
    RLMatrix transform = rlMatrixTranslate(5, 0, 0) * rlMatrixScale(1, 2, 1);
    rlBeginTransform3D(transform);
    rlDrawMesh(cube, red, rlMatrixTranslate(0, 1, 0));
    rlEndTransform3D();
    rlEndCamera3D();
    rlDrawRectangle(RLRectangle2F{ 0, 0, 10, 10 }, PURPLE);
    RLImage screen = rlTakeScreenshot();
    Check(At(screen, 60, 100) == GREEN && At(screen, 145, 100) == RED && At(screen, 160, 100) == BLUE && At(screen, 175, 100) == RED && At(screen, 187, 100) == YELLOW && At(screen, 5, 5) == PURPLE, "meshes between shapes");
    Check(At(screen, 260, 98) == RED && At(screen, 260, 22) == RED && At(screen, 260, 18) == BLACK && At(screen, 260, 102) == BLACK, "rlBeginTransform3D also moves meshes");
    rlDestroyImage(screen);
    rlEndFrame();

    // Mirrored, the outside is still what can be seen. A cube shows its far side otherwise.
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    RLMesh colored = {};
    {
        RLMeshData data = rlNewMeshDataCube(RLVector3F{ 2, 2, 2 });
        for (uint32_t i = 0; i < data.VertexCount; i++)
            data.Vertices[i].Color = data.Vertices[i].Normal.Z > 0 ? WHITE : BLUE;
        colored = MakeMesh(data);
    }
    rlDrawMesh(colored, red, rlMatrixTranslate(-4, 0, 0) * rlMatrixScale(-1, 1, 1));
    rlDrawMesh(colored, red, RLMatrix(RLMatrixIdentity));
    rlBeginTransform3D(rlMatrixScale(-1, 1, 1));
    rlDrawMesh(colored, red, rlMatrixTranslate(-4, 0, 0) * rlMatrixScale(1, -1, 1));
    rlEndTransform3D();
    screen = rlTakeScreenshot();
    Check(At(screen, 80, 100) == RED && At(screen, 160, 100) == RED && At(screen, 240, 100) == RED, "mirrored meshes, and colors of vertices");
    rlDestroyImage(screen);
    rlEndFrame();

    // A plane from below, and a hole in it
    flat.Position = { 0, -10, 0 };
    flat.Up = { 0, 0, 1 };
    RLMaterial leaf = RLMaterialDefault;
    leaf.Texture = hole;
    leaf.IsTwoSided = true;
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawMesh(plane, red, rlMatrixTranslate(-4, 0, 0));
    rlDrawMesh(plane, leaf, RLMatrix(RLMatrixIdentity));
    rlDrawCube(RLPoint3F{ 0, 3, 0 }, RLVector3F{ 1, 1, 1 }, PURPLE);
    screen = rlTakeScreenshot();
    int purples = 0, plain = 0, blacks = 0;
    for (float x : { 155.0f, 165.0f })
    {
        for (float y : { 95.0f, 105.0f })
        {
            purples += At(screen, x, y) == PURPLE;
            plain += At(screen, x, y) == RED || At(screen, x, y) == BLUE || At(screen, x, y) == WHITE;
        }
    }
    for (float x = 0; x < 320; x++)
        blacks += At(screen, x, 100) == RED && (x < 140 || x > 180);
    Check(purples == 1 && plain == 3 && blacks == 0, "one and two sided materials, and holes");
    rlDestroyImage(screen);
    rlEndFrame();
    flat.Position = { 0, 0, 10 };
    flat.Up = { 0, 0, 0 };

    // Without indices. The change in the middle of a frame is only for what is drawn after it.
    RLMeshData triangle = rlNewMeshData(3, 0);
    const RLPoint3F corners[3] = { { -1, -1, 0 }, { 1, -1, 0 }, { -1, 1, 0 } };
    for (int i = 0; i < 3; i++)
        triangle.Vertices[i] = RLVertex{ corners[i], { 0, 0, 1 }, { 0, 0 }, GREEN };
    RLMesh changing = rlLoadMeshFromData(triangle);
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawMesh(changing, RLMaterialDefault, rlMatrixTranslate(-4, 0, 0));
    for (int i = 0; i < 3; i++)
        triangle.Vertices[i].Color = YELLOW;
    bool isUpdated = rlUpdateMesh(changing, triangle.Vertices, 3, 0);
    rlDrawMesh(changing, RLMaterialDefault, RLMatrix(RLMatrixIdentity));
    triangle.Vertices[2].Position = { 1, 1, 0 };
    isUpdated = isUpdated && rlUpdateMesh(changing, triangle.Vertices + 2, 1, 2);
    rlDrawMesh(changing, RLMaterialDefault, rlMatrixTranslate(4, 0, 0));
    Check(isUpdated && !rlUpdateMesh(changing, triangle.Vertices, 3, 1) && !rlUpdateMesh(changing, triangle.Vertices, 1, UINT32_MAX) && !rlUpdateMesh(changing, NULL, 3, 0) && !rlUpdateMesh(RLMesh{}, triangle.Vertices, 3, 0), "rlUpdateMesh only within the mesh");
    rlDestroyMesh(changing);        // Still has to be drawn
    screen = rlTakeScreenshot();
    Check(At(screen, 67, 113) == GREEN && At(screen, 95, 85) == BLACK && At(screen, 147, 113) == YELLOW && At(screen, 175, 85) == BLACK && At(screen, 253, 113) == YELLOW && At(screen, 227, 85) == BLACK && At(screen, 256, 90) == YELLOW && At(screen, 257, 107) == YELLOW, "a mesh that changes and is destroyed in one frame");
    rlDestroyImage(screen);
    rlEndFrame();
    rlDestroyMeshData(triangle);

    // Small cubes on a grid, all in one call
    static RLMatrix places[32 * 20];
    for (int i = 0; i < 32 * 20; i++)
        places[i] = rlMatrixTranslate((i % 32 - 15.5f) * 0.5f, (i / 32 - 9.5f) * 0.5f, 0) * rlMatrixScale(0.1f, 0.1f, 0.1f);
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawMeshInstanced(cube, red, places, 32 * 20);
    rlDrawMeshInstanced(&ball, NULL, NULL, 5);
    rlDrawMeshInstanced(cube, red, places, 0);
    screen = rlTakeScreenshot();
    wrong = 0;
    for (int i = 0; i < 32 * 20; i++)
        wrong += At(screen, i % 32 * 10 + 5.0f, i / 32 * 10 + 5.0f) != RED || At(screen, i % 32 * 10.0f, i / 32 * 10.0f) != BLACK;
    Check(wrong == 0, "rlDrawMeshInstanced");
    rlDestroyImage(screen);
    rlEndFrame();

    // A mesh looks the same as the shape, also in a target with multisampling
    RLRenderTarget target = rlCreateRenderTargetMultisampled(320, 200, 4);
    RLImage pictures[2] = {};
    flat.Projection = RLCP_PERSPECTIVE;
    flat.FieldOfView = 45;
    flat.Position = { 3, 4, 5 };
    for (int i = 0; i < 2; i++)
    {
        rlBeginRenderTarget(target);
        rlClearBackground(BLACK);
        rlBeginCamera3D(flat);
        rlBeginTransform3D(rlMatrixRotateY(0.3f));
        if (i == 0)
            rlDrawMesh(&cube, &red, NULL);
        else
            rlDrawCube(RLPoint3F{ 0, 0, 0 }, RLVector3F{ 2, 2, 2 }, RED);
        rlEndTransform3D();
        rlEndCamera3D();
        rlEndRenderTarget();
        pictures[i] = rlLoadImageFromTexture(target.Texture);
        rlEndFrame();
    }
    int different = 0, reds = 0;
    for (uint32_t i = 0; i < 320 * 200; i++)
    {
        RLColor a = rlGetImagePixel(pictures[0], i % 320, i / 320), b = rlGetImagePixel(pictures[1], i % 320, i / 320);
        different += !IsNear(a, b, 2);
        reds += a == RED;
    }
    printf("     %d red pixels, %d are different\n", reds, different);
    Check(reds > 1000 && different < 20, "a mesh in a render target looks like the shape");
    rlDestroyImage(pictures[0]);
    rlDestroyImage(pictures[1]);
    rlDestroyRenderTarget(target);

    // Nothing to draw with
    rlBeginCamera3D(flat);
    rlDrawMesh(RLMesh{}, red, RLMatrix(RLMatrixIdentity));
    rlEndFrame();
    rlDestroyMesh(RLMesh{});

    rlDestroyMesh(cube);
    rlDestroyMesh(plane);
    rlDestroyMesh(ball);
    rlDestroyMesh(colored);
    rlDestroyTexture(texture);
    rlDestroyTexture(hole);
}

static void TestMeshRays()
{
    SDL_srand(2);
    auto random = []() { return SDL_randf() * 8 - 4; };

    RLMeshData cube = rlNewMeshDataCube(RLVector3F{ 1, 1, 1 });
    RLMeshData ball = rlNewMeshDataSphere(1, 24, 48);
    RLBoundingBox box = { { -0.5f, 0.5f, -1 }, { 1.5f, 1.5f, 3 } };
    RLMatrix boxTransform = rlMatrixTranslate(0.5f, 1, 1) * rlMatrixScale(2, 1, 4);

    int wrong = 0, boxHits = 0, turnedHits = 0;
    for (int i = 0; i < 3000; i++)
    {
        RLRay ray = { { random(), random(), random() }, { random(), random(), random() } };
        RLRayCollision expected = rlGetRayCollisionBox(ray, box);
        RLRayCollision result = rlGetRayCollisionMesh(ray, cube, boxTransform);
        boxHits += expected.Hit;
        wrong += expected.Hit != result.Hit || (result.Hit && (!IsNear3D(expected.Point, result.Point, 0.01f) || !IsNear3D(expected.Normal, result.Normal) || fabsf(expected.Distance - result.Distance) > 0.01f));

        // Turned and stretched, against all triangles after they were moved
        if (i >= 300)
            continue;
        RLMatrix transform = rlMatrixTranslate(random() / 4, random() / 4, 0) * rlMatrixRotateX(random()) * rlMatrixScale(1, 3, -0.5f) * rlMatrixRotateY(random());
        ray.Direction = RLVector3F{ random(), random(), random() } / 4 - ray.Position;
        RLRayCollision nearest = {};
        for (uint32_t k = 0; k < ball.IndexCount; k += 3)
        {
            RLPoint3F p[3];
            for (int corner = 0; corner < 3; corner++)
                p[corner] = rlVector3FTransform(ball.Vertices[ball.Indices[k + corner]].Position, transform);
            RLRayCollision collision = rlGetRayCollisionTriangle(ray, p[0], p[1], p[2]);
            if (collision.Hit && (!nearest.Hit || collision.Distance < nearest.Distance))
                nearest = collision;
        }
        result = rlGetRayCollisionMesh(ray, ball, transform);
        turnedHits += nearest.Hit;
        wrong += nearest.Hit != result.Hit || (result.Hit && (!IsNear3D(nearest.Point, result.Point, 0.01f) || !IsNear3D(nearest.Normal, result.Normal, 0.02f)));
    }
    printf("     %d and %d hits, %d wrong\n", boxHits, turnedHits, wrong);
    Check(wrong == 0 && boxHits > 200 && turnedHits > 20, "rlGetRayCollisionMesh");

    RLRay down = { { 0, 5, 0 }, { 0, -1, 0 } };
    Check(rlGetRayCollisionMesh(down, cube, NULL).Distance == 4.5f && !rlGetRayCollisionMesh(down, cube, rlMatrixScale(0, 1, 1)).Hit && !rlGetRayCollisionMesh(down, RLMeshData{}, NULL).Hit
        && !rlGetRayCollisionMesh(RLRay{ { 0, 0, 0 }, { 0, 0, 0 } }, cube, NULL).Hit, "a ray and a mesh without a transform, or without a size");

    rlDestroyMeshData(cube);
    rlDestroyMeshData(ball);
}

// The same as the shader does, but written from the description of the lights
static RLColor GetLitColor(const RLLight* lights, int count, RLVector3F ambient, const RLMaterial& material, RLPoint3F point, RLVector3F normal, RLVector3F toViewer)
{
    RLVector3F light = ambient, highlight = { 0, 0, 0 };
    for (int i = 0; i < count; i++)
    {
        RLVector3F color = RLVector3F{ lights[i].Color.R / 255.0f, lights[i].Color.G / 255.0f, lights[i].Color.B / 255.0f } * lights[i].Brightness;
        RLVector3F direction = rlVector3FNormalize(lights[i].Direction);
        RLVector3F toLight = -direction;
        if (lights[i].Type != RLLT_DIRECTIONAL_LIGHT)
        {
            toLight = rlVector3FNormalize(lights[i].Position - point);
            float reach = fminf(rlVector3FDistance(lights[i].Position, point) / lights[i].Range, 1);
            color = color * ((1 - reach * reach) * (1 - reach * reach));
        }
        if (lights[i].Type == RLLT_SPOT_LIGHT)
        {
            float outer = cosf(lights[i].Angle / 2 * RL_DEG2RAD), inner = cosf(lights[i].Angle / 2 * 0.8f * RL_DEG2RAD);
            color = color * fminf(fmaxf((rlVector3FDot(-toLight, direction) - outer) / (inner - outer), 0), 1);
        }

        float facing = fmaxf(rlVector3FDot(normal, toLight), 0);
        light = light + color * facing;
        float mirrored = fmaxf(rlVector3FDot(normal, rlVector3FNormalize(toLight + toViewer)), 0);
        highlight = highlight + color * (fminf(facing * 8, 1) * material.Shininess * powf(mirrored, powf(2, 1 + material.Shininess * 9)));
    }

    auto toByte = [](float value) { return (unsigned char)(fminf(fmaxf(value, 0), 1) * 255 + 0.5f); };
    return RLColor{ toByte(light.X * material.Color.R / 255 + highlight.X + material.Emission.R / 255.0f), toByte(light.Y * material.Color.G / 255 + highlight.Y + material.Emission.G / 255.0f),
        toByte(light.Z * material.Color.B / 255 + highlight.Z + material.Emission.B / 255.0f), 255 };
}

static void TestLights()
{
    RLLight sun = rlMakeDirectionalLight(RLVector3F{ 0, 0, -2 }, WHITE);
    RLLight lamp = rlMakePointLight(RLPoint3F{ 1, 2, 3 }, 8, RED);
    RLLight spot = rlMakeSpotLight(RLPoint3F{ 1, 2, 3 }, RLVector3F{ 0, -1, 0 }, 9, 30, BLUE);
    Check(sun.Type == RLLT_DIRECTIONAL_LIGHT && sun.Brightness == 1 && sun.Direction.Z == -2 && lamp.Type == RLLT_POINT_LIGHT && lamp.Range == 8 && lamp.Position.Y == 2 && lamp.Color == RED
        && spot.Type == RLLT_SPOT_LIGHT && spot.Angle == 30 && spot.Range == 9 && spot.Direction.Y == -1 && spot.Brightness == 1, "rlMakeDirectionalLight, rlMakePointLight and rlMakeSpotLight");

    rlSetWindowSize(RLVector2F{ 320, 200 });
    RLMesh ball = MakeMesh(rlNewMeshDataSphere(1, 96, 192));
    RLMesh plane = MakeMesh(rlNewMeshDataPlane(RLVector2F{ 2, 2 }, 1, 1));

    // Every pixel of a ball against the formula. It is stretched, mirrored and turned, with both kinds of cameras.
    RLLight lights[4] = { rlMakeDirectionalLight(RLVector3F{ -1, -2, -1 }, RLColor{ 200, 180, 120, 255 }), rlMakePointLight(RLPoint3F{ -2, 0.5f, 2 }, 4, SKYBLUE),
        rlMakeSpotLight(RLPoint3F{ 1, 0, 4 }, RLVector3F{ -0.1f, 0, -1 }, 8, 25, GREEN), rlMakePointLight(RLPoint3F{ 0, -3, 0 }, 5, RED) };
    lights[1].Brightness = 1.5f;
    lights[3].Brightness = 0.5f;
    int most = 0, wrong = 0, compared = 0;
    for (int view = 0; view < 8; view++)
    {
        RLCamera3D camera = {};
        camera.Position = { (view % 4 - 1.5f) * 2, view - 3.5f, 5 };
        camera.FieldOfView = view % 2 ? 4.0f : 40.0f;
        camera.Projection = view % 2 ? RLCP_ORTHOGRAPHIC : RLCP_PERSPECTIVE;

        RLMaterial material = RLMaterialDefault;
        material.Color = RLColor{ 220, 160, 200, 255 };
        material.Shininess = view / 7.0f;
        material.Emission = view > 4 ? RLColor{ 20, 0, 40, 0 } : BLANK;
        RLMatrix transform = rlMatrixTranslate(0.2f, 0, 0) * rlMatrixRotateZ((float)view) * rlMatrixScale(view > 3 ? -1.0f : 1.0f, view > 1 ? 0.6f : 1.0f, 1.2f);
        RLMatrix inverse;
        rlMatrixInvert(transform, inverse);

        rlClearBackground(BLACK);
        rlBeginLights(lights, 4, RLColor{ 30, 40, 50, 255 });
        rlBeginCamera3D(camera);
        rlDrawMesh(ball, material, transform);
        rlEndCamera3D();
        RLImage screen = rlTakeScreenshot();
        for (int i = 0; i < 320 * 200; i += 7)
        {
            RLRay ray = rlGetScreenToWorldRay(RLPoint2F{ i % 320 + 0.5f, i / 320 + 0.5f }, camera);
            RLRay local = { rlVector3FTransform(ray.Position, inverse), {} };
            local.Direction = rlVector3FTransform(ray.Position + ray.Direction, inverse) - local.Position;
            RLRayCollision hit = rlGetRayCollisionSphere(local, { 0, 0, 0 }, 1);

            // Not at the edge, where the ball is not really round
            if (!hit.Hit || rlVector3FDot(hit.Normal, -rlVector3FNormalize(local.Direction)) < 0.25f)
                continue;

            RLVector3F n = hit.Point;
            const float* m = inverse.M;
            RLVector3F normal = rlVector3FNormalize({ m[0] * n.X + m[1] * n.Y + m[2] * n.Z, m[4] * n.X + m[5] * n.Y + m[6] * n.Z, m[8] * n.X + m[9] * n.Y + m[10] * n.Z });
            RLColor expected = GetLitColor(lights, 4, RLVector3F{ 30, 40, 50 } / 255, material, rlVector3FTransform(hit.Point, transform), normal, -rlVector3FNormalize(ray.Direction));
            RLColor color = At(screen, i % 320 + 0.5f, i / 320 + 0.5f);
            int difference = SDL_max(SDL_abs(color.R - expected.R), SDL_max(SDL_abs(color.G - expected.G), SDL_abs(color.B - expected.B)));
            most = SDL_max(most, difference);
            wrong += difference > 3;
            compared++;
        }
        rlDestroyImage(screen);
        rlEndFrame();
    }
    printf("     %d pixels of lit balls, %d are wrong, the largest difference is %d\n", compared, wrong, most);
    Check(compared > 3000 && wrong <= compared / 500, "lit meshes look like the formula");

    // 20 pixels are one unit, and the origin is at 160, 100. The planes face the camera.
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;
    flat.Position = { 0, 0, 10 };
    const RLMatrix upright = rlMatrixRotateX(RL_PI / 2);
    const RLMatrix places[5] = { rlMatrixTranslate(-6, 0, 0) * upright, rlMatrixTranslate(-3, 0, 0) * upright, upright, rlMatrixTranslate(3, 0, 0) * upright, rlMatrixTranslate(6, 0, 0) * upright };
    RLMaterial plain = RLMaterialDefault;
    plain.Color = RLColor{ 200, 100, 50, 255 };
    RLMaterial leaf = plain;
    leaf.IsTwoSided = true;
    const RLColor dark = { 51, 51, 51, 255 };       // A fifth

    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlBeginLights(nullptr, 0, dark);
    rlDrawMesh(plane, plain, places[0]);
    rlDrawRectangle(RLRectangle2F{ -7, 2, 2, 2 }, plain.Color);     // Shapes have plain colors
    rlBeginLights(&sun, 1, dark);
    rlDrawMesh(plane, plain, places[1]);
    sun.Direction = { 0, 0, 1 };                                    // From behind
    rlBeginLights(&sun, 1, dark);
    rlDrawMesh(plane, leaf, places[2]);
    rlDrawMesh(plane, leaf, rlMatrixTranslate(0, 3, 0) * rlMatrixRotateY(RL_PI) * upright);
    sun.Direction = { 0, 0, -1 };
    rlBeginLights(&sun, 1, BLACK);
    rlDrawMesh(plane, leaf, places[3] * rlMatrixRotateX(RL_PI));    // The back is lit too
    rlEndLights();
    rlDrawMesh(plane, plain, places[4]);
    rlEndCamera3D();
    RLImage screen = rlTakeScreenshot();
    Check(IsNear(At(screen, 40, 100), RLColor{ 40, 20, 10, 255 }, 1) && At(screen, 40, 40) == plain.Color, "only the light that is everywhere, and shapes without light");
    Check(IsNear(At(screen, 100, 100), RLColor{ 240, 120, 60, 255 }, 1) && At(screen, 280, 100) == plain.Color, "rlBeginLights replaces the lights, and rlEndLights ends them");
    Check(IsNear(At(screen, 160, 100), RLColor{ 40, 20, 10, 255 }, 1) && IsNear(At(screen, 160, 40), RLColor{ 40, 20, 10, 255 }, 1) && IsNear(At(screen, 220, 100), plain.Color, 1), "both sides of a leaf");
    rlDestroyImage(screen);
    rlEndFrame();

    // Lights that are off or incomplete do not use up a place, and there can be too many
    RLLight many[30];
    for (int i = 0; i < 30; i++)
    {
        many[i] = rlMakeDirectionalLight(RLVector3F{ 0, 0, -1 }, RLColor{ 10, 10, 10, 255 });
        if (i == 0)
            many[i].Brightness = 0;
        if (i == 1)
            many[i].Direction = { 0, 0, 0 };
        if (i == 2)
            many[i] = rlMakePointLight(RLPoint3F{ 0, 0, 1 }, 0, WHITE);
        if (i == 3)
            many[i] = rlMakeSpotLight(RLPoint3F{ 0, 0, 1 }, RLVector3F{ 0, 0, -1 }, 5, 0, BLACK);
    }
    RLMaterial glass = RLMaterialDefault;
    glass.Color = RLColor{ 255, 255, 255, 128 };
    glass.Emission = RLColor{ 100, 0, 0, 255 };
    rlClearBackground(BLUE);
    rlBeginCamera3D(flat);
    rlBeginLights(many + 4, 26, BLACK);
    rlDrawMesh(plane, RLMaterialDefault, places[0]);
    rlBeginLights(many, 14, BLACK);
    rlDrawMesh(plane, RLMaterialDefault, places[1]);
    rlBeginLights(nullptr, 5, dark);
    rlDrawMesh(plane, glass, places[2]);
    screen = rlTakeScreenshot();
    Check(IsNear(At(screen, 40, 100), RLColor{ 160, 160, 160, 255 }, 2) && IsNear(At(screen, 100, 100), RLColor{ 100, 100, 100, 255 }, 2), "at most RL_MAX_LIGHTS, without those that are off");
    Check(IsNear(At(screen, 160, 100), RLColor{ 76, (unsigned char)(26 + BLUE.G * 127 / 255), (unsigned char)(26 + BLUE.B * 127 / 255), 255 }, 2), "light on something that is half transparent");
    rlDestroyImage(screen);

    // After the screenshot the lights are still there, after the frame they are not. A render target begins without them.
    rlDrawMesh(plane, RLMaterialDefault, places[3]);
    RLRenderTarget target = rlCreateRenderTargetMultisampled(320, 200, 4);
    rlBeginRenderTarget(target);
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawMesh(plane, plain, places[1]);
    rlBeginLights(&sun, 1, dark);
    rlDrawMesh(plane, plain, places[2]);
    rlEndRenderTarget();
    rlDrawMesh(plane, RLMaterialDefault, places[4]);
    screen = rlTakeScreenshot();
    RLImage picture = rlLoadImageFromTexture(target.Texture);
    Check(IsNear(At(screen, 220, 100), dark, 1) && IsNear(At(screen, 280, 100), dark, 1), "lights go on after a screenshot and a render target");
    Check(rlGetImagePixel(picture, 100, 100) == plain.Color && IsNear(rlGetImagePixel(picture, 160, 100), RLColor{ 240, 120, 60, 255 }, 1), "lights in a render target");
    rlDestroyImage(screen);
    rlDestroyImage(picture);
    rlDestroyRenderTarget(target);
    rlEndFrame();

    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawMesh(plane, plain, places[2]);
    screen = rlTakeScreenshot();
    Check(At(screen, 160, 100) == plain.Color, "lights end with the frame");
    rlDestroyImage(screen);
    rlEndFrame();

    rlDestroyMesh(ball);
    rlDestroyMesh(plane);
}

static RLModelData LoadModelText(const std::string& text)
{
    return rlLoadModelDataFromMemory(text.c_str(), text.size());
}

static void TestObjLoading()
{
    // A square, a triangle that counts from the end, and faces that are damaged. Lines can end in both ways.
    RLModelData model = LoadModelText("# comment\r\nv 0 0 0\r\nv 1 0 0\nv 1 1 0 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0.25\nvn 0 0 2\n"
        "f 1/1/1 2/2/1 3/2/1 4/1/1\nusemtl other\n  f -4 -3 -2  \nf 1 2\nf 1 2 99\nf 1 2 x\nf 0 1 2\nf\n");
    Check(model.PartCount == 2 && model.MeshCount == 2 && model.MaterialCount == 2 && model.ImageCount == 0 && model.Materials[0].Image == -1, "OBJ with two materials");
    if (model.PartCount == 2)
    {
        RLMeshData square = model.Meshes[0], triangle = model.Meshes[1];
        Check(square.VertexCount == 4 && square.IndexCount == 6 && square.Vertices[0].Normal == RLVector3F{ 0, 0, 1 } && square.Vertices[1].TexCoord == RLVector2F{ 1, 0.75f }
            && square.Vertices[2].Color == RLColor{ 255, 0, 0, 255 } && square.Vertices[0].Color == WHITE, "an OBJ polygon with shared vertices");
        Check(triangle.IndexCount == 3 && triangle.Vertices[triangle.Indices[2]].Position == RLPoint3F{ 1, 1, 0 } && triangle.Vertices[0].Normal == RLVector3F{ 0, 0, 1 }, "an OBJ triangle without normals, and damaged ones");
    }
    rlDestroyModelData(model);

    // Materials are in another file, which names a third one
    const std::string objPath = TestPath("\xC3\xA9.obj"), mtlPath = TestPath(" \xC3\xA9.mtl"), imagePath = TestPath(" a.png");
    const std::string mtl = "newmtl glass\nKd 1 0.5 0\nd 0.5\nNs 500\nKe 0 0 1\nnewmtl picture\nmap_Kd -s 1 1 1 -clamp on " + imagePath + "\n";
    const std::string obj = "mtllib " + mtlPath + "\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl glass\nf 1 2 3\nusemtl picture\nf 1 2 3\nusemtl missing\nf 1 2 3\n";
    RLImage image = rlNewImage(3, 2, false, GREEN);
    rlSaveImage(image, imagePath.c_str());
    rlDestroyImage(image);
    SDL_SaveFile(objPath.c_str(), obj.c_str(), obj.size());
    SDL_SaveFile(mtlPath.c_str(), mtl.c_str(), mtl.size());
    model = rlLoadModelData(objPath.c_str());
    Check(model.PartCount == 3 && model.ImageCount == 1 && model.Images[0].Width == 3 && model.Materials[1].Image == 0 && model.Materials[2].Image == -1, "OBJ with an MTL file and a texture");
    if (model.PartCount == 3)
    {
        const RLMaterial& glass = model.Materials[0].Material;
        Check(glass.Color == RLColor{ 255, 128, 0, 128 } && glass.Shininess == 0.5f && glass.Emission.B == 255 && model.Parts[2].Material == 0 && model.Parts[0].Material == 1, "MTL settings, and transparent parts last");
    }
    rlDestroyModelData(model);
    SDL_RemovePath(imagePath.c_str());
    model = rlLoadModelData(objPath.c_str());
    Check(model.PartCount == 3 && model.ImageCount == 0 && model.Materials[1].Image == -1, "a texture that is missing is not a failure");
    rlDestroyModelData(model);
    SDL_RemovePath(objPath.c_str());
    SDL_RemovePath(mtlPath.c_str());

    Check(!LoadModelText("").Parts && !LoadModelText("v 1 2 3\n").Parts && !LoadModelText("this is not a model").Parts && !LoadModelText("{ \"asset\": 1").Parts && !LoadModelText("glTF").Parts
        && !rlLoadModelDataFromMemory(nullptr, 5).Parts && !rlLoadModelData(nullptr).Parts && !rlLoadModel("this file does not exist.glb").Parts, "files that are not a model");
}

static std::string ToBase64(const void* data, size_t size)
{
    const char* letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const unsigned char* bytes = (const unsigned char*)data;
    std::string text;
    for (size_t i = 0; i < size; i += 3)
    {
        unsigned value = bytes[i] << 16 | (i + 1 < size ? bytes[i + 1] << 8 : 0) | (i + 2 < size ? bytes[i + 2] : 0);
        for (int k = 0; k < 4; k++)
            text += i + k > size ? '=' : letters[value >> (18 - k * 6) & 63];
    }
    return text;
}

// One buffer with 5 positions, 5 normals, and the indices of a strip and a fan.
static std::string MakeGltf(const std::string& materials, const std::string& nodes, const std::string& extra = "")
{
    struct
    {
        float Positions[15] = { 0, 0, 0,  1, 0, 0,  0, 1, 0,  1, 1, 0,  0, 2, 0 };
        float Normals[15] = { 0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1 };
        unsigned short Strip[5] = { 0, 1, 2, 3, 4 };
        unsigned short Fan[4] = { 0, 1, 3, 2 };
        unsigned short Unused = 0;
        unsigned char Joints[20] = { 0, 0, 0, 0,  0, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0 };
        float Weights[20] = { 1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0 };

        // Two keys of an animation
        float Times[2] = { 0, 2 };
        float Moves[6] = { 3, 0, 0,  5, 0, 0 };
        float Turns[8] = { 0, 0, 0, 1,  0, 0, 1, 0 };
    }buffer;
    static_assert(sizeof(buffer) == 304, "no gaps");

    return "{\"asset\":{\"version\":\"2.0\"}," + extra + "\"buffers\":[{\"byteLength\":304,\"uri\":\"data:application/octet-stream;base64," + ToBase64(&buffer, sizeof(buffer)) + "\"}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":120},{\"buffer\":0,\"byteOffset\":120,\"byteLength\":20},{\"buffer\":0,\"byteOffset\":140,\"byteLength\":100},{\"buffer\":0,\"byteOffset\":240,\"byteLength\":64}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":5,\"type\":\"VEC3\"},{\"bufferView\":0,\"byteOffset\":60,\"componentType\":5126,\"count\":5,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5123,\"count\":5,\"type\":\"SCALAR\"},{\"bufferView\":1,\"byteOffset\":10,\"componentType\":5123,\"count\":4,\"type\":\"SCALAR\"},"
        "{\"bufferView\":2,\"componentType\":5121,\"count\":5,\"type\":\"VEC4\"},{\"bufferView\":2,\"byteOffset\":20,\"componentType\":5126,\"count\":5,\"type\":\"VEC4\"},"
        "{\"bufferView\":3,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[0],\"max\":[2]},{\"bufferView\":3,\"byteOffset\":8,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"},"
        "{\"bufferView\":3,\"byteOffset\":32,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"}],"
        "\"materials\":[" + materials + "],\"meshes\":["
        "{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1},\"indices\":2,\"mode\":5,\"material\":0}]},"
        "{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":3,\"mode\":6}]},"
        "{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"JOINTS_0\":4,\"WEIGHTS_0\":5},\"indices\":2,\"mode\":5}]}],"
        "\"nodes\":[" + nodes + "],\"scenes\":[{\"nodes\":[0]}]}";
}

static void TestGltfLoading()
{
    // The parent moves and scales. The strip is used twice, and node 4 is not in the scene.
    const std::string glass = "{\"alphaMode\":\"BLEND\",\"doubleSided\":true,\"emissiveFactor\":[0,1,0],\"pbrMetallicRoughness\":{\"baseColorFactor\":[1,0.2140411,0,0.5],\"roughnessFactor\":0.5}}";
    const std::string nodes = "{\"translation\":[10,0,0],\"scale\":[2,2,2],\"children\":[1,2,3]},{\"mesh\":0,\"translation\":[0,1,0]},{\"mesh\":1},{\"mesh\":0},{\"mesh\":1}";
    RLModelData model = LoadModelText(MakeGltf(glass, nodes));
    Check(model.PartCount == 3 && model.MeshCount == 2 && model.MaterialCount == 2, "glTF with a mesh that is used twice");
    if (model.PartCount == 3)
    {
        const RLMaterial& material = model.Materials[0].Material;
        Check(IsNear(material.Color, RLColor{ 255, 127, 0, 128 }, 1) && material.IsTwoSided && material.Shininess == 0.25f && material.Emission.G == 255 && material.Emission.R == 0 && model.Materials[1].Material.Color == WHITE, "glTF materials");
        Check(model.Parts[0].Material == 1 && model.Parts[1].Material == 0 && model.Parts[1].Mesh == model.Parts[2].Mesh && IsNear3D(rlVector3FTransform(RLPoint3F{ 1, 0, 0 }, model.Parts[1].Transform), { 12, 2, 0 }), "glTF places, and transparent parts last");

        // All triangles have to face the same way
        bool isFacing = true;
        float area = 0;
        for (uint32_t i = 0; i < 2; i++)
        {
            RLMeshData mesh = model.Meshes[i];
            uint32_t count = mesh.Indices ? mesh.IndexCount : mesh.VertexCount;
            for (uint32_t k = 0; k < count; k += 3)
            {
                const RLVertex& a = mesh.Vertices[mesh.Indices ? mesh.Indices[k] : k];
                const RLVertex& b = mesh.Vertices[mesh.Indices ? mesh.Indices[k + 1] : k + 1];
                const RLVertex& c = mesh.Vertices[mesh.Indices ? mesh.Indices[k + 2] : k + 2];
                RLVector3F cross = rlVector3FCross(b.Position - a.Position, c.Position - a.Position);
                isFacing = isFacing && cross.Z > 0 && a.Normal == RLVector3F{ 0, 0, 1 } && c.Normal == RLVector3F{ 0, 0, 1 };
                area += cross.Z / 2;
            }
        }
        Check(isFacing && fabsf(area - 2.5f) < 0.001f, "glTF strips, fans and missing normals");
    }
    rlDestroyModelData(model);

    // The upper joint is moved to the right, and the place of the character itself does not count
    model = LoadModelText(MakeGltf("{}", "{\"children\":[1,2]},{\"mesh\":2,\"skin\":0,\"translation\":[50,0,0]},{\"children\":[3]},{\"translation\":[3,0,0]}", "\"skins\":[{\"joints\":[2,3]}],"));
    RLMeshData bent = rlNewMeshDataFromPose(&model, 0, NULL);
    Check(model.PartCount == 1 && model.BoneCount == 4 && model.SkinCount == 1 && model.Parts[0].Skin == 0 && bent.Vertices && bent.Vertices[1].Position == RLPoint3F{ 1, 0, 0 } && bent.Vertices[3].Position == RLPoint3F{ 4, 1, 0 }, "a glTF character");
    rlDestroyMeshData(bent);
    rlDestroyModelData(model);

    // The same picture for materials that use its alpha in different ways
    RLImage image = rlNewImage(2, 1, true, RLColor{ 10, 20, 30, 100 });
    rlSetImagePixel(image, 1, 0, RLColor{ 10, 20, 30, 200 });
    const std::string imagePath = TestPath("\xC3\xA9 a.png"), modelPath = TestPath("\xC3\xA9.gltf");
    rlSaveImage(image, imagePath.c_str());
    rlDestroyImage(image);
    size_t fileSize = 0;
    void* file = SDL_LoadFile(imagePath.c_str(), &fileSize);
    const std::string inside = "data:image/png;base64," + ToBase64(file, fileSize);
    SDL_free(file);

    const std::string texture = "\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}";
    const std::string three = "{" + texture + ",{\"alphaMode\":\"MASK\"," + texture + ",{\"alphaMode\":\"BLEND\"," + texture + ",{\"alphaMode\":\"BLEND\"," + texture;
    std::string escaped = imagePath;
    for (size_t space; (space = escaped.find(' ')) != std::string::npos;)
        escaped.replace(space, 1, "%20");
    for (const std::string& uri : { inside, escaped })
    {
        const std::string text = MakeGltf(three, "{\"mesh\":0}", "\"images\":[{\"uri\":\"" + uri + "\"}],\"samplers\":[{\"magFilter\":9728,\"wrapS\":33071}],\"textures\":[{\"source\":0,\"sampler\":0}],");
        SDL_SaveFile(modelPath.c_str(), text.c_str(), text.size());
        model = rlLoadModelData(modelPath.c_str());
        bool isGood = model.PartCount == 1 && model.ImageCount == 3 && model.Materials[3].Image == 2 && model.Materials[0].Material.Texture.Filter == RLTF_NEAREST && model.Materials[0].Material.Texture.Wrap == RLTW_CLAMP;
        Check(isGood && rlGetImagePixel(model.Images[0], 0, 0).A == 255 && rlGetImagePixel(model.Images[1], 0, 0).A == 0 && rlGetImagePixel(model.Images[1], 1, 0).A == 255 && rlGetImagePixel(model.Images[2], 0, 0) == RLColor{ 10, 20, 30, 100 },
            uri == inside ? "glTF with a texture inside, and what its alpha means" : "glTF with a texture in another file");
        rlDestroyModelData(model);
    }
    SDL_RemovePath(imagePath.c_str());
    SDL_RemovePath(modelPath.c_str());

    std::string broken = MakeGltf("{}", "{\"mesh\":0}");
    broken.replace(broken.find("\"count\":5"), 9, "\"count\":9999");
    Check(!LoadModelText(broken).Parts && !LoadModelText(MakeGltf("{}", "{}")).Parts && !LoadModelText(MakeGltf("{}", "{\"mesh\":7}")).Parts
        && !LoadModelText(MakeGltf("{}", "{\"mesh\":0}", "\"extensionsRequired\":[\"KHR_draco_mesh_compression\"],")).Parts, "glTF files that are damaged or compressed");
}

template <typename T> static T* MakeArray(std::initializer_list<T> items)
{
    T* array = (T*)rlMemAlloc(items.size() * sizeof(T));
    size_t count = 0;
    for (const T& item : items)
        array[count++] = item;
    return array;
}

static void TestModels()
{
    // 20 pixels are one unit, and the origin is at 160, 100
    rlSetWindowSize(RLVector2F{ 320, 200 });
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;
    flat.Position = { 0, 0, 10 };

    // Two cubes of one mesh. The texture of the second has a hole, and it is only seen from the front.
    RLImage holes = CreateFourColors();
    rlSetImagePixel(holes, 1, 0, BLANK);
    RLMaterialData red = { RLMaterialDefault, -1 }, picture = { RLMaterialDefault, 0 };
    red.Material.Color = RED;
    picture.Material.Texture.Filter = RLTF_NEAREST;
    RLModelData data = {};
    data.Meshes = MakeArray({ rlNewMeshDataCube(RLVector3F{ 2, 2, 2 }) });
    data.Materials = MakeArray({ red, picture });
    data.Images = MakeArray({ holes });
    data.Parts = MakeArray({ RLModelPart{ 0, 0, rlMatrixTranslate(-3, 0, 0) }, RLModelPart{ 0, 1, rlMatrixTranslate(3, 1, 0) * rlMatrixScale(1, 2, 1) } });
    data.MeshCount = data.ImageCount = 1;
    data.MaterialCount = data.PartCount = 2;

    RLModel model = rlLoadModelFromData(data);
    Check(model.PartCount == 2 && model.MeshCount == 1 && model.MaterialCount == 2 && model.TextureCount == 1 && model.Materials[1].Texture.Texture == model.Textures[0].Texture && !model.Materials[0].Texture.Texture, "rlLoadModelFromData");
    Check(IsNear3D(model.Bounds.Min, { -4, -1, -1 }) && IsNear3D(model.Bounds.Max, { 4, 3, 1 }), "the bounds of a model");

    rlClearBackground(BLACK);
    rlDrawModel(&model, NULL, WHITE);       // Not in 3D
    rlBeginCamera3D(flat);
    rlDrawModel(&model, NULL, WHITE);
    rlDrawCube(RLPoint3F{ 3, 1, -4 }, RLVector3F{ 3, 5, 1 }, PURPLE);
    rlDrawModel(model, rlMatrixTranslate(0, -3.5f, 0) * rlMatrixScale(0.5f, 0.5f, 0.5f), RLColor{ 128, 255, 255, 255 });
    RLImage screen = rlTakeScreenshot();
    Check(At(screen, 100, 100) == RED && At(screen, 205, 50) == RED && At(screen, 205, 90) == BLUE && At(screen, 235, 90) == WHITE, "rlDrawModel");
    Check(At(screen, 235, 50) == PURPLE, "a hole in a texture shows what is behind it, without IsTwoSided");
    Check(IsNear(At(screen, 130, 170), rlColorTint(RED, RLColor{ 128, 255, 255, 255 }), 1) && IsNear(At(screen, 197, 165), RLColor{ 128, 255, 255, 255 }, 1), "rlDrawModel with a transform and a tint");
    rlDestroyImage(screen);
    rlEndFrame();

    RLRay ray = { { 3, 2.5f, 10 }, { 0, 0, -1 } };
    RLRayCollision hit = rlGetRayCollisionModel(ray, &data, NULL);
    RLRayCollision moved = rlGetRayCollisionModel(ray, data, rlMatrixTranslate(0, 0, 2));
    ray.Position.X = 0;
    Check(hit.Hit && hit.Distance == 9 && moved.Hit && moved.Distance == 7 && !rlGetRayCollisionModel(ray, &data, NULL).Hit && !rlGetRayCollisionModel(ray, RLModelData{}, rlMatrixTranslate(0, 0, 0)).Hit, "rlGetRayCollisionModel");

    // Parts that name something that is not there
    data.Parts[1].Material = 2;
    Check(!rlLoadModelFromData(data).Parts && !rlLoadModelFromData(RLModelData{}).Parts, "model data that is damaged");
    model.Parts[1].Mesh = 5;
    rlBeginCamera3D(flat);
    rlDrawModel(model, rlMatrixTranslate(0, 0, 0), WHITE);
    rlDrawModel(RLModel{}, rlMatrixTranslate(0, 0, 0), WHITE);
    rlEndFrame();

    rlDestroyModel(model);
    rlDestroyModel(RLModel{});
    rlDestroyModelData(data);

    // A roof of two triangles, once with an edge and once without
    const RLPoint3F corners[4] = { { -1, 0, 1 }, { 0, 1, 1 }, { 1, 0, 1 }, { 0, 1, -1 } };
    RLMeshData smooth = rlNewMeshData(4, 6), sharp = rlNewMeshData(6, 0);
    const uint32_t indices[6] = { 0, 1, 3, 1, 2, 3 };
    for (int i = 0; i < 6; i++)
    {
        smooth.Indices[i] = indices[i];
        smooth.Vertices[indices[i]].Position = corners[indices[i]];
        sharp.Vertices[i].Position = corners[indices[i]];
    }
    rlCalculateMeshDataNormals(smooth);
    rlCalculateMeshDataNormals(sharp);
    float slope = sqrtf(0.5f);
    Check(IsNear3D(smooth.Vertices[1].Normal, { 0, 1, 0 }) && IsNear3D(smooth.Vertices[0].Normal, { -slope, slope, 0 }) && IsNear3D(sharp.Vertices[1].Normal, { -slope, slope, 0 }) && IsNear3D(sharp.Vertices[3].Normal, { slope, slope, 0 }), "rlCalculateMeshDataNormals");
    rlDestroyMeshData(smooth);
    rlDestroyMeshData(sharp);
}

// An arm that points up, with two bones of a length of 1. A ball on a stick is on the second one.
static const RLBone ArmBones[3] =
{
    { "Lower", -1, { { 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } } },
    { "Upper", 0, { { 0, 1, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } } },
    { "Other", -1, { { 5, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } } }
};

static RLAnimationTrack MakeTrack(uint32_t bone, RLAnimationProperty property, RLAnimationCurve curve, std::initializer_list<float> times, std::initializer_list<float> values)
{
    return RLAnimationTrack{ bone, property, curve, (uint32_t)times.size(), MakeArray(times), MakeArray(values) };
}

static void TestPoses()
{
    const float half = sqrtf(0.5f);     // A quarter of a turn
    RLAnimationTrack tracks[4] =
    {
        MakeTrack(1, RLAP_ROTATION, RLAC_LINEAR, { 0, 1 }, { 0, 0, 0, 1,  0, 0, half, half }),
        MakeTrack(0, RLAP_TRANSLATION, RLAC_STEP, { 0.5f, 1, 2 }, { 1, 0, 0,  2, 0, 0,  3, 0, 0 }),
        MakeTrack(2, RLAP_SCALE, RLAC_CUBIC, { 0, 2 }, { 0, 0, 0,  1, 1, 1,  2, 0, 0,   0, 0, 0,  3, 1, 1,  0, 0, 0 }),
        MakeTrack(7, RLAP_SCALE, RLAC_LINEAR, { 0 }, { 9, 9, 9 })       // No such bone
    };
    RLAnimation animation = { "Test", 2, tracks, 4 };

    RLPose pose = rlNewPoseFromBones(ArmBones, 3), other = rlNewPoseFromBones(ArmBones, 3);
    Check(pose.BoneCount == 3 && IsNear3D(rlVector3FTransform(RLPoint3F{ 0, 1, 0 }, rlGetPoseBoneMatrix(pose, 1)), { 0, 2, 0 }), "a new pose is the one without an animation");

    rlAnimatePose(pose, animation, 0.5f, false);
    Check(IsNear3D(rlVector3FTransform(RLPoint3F{ 0, 1, 0 }, rlGetPoseBoneMatrix(pose, 1)), { 1 - half, 1 + half, 0 }), "rlAnimatePose turns in between two keys");
    rlAnimatePose(pose, animation, 0, false);
    float early = pose.Bones[0].Translation.X;
    rlAnimatePose(pose, animation, 0.99f, false);
    float before = pose.Bones[0].Translation.X;
    rlAnimatePose(pose, animation, 1, false);
    Check(early == 1 && before == 1 && pose.Bones[0].Translation.X == 2, "steps stay until the next key, and before the first one");

    // The curve between 1 and 3 with a slope of 2 at the start, at half of the 2 seconds: 0.5 * 1 + 0.125 * 2 * 2 + 0.5 * 3
    Check(IsNear3D(pose.Bones[2].Scale, { 2.5f, 1, 1 }) && pose.Bones[2].Translation == RLPoint3F{ 5, 0, 0 }, "smooth curves, and what does not move stays at its place");

    rlAnimatePose(other, animation, 5, true);
    bool isSame = SDL_memcmp(pose.Bones, other.Bones, 3 * sizeof(RLTransform3D)) == 0;
    rlAnimatePose(other, animation, -1, true);
    isSame = isSame && SDL_memcmp(pose.Bones, other.Bones, 3 * sizeof(RLTransform3D)) == 0;
    rlAnimatePose(other, animation, 5, false);
    Check(isSame && other.Bones[0].Translation.X == 3 && other.Bones[2].Scale.X == 3, "with and without looping");

    rlResetPose(pose);
    rlBlendPose(pose, other, 0.5f);
    Check(IsNear3D(pose.Bones[0].Translation, { 1.5f, 0, 0 }) && IsNear3D(rlVector3FRotateByQuaternion(RLVector3F{ 0, 1, 0 }, pose.Bones[1].Rotation), { -half, half, 0 }) && IsNear3D(pose.Bones[2].Scale, { 2, 1, 1 }), "rlBlendPose");
    rlResetPose(pose);
    rlBlendPoseBranch(pose, other, 0, 1);
    Check(pose.Bones[0].Translation.X == 3 && pose.Bones[1].Rotation.Z > 0.7f && pose.Bones[2].Scale.X == 1, "rlBlendPoseBranch takes along what is attached");
    rlResetPose(pose);
    rlBlendPoseBranch(pose, other, 1, 1);
    rlBlendPoseBranch(pose, other, 3, 1);
    Check(pose.Bones[0].Translation.X == 0 && pose.Bones[1].Rotation.Z > 0.7f && pose.Bones[2].Scale.X == 1, "rlBlendPoseBranch leaves the rest");

    rlAnimatePose(&pose, NULL, 1, true);
    RLPose none = rlNewPoseFromBones(NULL, 3);
    rlAnimatePose(none, animation, 1, true);
    rlBlendPose(none, pose, 1);
    rlBlendPoseBranch(none, pose, 0, 1);
    rlDestroyPose(none);
    Check(pose.Bones[0].Translation.X == 0 && !none.Bones && rlGetPoseBoneMatrix(none, 0) == RLMatrixIdentity && rlGetPoseBoneMatrix(pose, 9) == RLMatrixIdentity, "poses without bones, and no animation");

    rlDestroyPose(pose);
    rlDestroyPose(other);
    for (RLAnimationTrack& track : tracks)
    {
        rlMemFree(track.Times);
        rlMemFree(track.Values);
    }
}

// The arm bends in the middle. A red cube is on its end, without a skin.
static RLModelData MakeArm()
{
    RLMeshData arm = rlNewMeshData(8, 12);
    arm.Bones = (RLVertexBones*)rlMemAlloc(8 * sizeof(RLVertexBones));
    const uint32_t indices[6] = { 0, 1, 3, 0, 3, 2 };
    for (uint32_t i = 0; i < 8; i++)
    {
        // Two squares, the lower one is only on the first bone and the upper one only on the second. The skin has them the other way around.
        float height = (float)(i / 2 - i / 4);
        arm.Vertices[i] = RLVertex{ { i % 2 ? 0.25f : -0.25f, height, 0 }, { 0, 0, 1 }, { 0, 0 }, WHITE };
        arm.Bones[i] = RLVertexBones{ { (uint16_t)(1 - i / 4), 0, 0, 0 }, { 1, 0, 0, 0 } };
    }
    for (uint32_t i = 0; i < 12; i++)
        arm.Indices[i] = indices[i % 6] + i / 6 * 4;

    RLMaterialData green = { RLMaterialDefault, -1 }, red = { RLMaterialDefault, -1 };
    green.Material.Color = GREEN;
    red.Material.Color = RED;

    RLModelData data = {};
    data.Meshes = MakeArray({ arm, rlNewMeshDataCube(RLVector3F{ 0.5f, 0.5f, 0.5f }) });
    data.Materials = MakeArray({ green, red });
    data.Parts = MakeArray({ RLModelPart{ 0, 0, rlMatrixTranslate(100, 0, 0), -1, 0 }, RLModelPart{ 1, 1, rlMatrixTranslate(0, 1.5f, 0), 1, -1 } });
    data.Bones = MakeArray({ ArmBones[0], ArmBones[1], ArmBones[2] });
    data.Skins = MakeArray({ RLSkin{ MakeArray({ RLSkinBone{ 1, rlMatrixTranslate(0, -1, 0) }, RLSkinBone{ 0, rlMatrixTranslate(0, 0, 0) } }), 2 } });
    data.Animations = MakeArray({ RLAnimation{ "Bend", 1, MakeArray({ MakeTrack(1, RLAP_ROTATION, RLAC_LINEAR, { 0, 1 }, { 0, 0, 0, 1,  0, 0, -sqrtf(0.5f), sqrtf(0.5f) }) }), 1 } });
    data.MeshCount = data.MaterialCount = data.PartCount = 2;
    data.BoneCount = 3;
    data.SkinCount = data.AnimationCount = 1;
    return data;
}

static void TestAnimatedModels()
{
    // 20 pixels are one unit, and the origin is at 160, 100
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;
    flat.Position = { 0, 0, 10 };

    RLModelData data = MakeArm();
    RLModel model = rlLoadModelFromData(data);
    Check(model.PartCount == 2 && model.BoneCount == 3 && IsNear3D(model.Bounds.Min, { -0.25f, 0, -0.25f }) && IsNear3D(model.Bounds.Max, { 0.25f, 2.75f, 0.25f }), "a model with bones");
    const RLAnimation* bend = rlFindAnimation(model, "Bend");
    Check(bend && bend->Tracks != data.Animations[0].Tracks && bend->Tracks[0].Values[4 + 3] > 0.7f && !rlFindAnimation(model, "bend") && !rlFindAnimation(model, NULL) && rlFindBone(model, "Upper") == 1 && rlFindBone(model, "None") == -1, "rlFindAnimation and rlFindBone");

    RLPose pose = rlNewPose(model);
    rlAnimatePose(&pose, bend, 1, false);

    rlClearBackground(BLACK);
    rlDrawModelPose(&model, &pose, NULL, WHITE);        // Not in 3D
    rlBeginCamera3D(flat);
    rlDrawModel(model, rlMatrixTranslate(-6, 0, 0), WHITE);
    rlDrawModelPose(model, pose, rlMatrixTranslate(-3, 0, 0), WHITE);
    rlDrawMesh(model.Meshes[0], model.Materials[0], rlMatrixTranslate(2, 0, 0));
    RLPose poses[2] = { pose, RLPose{} };
    RLMatrix transforms[2] = { rlMatrixTranslate(-3, -4, 0), rlMatrixTranslate(-6, -4, 0) };
    rlDrawModelInstanced(model, poses, transforms, 2, RLColor{ 128, 128, 128, 255 });
    rlBeginTransform3D(rlMatrixTranslate(3, -4, 0));
    rlDrawModelPose(&model, &pose, NULL, WHITE);
    rlEndTransform3D();
    RLImage screen = rlTakeScreenshot();
    Check(At(screen, 40, 90) == GREEN && At(screen, 40, 70) == GREEN && At(screen, 40, 50) == RED && At(screen, 60, 80) == BLACK, "rlDrawModel with bones is the pose without an animation");
    Check(At(screen, 100, 90) == GREEN && At(screen, 110, 80) == GREEN && At(screen, 130, 80) == RED && At(screen, 100, 65) == BLACK, "rlDrawModelPose bends a mesh, and takes along what is attached");
    Check(At(screen, 200, 90) == GREEN && At(screen, 200, 70) == GREEN, "rlDrawMesh does not bend");
    RLColor darkGreen = rlColorTint(GREEN, RLColor{ 128, 128, 128, 255 }), darkRed = rlColorTint(RED, RLColor{ 128, 128, 128, 255 });
    Check(IsNear(At(screen, 110, 160), darkGreen, 1) && IsNear(At(screen, 130, 160), darkRed, 1) && IsNear(At(screen, 40, 150), darkGreen, 1) && IsNear(At(screen, 40, 130), darkRed, 1), "rlDrawModelInstanced with a pose for each");
    Check(At(screen, 230, 160) == GREEN && At(screen, 250, 160) == RED, "rlDrawModelPose with rlBeginTransform3D");
    rlDestroyImage(screen);
    rlEndFrame();

    // A light from the right only reaches the arm if its normals turn with it
    RLModelData side = MakeArm();
    for (uint32_t i = 0; i < 8; i++)
        side.Meshes[0].Vertices[i].Normal = { 0, 1, 0 };
    RLModel lit = rlLoadModelFromData(side);
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    RLLight sun = rlMakeDirectionalLight(RLVector3F{ -1, 0, 0 }, WHITE);
    rlBeginLights(&sun, 1, BLACK);
    rlDrawModelPose(lit, pose, rlMatrixTranslate(0, 0, 0), WHITE);
    screen = rlTakeScreenshot();
    Check(At(screen, 160, 90) == BLACK && IsNear(At(screen, 170, 80), GREEN, 2), "light on a mesh that bends");
    rlDestroyImage(screen);
    rlEndFrame();
    rlDestroyModel(lit);
    rlDestroyModelData(side);

    // By the CPU
    RLMeshData bent = rlNewMeshDataFromPose(data, 0, pose);
    RLRay ray = { { 0.75f, 1, 5 }, { 0, 0, -1 } };
    Check(bent.VertexCount == 8 && IsNear3D(bent.Vertices[6].Position, { 1, 1.25f, 0 }) && bent.Vertices[0].Position == RLPoint3F{ -0.25f, 0, 0 } && rlGetRayCollisionMesh(ray, bent, rlMatrixTranslate(0, 0, 0)).Hit, "rlNewMeshDataFromPose");
    rlDestroyMeshData(bent);
    Check(!rlNewMeshDataFromPose(&data, 2, NULL).Vertices && !rlNewMeshDataFromPose(RLModelData{}, 0, pose).Vertices, "rlNewMeshDataFromPose without the part");
    ray.Position = { 0, 2.5f, 5 };
    Check(rlGetRayCollisionModel(ray, &data, NULL).Distance == 4.75f, "rlGetRayCollisionModel with bones");

    // The same names, but in another order and with one more
    RLModelData more = {};
    more.Bones = MakeArray({ ArmBones[2], ArmBones[0], ArmBones[1], RLBone{ "Tail", 0, RLTransform3DIdentity } });
    more.BoneCount = 4;
    more.Animations = MakeArray({ RLAnimation{ "Move", 3, MakeArray({ MakeTrack(2, RLAP_TRANSLATION, RLAC_LINEAR, { 0 }, { 0, 7, 0 }), MakeTrack(3, RLAP_TRANSLATION, RLAC_LINEAR, { 0 }, { 0, 8, 0 }) }), 2 } });
    more.AnimationCount = 1;
    bool isAdded = rlAddModelAnimations(model, more);
    const RLAnimation* move = rlFindAnimation(model, "Move");
    Check(isAdded && model.AnimationCount == 2 && rlFindAnimation(model, "Bend") && move && move->TrackCount == 1 && move->Tracks[0].Bone == 1 && move->Tracks[0].Values[1] == 7 && move->Duration == 3, "rlAddModelAnimations");
    for (uint32_t i = 0; i < 4; i++)
        more.Bones[i].Name[0] = '?';
    Check(!rlAddModelAnimations(model, more) && !rlAddModelAnimations(model, RLModelData{}) && model.AnimationCount == 2, "rlAddModelAnimations without the same bones");
    rlDestroyModelData(more);

    // More bones than the skin has, a skin and a bone that are not there, and a pose of something else
    model.Skins[0].BoneCount = 1;
    pose.BoneCount = 2;
    rlBeginCamera3D(flat);
    rlDrawModelPose(model, pose, rlMatrixTranslate(0, 0, 0), WHITE);
    model.Parts[0].Skin = 5;
    model.Parts[1].Bone = 5;
    rlDrawModelPose(model, pose, rlMatrixTranslate(0, 0, 0), WHITE);
    rlEndFrame();
    pose.BoneCount = 3;

    data.Skins[0].Bones[0].Bone = 3;
    bool isLoaded = rlLoadModelFromData(data).Parts != NULL;
    data.Skins[0].Bones[0].Bone = 1;
    data.Bones[1].Parent = 1;
    Check(!isLoaded && !rlLoadModelFromData(data).Parts, "damaged bones");

    // A model that can not move
    RLModelData still = {};
    still.Meshes = MakeArray({ rlNewMeshDataCube(RLVector3F{ 1, 1, 1 }) });
    still.Materials = MakeArray({ RLMaterialData{ RLMaterialDefault, -1 } });
    still.Parts = MakeArray({ RLModelPart{ 0, 0, RLMatrixIdentity, -1, -1 } });
    still.MeshCount = still.MaterialCount = still.PartCount = 1;
    RLModel stone = rlLoadModelFromData(still);
    RLPose none = rlNewPose(stone);
    rlAnimatePose(&none, rlFindAnimation(stone, "Bend"), 1, true);
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlDrawModelPose(stone, none, rlMatrixTranslate(0, 0, 0), RED);
    screen = rlTakeScreenshot();
    Check(!none.Bones && At(screen, 160, 100) == RED, "a pose of a model without bones");
    rlDestroyImage(screen);
    rlEndFrame();

    rlDestroyModel(stone);
    rlDestroyModelData(still);
    rlDestroyPose(pose);
    rlDestroyModel(model);
    rlDestroyModelData(data);
}

static void TestAnimationLoading()
{
    // The upper joint moves and turns, and has a name that is too long
    std::string name(61, 'a');
    name += "\xC3\xA9\xC3\xA9";
    const std::string nodes = "{\"children\":[1,2]},{\"name\":\"Body\",\"mesh\":2,\"skin\":0},{\"children\":[3],\"scale\":[2,2,2]},{\"name\":\"" + name + "\",\"translation\":[3,0,0]}";
    const std::string skin = "\"skins\":[{\"joints\":[2,3]}],";
    auto GetAnimation = [](const char* curve, int node) {
        const std::string target = "\"target\":{\"node\":" + std::to_string(node) + ",\"path\":";
        return std::string("\"animations\":[{\"name\":\"W\\u00e9lk\",\"samplers\":[{\"input\":6,\"output\":7,\"interpolation\":\"") + curve + "\"},{\"input\":6,\"output\":8}],"
            "\"channels\":[{\"sampler\":0," + target + "\"translation\"}},{\"sampler\":1," + target + "\"rotation\"}},{\"sampler\":1," + target + "\"scale\"}},{\"sampler\":0,\"target\":{\"path\":\"translation\"}}]}],";
    };

    RLModelData model = LoadModelText(MakeGltf("{}", nodes, skin + GetAnimation("LINEAR", 3)));
    Check(model.PartCount == 1 && model.BoneCount == 4 && model.Bones[3].Parent == 2 && model.Bones[2].Rest.Scale == RLVector3F{ 2, 2, 2 } && std::string(model.Bones[3].Name) == name.substr(0, 63), "glTF bones");
    bool hasAnimation = model.AnimationCount == 1 && std::string(model.Animations[0].Name) == "W\xC3\xA9lk" && model.Animations[0].Duration == 2;
    Check(hasAnimation && model.Animations[0].TrackCount == 2 && model.Animations[0].Tracks[1].Property == RLAP_ROTATION, "a glTF animation, without the tracks that are not possible");
    if (hasAnimation && model.PartCount == 1)
    {
        RLPose pose = rlNewPoseFromBones(model.Bones, model.BoneCount);
        rlAnimatePose(pose, model.Animations[0], 1, false);
        RLMeshData bent = rlNewMeshDataFromPose(model, 0, pose);

        // Vertex 2 is at 0, 1, 0 and only on the upper joint, which is a quarter turned and moved by 4. Then all of it is twice as large.
        Check(bent.Vertices && IsNear3D(bent.Vertices[1].Position, { 2, 0, 0 }) && IsNear3D(bent.Vertices[2].Position, { 6, 0, 0 }), "a glTF character moves");
        rlDestroyMeshData(bent);
        rlDestroyPose(pose);
    }
    rlDestroyModelData(model);

    model = LoadModelText(MakeGltf("{}", nodes, skin + GetAnimation("STEP", 3)));
    Check(model.AnimationCount == 1 && model.Animations[0].Tracks[0].Curve == RLAC_STEP, "a glTF animation with steps");
    rlDestroyModelData(model);
    model = LoadModelText(MakeGltf("{}", nodes, skin + GetAnimation("CUBICSPLINE", 3)));
    Check(!model.Parts && !model.Animations, "a glTF animation with too few values");
    rlDestroyModelData(model);

    // Without a skin, a node moves its mesh and what is attached to it
    model = LoadModelText(MakeGltf("{}", "{\"name\":\"Cart\",\"children\":[1]},{\"name\":\"Wheel\",\"mesh\":0,\"translation\":[0,1,0]}", GetAnimation("LINEAR", 0)));
    Check(model.PartCount == 1 && model.Parts[0].Bone == 1 && model.Parts[0].Skin == -1 && model.SkinCount == 0 && model.AnimationCount == 1, "a glTF animation without a skin");
    rlDestroyModelData(model);

    model = LoadModelText(MakeGltf("{}", "{\"name\":\"Cart\"}", GetAnimation("LINEAR", 0)));
    Check(!model.Parts && model.BoneCount == 1 && model.AnimationCount == 1 && !rlLoadModelFromData(model).Parts, "a glTF file with only an animation");
    rlDestroyModelData(model);
}

// Draws one of everything, to compare it with and without a shader
static void DrawEverything(const RLModel& arm, const RLPose& pose, const RLMesh& ball, const RLTexture& texture, const RLTexture& hole)
{
    rlClearBackground(RLColor{ 40, 60, 90, 255 });

    RLCamera3D camera = {};
    camera.Position = { 2, 4, 8 };
    camera.Target = { 1, 1, 0 };
    rlBeginCamera3D(camera);
    rlDrawCube(RLPoint3F{ -3, 1, 0 }, RLVector3F{ 1, 2, 1 }, ORANGE);
    rlDrawSphere(RLPoint3F{ -3, 1, 2 }, 0.5f, RLColor{ 200, 30, 60, 255 });
    rlDrawModelPose(arm, pose, rlMatrixTranslate(-1, 0, 0), WHITE);

    RLMaterial material = RLMaterialDefault;
    material.Texture = texture;
    rlDrawMesh(ball, material, rlMatrixTranslate(1, 1, 0));

    RLLight lights[3] = { rlMakeDirectionalLight(RLVector3F{ -1, -2, -1 }, WHITE), rlMakePointLight(RLPoint3F{ 2, 3, 3 }, 6, ORANGE), rlMakeSpotLight(RLPoint3F{ 4, 4, 1 }, RLVector3F{ -0.2f, -1, 0 }, 8, 40, SKYBLUE) };
    rlBeginLights(lights, 3, RLColor{ 40, 40, 50, 255 });
    material.Shininess = 0.7f;
    material.Emission = { 20, 0, 30, 0 };
    rlDrawMesh(ball, material, rlMatrixTranslate(3.5f, 1, 0) * rlMatrixScale(-1, 1.5f, 1));
    material.Texture = hole;
    material.IsTwoSided = true;
    rlDrawMesh(ball, material, rlMatrixTranslate(1, 1, 3));
    rlDrawCube(RLPoint3F{ 5, 1, 0 }, RLVector3F{ 1, 2, 1 }, GREEN);
    rlDrawModelPose(arm, pose, rlMatrixTranslate(0, 0, 2), RLColor{ 255, 200, 100, 255 });
    material.Texture = RLTexture{};
    material.Color = { 80, 160, 240, 120 };
    rlDrawMesh(ball, material, rlMatrixTranslate(-1, 1, 3));
    rlEndLights();
    rlEndCamera3D();

    rlDrawTexture(texture, RLRectangle2F{ 10, 10, 50, 50 }, WHITE);
    rlDrawTexture(hole, RLRectangle2F{ 30.5f, 30.5f, 50, 50 }, RLColor{ 255, 120, 255, 100 });
    rlDrawCircle(RLPoint2F{ 120, 30 }, 20, RLColor{ 255, 220, 30, 130 });
    rlDrawText(NULL, "Text", RLPoint2F{ 150, 10 }, 30, RED);

    const RLBlendMode modes[] = { RLBM_ADD, RLBM_MULTIPLY, RLBM_SUBTRACT, RLBM_REPLACE };
    for (int i = 0; i < 4; i++)
    {
        rlBeginBlendMode(modes[i]);
        rlDrawRectangle(RLRectangle2F{ 10.0f + i * 40, 150, 50, 40 }, RLColor{ 100, 180, 60, 150 });
    }
    rlEndBlendMode();
}

// The largest difference between two images
static int GetDifference(const RLImage& a, const RLImage& b)
{
    size_t size = (size_t)a.Width * a.Height * rlGetPixelFormatSize(a.Format);
    if (!a.Pixels || !b.Pixels || a.Width != b.Width || a.Height != b.Height || a.Format != b.Format)
        return 256;

    int largest = 0;
    for (size_t i = 0; i < size; i++)
    {
        int difference = ((const unsigned char*)a.Pixels)[i] - ((const unsigned char*)b.Pixels)[i];
        largest = difference > largest ? difference : -difference > largest ? -difference : largest;
    }
    return largest;
}

static void TestShaders()
{
    rlSetWindowSize(RLVector2F{ 320, 200 });
    RLShader plain = rlLoadShaderFromData(PlainShader);
    RLShader values = rlLoadShaderFromData(&ValuesShader);
    Check(plain.Shader && values.Shader, "rlLoadShaderFromData");

    RLImage image = CreateFourColors();
    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;
    rlSetImagePixel(image, 1, 0, BLANK);
    rlSetImagePixel(image, 0, 1, RLColor{ 90, 200, 255, 100 });
    RLTexture hole = rlLoadTextureFromImage(image);
    hole.Filter = RLTF_NEAREST;
    rlDestroyImage(image);

    RLModelData armData = MakeArm();
    RLModel arm = rlLoadModelFromData(armData);
    RLPose pose = rlNewPose(arm);
    rlAnimatePose(&pose, rlFindAnimation(arm, "Bend"), 0.7f, false);
    RLMesh ball = MakeMesh(rlNewMeshDataSphere(1, 16, 32));

    // A shader that changes nothing
    RLImage pictures[2] = {}, targets[2] = {};
    RLRenderTarget target = rlCreateRenderTarget(320, 200);
    for (int i = 0; i < 2; i++)
    {
        if (i == 1)
            rlBeginShader(plain);
        DrawEverything(arm, pose, ball, texture, hole);
        pictures[i] = rlTakeScreenshot();

        rlBeginRenderTarget(target);
        if (i == 1)
            rlBeginShader(plain);
        DrawEverything(arm, pose, ball, texture, hole);
        rlEndRenderTarget();
        targets[i] = rlLoadImageFromTexture(target.Texture);
        rlEndFrame();
    }
    int difference = GetDifference(pictures[0], pictures[1]), targetDifference = GetDifference(targets[0], targets[1]);
    printf("     largest difference with a shader: %d, in a render target: %d\n", difference, targetDifference);
    Check(difference <= 1, "a shader that changes nothing looks the same");
    Check(targetDifference <= 2, "the same in a render target");
    for (int i = 0; i < 2; i++)
    {
        rlDestroyImage(pictures[i]);
        rlDestroyImage(targets[i]);
    }

    // Every kind of value. They all go into one frame, so each rectangle has to keep what was set when it was drawn.
    const RLMatrix turn = { { 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0.2f, 1 } };      // Red to green, green to blue, blue to red, and some more blue
    const float triples[6] = { 1, 1, 1, 0.2f, 0.4f, 0.6f };
    const float list[3] = { 0.8f, 0.6f, 0.4f };
    const int32_t whole[2] = { 51, 102 };
    const RLVector3F zero = { 0, 0, 0 };
    bool isSet = rlSetShaderMatrix(values, "Turn", turn) && rlSetShaderColor(values, "Tint", RLColor{ 51, 102, 153, 255 }) && rlSetShaderFloat(values, "Single", 0.2f)
        && rlSetShaderVector2F(values, "Pair", RLVector2F{ 0.4f, 0.6f }) && rlSetShaderInt(values, "Flag", 1) && rlSetShaderValues(values, "Whole", whole, 1)
        && rlSetShaderValues(values, "Triples", triples, 2) && rlSetShaderValues(values, "List", list, 3) && rlSetShaderVector3F(values, "Offset", zero)
        && rlSetShaderTexture(values, "Third", hole) && rlSetShaderFloat(values, "NotUsed", 1);
    Check(isSet, "rlSetShader functions");
    Check(!rlSetShaderFloat(values, "None", 1) && !rlSetShaderFloat(values, "Mode", 1) && !rlSetShaderInt(values, "Single", 1) && !rlSetShaderFloat(values, "Pair", 1)
        && !rlSetShaderFloat(values, "List", 1) && !rlSetShaderValues(values, "List", list, 4) && !rlSetShaderValues(values, "List", NULL, 1) && !rlSetShaderTexture(values, "Fourth", hole)
        && !rlSetShaderFloat(values, NULL, 1) && !rlSetShaderFloat(RLShader{}, "Single", 1) && !rlSetShaderTexture(RLShader{}, "Third", hole), "values that the shader does not have");

    rlClearBackground(BLACK);
    rlBeginShader(values);
    for (int mode = 0; mode < 9; mode++)
    {
        rlSetShaderInt(values, "Mode", mode);
        rlDrawTexture(texture, RLRectangle2F{ mode * 30.0f, 0, 20, 20 }, WHITE);
    }
    rlSetShaderInt(values, "Mode", 1);
    rlSetShaderFloat(values, "Single", 1);
    rlDrawRectangle(RLRectangle2F{ 0, 40, 20, 20 }, WHITE);
    rlSetShaderVector3F(values, "Offset", RLVector3F{ 100, 20, 0 });
    rlDrawRectangle(RLRectangle2F{ 0, 40, 20, 20 }, WHITE);
    rlSetShaderVector3F(values, "Offset", zero);
    rlEndShader();
    rlDrawRectangle(RLRectangle2F{ 0, 80, 20, 20 }, GREEN);
    RLImage screen = rlTakeScreenshot();
    Check(IsNear(At(screen, 10, 10), RLColor{ 153, 51, 153, 255 }, 1), "a matrix and a color in a shader");
    Check(IsNear(At(screen, 40, 10), RLColor{ 51, 102, 153, 255 }, 1) && IsNear(At(screen, 10, 50), RLColor{ 255, 102, 153, 255 }, 1), "numbers in a shader, that change in one frame");
    Check(IsNear(At(screen, 70, 10), RLColor{ 51, 102, 255, 255 }, 1), "whole numbers in a shader");
    Check(IsNear(At(screen, 100, 10), RLColor{ 51, 102, 153, 255 }, 1) && IsNear(At(screen, 130, 10), RLColor{ 204, 153, 102, 255 }, 1), "arrays in a shader");
    Check(At(screen, 155, 5) == WHITE, "a texture of a shader is white until it is set");
    Check(At(screen, 185, 5) == RED && At(screen, 195, 5) == BLACK && At(screen, 195, 15) == WHITE, "rlSetShaderTexture");
    Check(IsNear(At(screen, 217, 12), RLColor{ 218, 13, 255, 255 }, 1) && IsNear(At(screen, 247, 12), RLColor{ 248, 13, 0, 255 }, 1), "the place of a pixel in a shader");
    Check(IsNear(At(screen, 110, 70), RLColor{ 255, 102, 153, 255 }, 1) && At(screen, 99, 70) == BLACK, "VertexMain");
    Check(At(screen, 10, 90) == GREEN, "rlEndShader");
    rlDestroyImage(screen);
    rlEndFrame();

    // Places and normals of meshes, also of one that bends
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;
    flat.Position = { 0, 0, 10 };
    RLMesh cube = MakeMesh(rlNewMeshDataCube(RLVector3F{ 1, 1, 1 }));
    rlAnimatePose(&pose, rlFindAnimation(arm, "Bend"), 1, false);
    rlClearBackground(BLACK);
    rlBeginCamera3D(flat);
    rlBeginShader(values);
    rlSetShaderInt(values, "Mode", 9);
    rlDrawMesh(cube, RLMaterialDefault, rlMatrixTranslate(-3, 0, 0) * rlMatrixScale(2, 2, 2));
    rlDrawModelPose(arm, pose, rlMatrixTranslate(0, 0, 0), WHITE);
    rlSetShaderInt(values, "Mode", 10);
    rlDrawMesh(cube, RLMaterialDefault, rlMatrixTranslate(3, 0, 0) * rlMatrixScale(-2, 2, 2));
    rlSetShaderVector3F(values, "Offset", RLVector3F{ 0, 3, 0 });
    rlDrawMesh(cube, RLMaterialDefault, rlMatrixTranslate(3, 0, 0));
    rlEndShader();
    screen = rlTakeScreenshot();
    Check(IsNear(At(screen, 85, 115), RLColor{ 35, 29, 255, 255 }, 1) && IsNear(At(screen, 114, 85), RLColor{ 220, 220, 255, 255 }, 1), "the place in a mesh");
    Check(IsNear(At(screen, 168, 80), RLColor{ 134, 255, 128, 255 }, 1) && IsNear(At(screen, 160, 95), RLColor{ 134, 185, 128, 255 }, 1), "the place in a mesh that bends");
    Check(IsNear(At(screen, 220, 100), RLColor{ 128, 128, 255, 255 }, 1) && IsNear(At(screen, 220, 40), RLColor{ 128, 128, 255, 255 }, 1), "rlGetNormal and VertexMain with a mesh");
    rlDestroyImage(screen);
    rlEndFrame();
    rlSetShaderVector3F(values, "Offset", zero);

    // Things that are still needed when they are destroyed, and that must not be used afterwards
    rlClearBackground(BLACK);
    RLShader shortLived = rlLoadShaderFromData(ValuesShader);
    rlSetShaderTexture(shortLived, "Third", texture);
    rlSetShaderInt(shortLived, "Mode", 6);
    rlBeginShader(shortLived);
    rlDrawRectangle(RLRectangle2F{ 0, 0, 20, 20 }, WHITE);
    rlSetShaderTexture(values, "Second", texture);
    rlDestroyTexture(texture);
    rlDrawRectangle(RLRectangle2F{ 30, 0, 20, 20 }, WHITE);
    rlDestroyShader(shortLived);
    rlDrawRectangle(RLRectangle2F{ 60, 0, 20, 20 }, BLUE);

    // Updating the texture of a shader does not change what was drawn with it
    rlSetShaderInt(values, "Mode", 6);
    rlBeginShader(values);
    rlDrawTexture(hole, RLRectangle2F{ 90, 0, 20, 20 }, WHITE);
    RLImage green = rlNewImage(2, 2, true, GREEN);
    bool isUpdated = rlUpdateTexture(hole, green);
    rlDestroyImage(green);
    rlDrawTexture(hole, RLRectangle2F{ 120, 0, 20, 20 }, WHITE);

    // A render target that the shader reads from
    rlSetShaderInt(values, "Mode", 5);
    rlDrawRectangle(RLRectangle2F{ 150, 0, 20, 20 }, BLUE);
    rlSetShaderTexture(values, "Second", target.Texture);
    rlBeginRenderTarget(target);
    rlClearBackground(ORANGE);
    rlBeginShader(values);
    rlDrawRectangle(RLRectangle2F{ 0, 0, 320, 200 }, WHITE);        // Would have to read from itself
    rlEndRenderTarget();
    rlDrawRectangle(RLRectangle2F{ 180, 0, 20, 20 }, WHITE);        // The shader of the window comes back
    rlEndShader();
    screen = rlTakeScreenshot();
    Check(At(screen, 5, 5) == RED && At(screen, 35, 5) == WHITE && At(screen, 70, 10) == BLUE, "rlDestroyTexture and rlDestroyShader while they are used");
    Check(isUpdated && At(screen, 95, 5) == RED && At(screen, 125, 5) == GREEN, "rlUpdateTexture with the texture of a shader");
    Check(At(screen, 155, 5) == WHITE && At(screen, 185, 5) == ORANGE, "a render target as the texture of a shader");
    rlDestroyImage(screen);
    rlBeginShader(plain);
    rlEndFrame();

    // The frame ended the shader
    rlClearBackground(BLACK);
    rlBeginShader(RLShader{});
    rlDrawRectangle(RLRectangle2F{ 0, 0, 20, 20 }, YELLOW);
    rlEndFrame();

    // Data that can not be right
    RLShaderData data = ValuesShader;
    data.Version = RL_SHADER_VERSION + 1;
    bool isRefused = !rlLoadShaderFromData(data).Shader && !rlLoadShaderFromData(RLShaderData{}).Shader;
    data = ValuesShader;
    data.ValuesSize -= 16;
    isRefused = isRefused && !rlLoadShaderFromData(data).Shader;
    data = PlainShader;
    for (RLShaderCode(&codes)[RLSS_MAX] : data.Codes)
        codes[RLSS_PIXEL] = RLShaderCode{};
    isRefused = isRefused && !rlLoadShaderFromData(data).Shader;
    data = PlainShader;
    data.Codes[RLSF_MSL][0].Size -= 4;
    Check(isRefused && !rlLoadShaderFromData(data).Shader, "rlLoadShaderFromData refuses damaged data");

    rlDestroyMesh(cube);
    rlDestroyMesh(ball);
    rlDestroyPose(pose);
    rlDestroyModel(arm);
    rlDestroyModelData(armData);
    rlDestroyRenderTarget(target);
    rlDestroyTexture(hole);
    rlDestroyShader(plain);
    rlDestroyShader(values);
}

static void AddNumber(std::string& file, uint32_t number)
{
    for (int i = 0; i < 4; i++)
        file += (char)(number >> (i * 8));
}

static uint32_t GetShaderChecksum(const std::string& file)
{
    uint32_t checksum = 0x811c9dc5u;
    for (size_t i = 12; i < file.size(); i++)
        checksum = (checksum ^ (unsigned char)file[i]) * 0x01000193u;
    return checksum;
}

// The same as what tools/make_shader.py writes
static std::string MakeShaderFile(const RLShaderData& data)
{
    std::string file = "RLSH";
    for (uint32_t number : { data.Version, 0u, data.ValuesSize, data.ValueCount, data.TextureCount, (uint32_t)RLSF_MAX * RLSS_MAX })
        AddNumber(file, number);

    for (uint32_t i = 0; i < data.ValueCount; i++)
    {
        const RLShaderValue& value = data.Values[i];
        file.append(value.Name, sizeof(value.Name));
        for (uint32_t number : { (uint32_t)value.Type, value.Components, value.Count, value.Offset })
            AddNumber(file, number);
    }
    for (uint32_t i = 0; i < data.TextureCount; i++)
    {
        file.append(data.Textures[i].Name, sizeof(data.Textures[i].Name));
        AddNumber(file, data.Textures[i].Number);
    }
    for (uint32_t i = 0; i < RLSF_MAX * RLSS_MAX; i++)
    {
        const RLShaderCode& code = data.Codes[i / RLSS_MAX][i % RLSS_MAX];
        for (uint32_t number : { i / RLSS_MAX, i % RLSS_MAX, code.Size })
            AddNumber(file, number);
        file.append((const char*)code.Code, code.Size);
    }

    std::string checksum;
    AddNumber(checksum, GetShaderChecksum(file));
    return file.replace(8, 4, checksum);
}

static void TestShaderLoading()
{
    const std::string file = MakeShaderFile(ValuesShader);
    RLShaderData data = rlLoadShaderDataFromMemory(file.data(), file.size());
    bool isSame = data.Version == RL_SHADER_VERSION && data.ValueCount == ValuesShader.ValueCount && data.ValuesSize == ValuesShader.ValuesSize && data.TextureCount == 2 && data.Textures[1].Number == 3;
    for (uint32_t i = 0; isSame && i < data.ValueCount; i++)
        isSame = SDL_memcmp(&data.Values[i], &ValuesShader.Values[i], sizeof(RLShaderValue)) == 0;
    for (uint32_t i = 0; isSame && i < RLSF_MAX * RLSS_MAX; i++)
    {
        const RLShaderCode& code = data.Codes[i / RLSS_MAX][i % RLSS_MAX];
        const RLShaderCode& original = ValuesShader.Codes[i / RLSS_MAX][i % RLSS_MAX];
        isSame = code.Size == original.Size && SDL_memcmp(code.Code, original.Code, code.Size) == 0;
    }
    Check(isSame, "rlLoadShaderDataFromMemory");
    rlDestroyShaderData(data);

    const std::string name = TestPath(".rlshader");
    SDL_SaveFile(name.c_str(), file.data(), file.size());
    RLShader shader = rlLoadShader(name.c_str());
    SDL_RemovePath(name.c_str());
    Check(shader.Shader && rlSetShaderFloat(shader, "Single", 1), "rlLoadShader");
    rlDestroyShader(shader);
    Check(!rlLoadShader("this file does not exist.rlshader").Shader && !rlLoadShader(NULL).Shader, "rlLoadShader without the file");

    std::string damaged = file;
    damaged[file.size() / 2] ^= 1;
    bool isRefused = !rlLoadShaderDataFromMemory(damaged.data(), damaged.size()).Version;
    for (size_t size : { (size_t)0, (size_t)3, (size_t)27, (size_t)28, (size_t)200, file.size() - 4 })
    {
        // Also with the right checksum
        std::string part = file.substr(0, size), checksum;
        isRefused = isRefused && !rlLoadShaderDataFromMemory(part.data(), part.size()).Version;
        AddNumber(checksum, GetShaderChecksum(part));
        if (size >= 12)
            part.replace(8, 4, checksum);
        isRefused = isRefused && !rlLoadShaderDataFromMemory(part.data(), part.size()).Version;
    }
    Check(isRefused && !rlLoadShaderDataFromMemory(NULL, 5).Version, "damaged shader files");
}

static void TestTiming()
{
    int zeroFrames = 0;
    for (int i = 0; i < 100; i++)
    {
        rlBeginFrame();
        rlClearBackground(BLACK);
        rlEndFrame();
        if (rlGetFrameTime() <= 0)
            zeroFrames++;
    }
    Check(zeroFrames == 0, "frame time is never 0");

    // A busy computer can make it slower once, but never faster
    rlSetTargetFPS(100);
    rlEndFrame();
    double start = 0, limited = 1;
    for (int attempt = 0; attempt < 3 && limited >= 0.35; attempt++)
    {
        start = rlGetTime();
        for (int i = 0; i < 30; i++)
            rlEndFrame();
        limited = rlGetTime() - start;
        printf("     30 frames at 100 per second took %.1f ms\n", limited * 1000);
    }
    rlSetTargetFPS(0);
    Check(limited > 0.29 && limited < 0.35, "rlSetTargetFPS");

    start = rlGetTime();
    rlWaitTime(0.02);
    rlWaitTime(-1);
    double waited = rlGetTime() - start;
    Check(waited >= 0.02 && waited < 0.06, "rlWaitTime");

    Check(rlGetFPS() > 0, "rlGetFPS");
}

// A picture as letters, one for each pixel. Everything else is a question mark.
static std::string GetLetters(const RLImage& image)
{
    std::string result;
    for (uint32_t y = 0; y < image.Height; y++)
    {
        for (uint32_t x = 0; x < image.Width; x++)
        {
            RLColor color = rlGetImagePixel(image, x, y);
            uint32_t value = rlColorToInt(color);
            result += color.A == 0 ? '.' : value == 0xff0000ff ? 'r' : value == 0x00ff00ff ? 'g' : value == 0x0000ffff ? 'b' : value == 0xffffffff ? 'w' : value == 0x000000ff ? 'k' : '?';
        }
        result += y + 1 < image.Height ? "/" : "";
    }
    return result;
}

static RLImage NewImageFromLetters(const char* letters, RLPixelFormat format = RLPF_RGBA8)
{
    uint32_t width = 0, height = 1;
    while (letters[width] && letters[width] != '/')
        width++;
    for (const char* letter = letters; *letter; letter++)
        height += *letter == '/';

    RLImage image = rlNewImage(width, height, true, BLANK);
    uint32_t i = 0;
    for (const char* letter = letters; *letter; letter++)
    {
        if (*letter == '/')
            continue;
        RLColor color = *letter == 'r' ? RLColor{ 255, 0, 0, 255 } : *letter == 'g' ? RLColor{ 0, 255, 0, 255 } : *letter == 'b' ? RLColor{ 0, 0, 255, 255 } : *letter == 'w' ? WHITE : *letter == 'k' ? BLACK : BLANK;
        rlSetImagePixel(image, i % width, i / width, color);
        i++;
    }
    rlConvertImage(&image, format);
    return image;
}

static bool HasLetters(const RLImage& image, const char* letters)
{
    std::string found = GetLetters(image);
    if (found != letters)
        printf("     expected %s\n     but got  %s\n", letters, found.c_str());
    return found == letters;
}

static bool IsSameImage(const RLImage& a, const RLImage& b)
{
    return a.Pixels && b.Pixels && a.Width == b.Width && a.Height == b.Height && a.Format == b.Format
        && SDL_memcmp(a.Pixels, b.Pixels, (size_t)a.Width * a.Height * rlGetPixelFormatSize(a.Format)) == 0;
}

static RLColor GetAverage(const RLImage& image)
{
    uint64_t sums[4] = {};
    uint64_t count = (uint64_t)image.Width * image.Height;
    for (uint64_t i = 0; i < count; i++)
    {
        RLColor color = rlGetImagePixel(image, (uint32_t)(i % image.Width), (uint32_t)(i / image.Width));
        sums[0] += color.R;
        sums[1] += color.G;
        sums[2] += color.B;
        sums[3] += color.A;
    }
    return RLColor{ (unsigned char)(sums[0] / count), (unsigned char)(sums[1] / count), (unsigned char)(sums[2] / count), (unsigned char)(sums[3] / count) };
}

// Runs before the window opens, as nothing of this needs one
static void TestImageEditing()
{
    RLImage empty = {};
    const RLImage picture = NewImageFromLetters("rgb/wk.");

    RLImage image = rlCopyImage(picture);
    Check(IsSameImage(image, picture) && image.Pixels != picture.Pixels && !rlCopyImage(empty).Pixels, "rlCopyImage");

    bool isRight = rlRotateImageRight(&image) && HasLetters(image, "wr/kg/.b");
    isRight = isRight && rlRotateImageLeft(&image) && IsSameImage(image, picture);
    isRight = isRight && rlRotateImageLeft(&image) && HasLetters(image, "b./gk/rw") && rlRotateImage(&image, 90, RED) && IsSameImage(image, picture);
    Check(isRight && rlRotateImage(&image, -540, RED) && HasLetters(image, ".kw/bgr") && rlRotateImage(&image, 180, RED) && rlRotateImage(&image, 720, RED) && IsSameImage(image, picture), "turning an image by 90 degrees");

    rlFlipImageHorizontal(image);
    isRight = HasLetters(image, "bgr/.kw");
    rlFlipImageVertical(image);
    Check(isRight && HasLetters(image, ".kw/bgr"), "flipping an image");
    rlDestroyImage(image);

    image = rlCopyImageArea(picture, RLRectangle2F{ 0.6f, -5, 100, 6 });
    Check(HasLetters(image, "gb") && !rlCopyImageArea(picture, RLRectangle2F{ 3, 0, 5, 5 }).Pixels && !rlCopyImageArea(picture, RLRectangle2F{ NAN, 0, NAN, 1 }).Pixels, "rlCopyImageArea");
    Check(!rlCropImage(&image, RLRectangle2F{ 1, 0, 0, 1 }) && image.Width == 2 && rlCropImage(&image, RLRectangle2F{ 1, 0, 1, 1 }) && HasLetters(image, "b"), "rlCropImage");
    Check(rlResizeImageCanvas(&image, 3, 2, 1, 1, RLColor{ 255, 0, 0, 255 }) && HasLetters(image, "rrr/rbr") && rlResizeImageCanvas(&image, 2, 1, -1, -1, BLANK) && HasLetters(image, "br")
        && rlResizeImageCanvas(&image, 2, 1, INT32_MIN, INT32_MAX, WHITE) && HasLetters(image, "ww") && !rlResizeImageCanvas(&image, 0, 1, 0, 0, WHITE), "rlResizeImageCanvas");
    rlDestroyImage(image);

    image = NewImageFromLetters("...../..r../...b./.....");
    RLRectangle2F visible = rlGetImageVisibleArea(image, 0);
    Check(visible == RLRectangle2F{ 2, 1, 2, 2 } && rlGetImageVisibleArea(image, 255).Width == 0 && !rlCropImageBorder(&image, 255) && rlCropImageBorder(&image, 0) && HasLetters(image, "r./.b"), "rlCropImageBorder");

    Check(rlResizeImageNearest(&image, 4, 2) && HasLetters(image, "rr../..bb") && rlResizeImageNearest(&image, 2, 2) && HasLetters(image, "r./.b") && !rlResizeImageNearest(&image, 0, 5), "rlResizeImageNearest");
    rlDestroyImage(image);

    // Formats
    bool isSame = true;
    for (RLPixelFormat format : { RLPF_GRAY8, RLPF_GRAY_ALPHA8, RLPF_RGB8, RLPF_RGBA8 })
    {
        RLImage converted = rlCopyImage(picture);
        isSame = isSame && rlConvertImage(&converted, format) && converted.Format == format && rlGetImagePixel(converted, 0, 1) == WHITE && rlGetImagePixel(converted, 1, 1) == BLACK;
        isSame = isSame && rlGetImagePixel(converted, 2, 1).A == (format == RLPF_GRAY8 || format == RLPF_RGB8 ? 255 : 0);
        isSame = isSame && rlGetImagePixel(converted, 0, 0) == (format == RLPF_GRAY8 || format == RLPF_GRAY_ALPHA8 ? RLColor{ 76, 76, 76, 255 } : RLColor{ 255, 0, 0, 255 });
        isSame = isSame && !rlConvertImage(&converted, RLPF_NONE) && !rlConvertImage(&converted, (RLPixelFormat)99) && converted.Format == format;
        rlDestroyImage(converted);
    }
    Check(isSame, "rlConvertImage");

    RLImage channel = rlCopyImageChannel(picture, 1);
    Check(channel.Format == RLPF_GRAY8 && HasLetters(channel, "kwk/wkk") && !rlCopyImageChannel(picture, 4).Pixels, "rlCopyImageChannel");

    // Colors
    image = rlCopyImage(picture);
    rlInvertImage(image);
    isRight = rlGetImagePixel(image, 0, 0) == RLColor{ 0, 255, 255, 255 } && rlGetImagePixel(image, 0, 1) == BLACK && rlGetImagePixel(image, 2, 1).A == 0;
    rlInvertImage(image);
    Check(isRight && IsSameImage(image, picture), "rlInvertImage");

    rlReplaceImageColor(image, RLColor{ 255, 0, 0, 255 }, RLColor{ 0, 0, 255, 255 });
    rlReplaceImageTransparency(image, WHITE, 0);
    Check(HasLetters(image, "bgb/wkw"), "rlReplaceImageColor and rlReplaceImageTransparency");
    RLColor palette[6];
    Check(rlGetImagePalette(image, palette, 6) == 4 && palette[0] == RLColor{ 0, 0, 255, 255 } && palette[3] == BLACK && rlGetImagePalette(image, palette, 2) == 2 && rlGetImagePalette(image, nullptr, 2) == 0, "rlGetImagePalette");
    rlDestroyImage(image);

    isSame = true;
    for (RLPixelFormat format : { RLPF_GRAY_ALPHA8, RLPF_RGB8, RLPF_RGBA8 })
    {
        RLImage changed[3];
        for (RLImage& one : changed)
        {
            one = rlNewImage(256, 1, true, WHITE);
            for (uint32_t i = 0; i < 256; i++)
                rlSetImagePixel(one, i, 0, format == RLPF_GRAY_ALPHA8 ? RLColor{ (unsigned char)i, (unsigned char)i, (unsigned char)i, 77 } : RLColor{ (unsigned char)i, (unsigned char)(255 - i), 9, 77 });
            rlConvertImage(&one, format);
        }
        RLImage before = rlCopyImage(changed[0]);
        rlTintImage(changed[0], RLColor{ 100, 100, 100, 128 });
        rlBrightenImage(changed[1], -0.3f);
        rlContrastImage(changed[2], 0.4f);
        for (uint32_t i = 0; i < 256; i++)
        {
            RLColor color = rlGetImagePixel(before, i, 0);
            RLColor tinted = rlColorTint(color, RLColor{ 100, 100, 100, 128 });
            tinted.A = format == RLPF_RGB8 ? 255 : tinted.A;
            isSame = isSame && rlGetImagePixel(changed[0], i, 0) == tinted && rlGetImagePixel(changed[1], i, 0) == rlColorBrightness(color, -0.3f) && rlGetImagePixel(changed[2], i, 0) == rlColorContrast(color, 0.4f);
        }
        rlDestroyImage(before);
        for (RLImage& one : changed)
            rlDestroyImage(one);
    }
    Check(isSame, "tint, brightness and contrast of an image are those of its colors");

    // Transparency
    RLImage mask = NewImageFromLetters("wkw/k.w");
    image = rlCopyImage(picture);
    Check(rlMaskImage(&image, mask) && HasLetters(image, "r.b/...") && !rlMaskImage(&image, channel = (rlDestroyImage(channel), rlNewImage(1, 1, true, WHITE))), "rlMaskImage");
    rlDestroyImage(channel);
    rlDestroyImage(image);
    image = rlNewImage(3, 2, false, RED);
    Check(rlMaskImage(&image, mask) && image.Format == RLPF_RGBA8 && rlGetImagePixel(image, 0, 0) == RED && rlGetImagePixel(image, 1, 0).A == 0, "rlMaskImage adds an alpha");
    rlDestroyImage(image);
    rlDestroyImage(mask);

    image = rlNewImage(2, 2, true, RLColor{ 200, 100, 50, 128 });
    rlPremultiplyImage(image);
    Check(rlGetImagePixel(image, 1, 1) == RLColor{ 100, 50, 25, 128 }, "rlPremultiplyImage");
    rlDestroyImage(image);

    // Smooth resizing: even colors stay even, the average stays, and a slope stays a slope
    image = rlNewImage(37, 23, true, RLColor{ 200, 100, 50, 128 });
    isRight = rlResizeImage(&image, 100, 5) && image.Width == 100 && image.Height == 5;
    for (uint32_t i = 0; i < 500; i++)
        isRight = isRight && IsNear(rlGetImagePixel(image, i % 100, i / 100), RLColor{ 200, 100, 50, 128 }, 1);
    Check(isRight && !rlResizeImage(&image, 0, 5) && !rlResizeImage(nullptr, 5, 5) && !rlResizeImage(&empty, 5, 5), "rlResizeImage keeps an even color");
    rlDestroyImage(image);

    image = rlNewImageWhiteNoise(200, 200, 0.3f, 5);
    int average = GetAverage(image).R;
    isRight = rlResizeImage(&image, 50, 50) && SDL_abs(GetAverage(image).R - average) <= 2;
    rlDestroyImage(image);
    image = rlNewImageGradient(64, 1, 0, BLACK, WHITE);
    isRight = isRight && rlResizeImage(&image, 256, 1);
    for (uint32_t i = 8; i < 248; i++)
        isRight = isRight && SDL_fabsf(rlGetImagePixel(image, i, 0).R - ((i + 0.5f) / 4 - 0.5f) / 63 * 255) <= 1.5f;
    Check(isRight, "rlResizeImage keeps the average and slopes");
    rlDestroyImage(image);

    image = rlNewImage(8, 8, true, RLColor{ 0, 255, 0, 0 });
    rlBeginImage(image);
    rlDrawRectangle(RLRectangle2F{ 0, 0, 4, 8 }, RLColor{ 255, 0, 0, 255 });
    rlEndImage();
    RLImage turned = rlCopyImage(image), blurred = rlCopyImage(image);
    isRight = rlResizeImage(&image, 31, 17) && rlRotateImage(&turned, 30, RLColor{ 0, 0, 255, 0 }) && rlBlurImage(blurred, 2);
    bool isMixed = false;
    for (const RLImage& one : { image, turned, blurred })
    {
        for (uint32_t i = 0; i < one.Width * one.Height; i++)
        {
            RLColor color = rlGetImagePixel(one, i % one.Width, i / one.Width);
            isMixed = isMixed || (color.A > 20 && color.A < 230);
            isRight = isRight && (color.A == 0 || (color.R == 255 && color.G == 0 && color.B == 0));
        }
    }
    Check(isRight && isMixed, "hidden colors of transparent pixels do not show at edges");
    rlDestroyImage(image);
    rlDestroyImage(turned);
    rlDestroyImage(blurred);

    image = rlNewImage(40, 20, false, RED);
    isRight = rlRotateImage(&image, 30, BLUE) && image.Width == 45 && image.Height == 38 && image.Format == RLPF_RGB8 && rlGetImagePixel(image, 22, 19) == RED && rlGetImagePixel(image, 0, 0) == BLUE;
    int redPixels = 0;
    for (uint32_t i = 0; i < image.Width * image.Height; i++)
        redPixels += rlGetImagePixel(image, i % image.Width, i / image.Width).R > 115;
    // Clockwise, so the left side goes up
    Check(isRight && SDL_abs(redPixels - 800) < 25 && rlGetImagePixel(image, 6, 11) == RED && rlGetImagePixel(image, 6, 27) == BLUE && !rlRotateImage(&image, NAN, BLUE), "rlRotateImage");
    rlDestroyImage(image);

    image = rlNewImage(41, 41, false, BLACK);
    rlSetImagePixel(image, 20, 20, WHITE);
    isRight = rlBlurImage(image, 0) && rlGetImagePixel(image, 20, 20) == WHITE && rlBlurImage(image, 4);
    int light = 0;
    for (uint32_t i = 0; i < 41 * 41; i++)
        light += rlGetImagePixel(image, i % 41, i / 41).R;
    int peak = rlGetImagePixel(image, 20, 20).R;
    // The bell curve is 255 / (2 pi 2 2) at its top
    Check(isRight && peak == 10 && rlGetImagePixel(image, 17, 20) == rlGetImagePixel(image, 20, 23) && SDL_abs(light - 255) < 40 && rlBlurImage(image, 1e30f) && !rlBlurImage(image, NAN), "rlBlurImage");
    rlDestroyImage(image);

    const float same[1] = { 1 };
    const float moveLeft[9] = { 0, 0, 0, 0, 0, 1, 0, 0, 0 };
    const float sharpen[9] = { 0, -1, 0, -1, 5, -1, 0, -1, 0 };
    image = NewImageFromLetters("rgb/wkr");
    RLImage original = rlCopyImage(image);
    isRight = rlFilterImage(image, same, 1) && IsSameImage(image, original) && rlFilterImage(image, moveLeft, 3) && HasLetters(image, "gbb/krr");
    rlDestroyImage(image);
    rlDestroyImage(original);
    image = rlNewImage(9, 9, true, RLColor{ 90, 80, 70, 60 });
    Check(isRight && rlFilterImage(image, sharpen, 3) && rlGetImagePixel(image, 0, 0) == RLColor{ 90, 80, 70, 60 } && !rlFilterImage(image, sharpen, 2) && !rlFilterImage(image, nullptr, 3), "rlFilterImage");
    rlDestroyImage(image);

    // Few colors, but the same brightness from further away
    image = rlNewImageGradient(128, 128, 90, RLColor{ 20, 40, 60, 255 }, RLColor{ 220, 180, 90, 255 });
    RLColor wanted = GetAverage(image);
    RLColor many[64];
    isRight = rlDitherImage(image, 2, 1, 2, 8) && rlGetImagePalette(image, many, 64) <= 32 && IsNear(GetAverage(image), wanted, 3);
    for (uint32_t i = 0; i < 128 * 128; i++)
    {
        RLColor color = rlGetImagePixel(image, i % 128, i / 128);
        isRight = isRight && color.R % 85 == 0 && color.G % 255 == 0 && color.B % 85 == 0 && color.A == 255;
    }
    Check(isRight && !rlDitherImage(image, 0, 8, 8, 8) && !rlDitherImage(image, 9, 8, 8, 8), "rlDitherImage");
    rlDestroyImage(image);

    // New images
    image = rlNewImageGradient(11, 5, 0, RED, BLUE);
    RLImage down = rlNewImageGradient(5, 11, 90, RED, BLUE);
    Check(rlGetImagePixel(image, 0, 4) == RED && rlGetImagePixel(image, 10, 0) == BLUE && IsNear(rlGetImagePixel(image, 5, 2), rlColorLerp(RED, BLUE, 0.5f), 1)
        && rlRotateImageLeft(&down) && IsNear(rlGetImagePixel(down, 0, 2), RED, 0) && IsNear(rlGetImagePixel(down, 10, 2), BLUE, 0), "rlNewImageGradient");
    rlDestroyImage(image);
    rlDestroyImage(down);

    image = rlNewImageGradientRadial(41, 61, 0.5f, WHITE, BLACK);
    RLImage square = rlNewImageGradientSquare(41, 61, 0.5f, WHITE, BLACK);
    Check(rlGetImagePixel(image, 20, 30) == WHITE && rlGetImagePixel(image, 20, 38) == WHITE && rlGetImagePixel(image, 20, 5) == BLACK && IsNear(rlGetImagePixel(image, 5, 30), RLColor{ 137, 137, 137, 255 }, 2)
        && rlGetImagePixel(square, 20, 30) == WHITE && rlGetImagePixel(square, 20, 44) == WHITE && rlGetImagePixel(square, 20, 0).R < 10 && rlGetImagePixel(square, 0, 0).R < 15, "gradients around the middle");
    rlDestroyImage(image);
    rlDestroyImage(square);

    image = rlNewImageChecked(5, 3, 2, 1, WHITE, BLACK);
    Check(HasLetters(image, "wwkkw/kkwwk/wwkkw") && !rlNewImageChecked(5, 3, 0, 1, WHITE, BLACK).Pixels, "rlNewImageChecked");
    rlDestroyImage(image);

    image = rlNewImageWhiteNoise(256, 256, 0.25f, 1);
    RLImage again = rlNewImageWhiteNoise(256, 256, 0.25f, 1), other = rlNewImageWhiteNoise(256, 256, 0.25f, 2);
    Check(SDL_abs(GetAverage(image).R - 64) < 3 && IsSameImage(image, again) && !IsSameImage(image, other), "rlNewImageWhiteNoise");
    rlDestroyImage(image);
    rlDestroyImage(again);
    rlDestroyImage(other);

    image = rlNewImagePerlinNoise(200, 100, RLPoint2F{ 0, 0 }, 32, 3);
    other = rlNewImagePerlinNoise(100, 100, RLPoint2F{ 100, 0 }, 32, 3);
    RLImage half = rlCopyImageArea(image, RLRectangle2F{ 100, 0, 100, 100 });
    int lowest = 255, highest = 0, largestStep = 0;
    for (uint32_t i = 1; i < 200 * 100; i++)
    {
        int value = rlGetImagePixel(image, i % 200, i / 200).R;
        lowest = SDL_min(lowest, value);
        highest = SDL_max(highest, value);
        if (i % 200 != 0)
            largestStep = SDL_max(largestStep, SDL_abs(value - rlGetImagePixel(image, i % 200 - 1, i / 200).R));
    }
    Check(IsSameImage(half, other) && lowest < 70 && highest > 185 && largestStep < 40 && SDL_abs(GetAverage(image).R - 128) < 25 && !rlNewImagePerlinNoise(8, 8, RLPoint2F{ 0, 0 }, 0, 1).Pixels, "rlNewImagePerlinNoise");
    rlDestroyImage(image);
    rlDestroyImage(other);
    rlDestroyImage(half);

    image = rlNewImageCellular(160, 160, 32, 4);
    lowest = 255;
    for (uint32_t i = 0; i < 160 * 160; i++)
        lowest = SDL_min(lowest, rlGetImagePixel(image, i % 160, i / 160).R);
    Check(lowest < 10 && GetAverage(image).R > 60 && GetAverage(image).R < 180 && !rlNewImageCellular(8, 8, 0, 4).Pixels, "rlNewImageCellular");
    rlDestroyImage(image);

    image = rlNewImageText(nullptr, "Ag", 20, RED);
    RLVector2F textSize = rlMeasureText(nullptr, "Ag", 20);
    visible = rlGetImageVisibleArea(image, 0);
    Check(image.Width == (uint32_t)textSize.X && image.Height == (uint32_t)textSize.Y && visible.Width > 10 && visible.Height > 12 && IsNear(rlGetImagePixel(image, (uint32_t)visible.X + 4, (uint32_t)visible.Y), RED, 0)
        && !rlNewImageText(nullptr, "", 20, RED).Pixels && !rlNewImageText(nullptr, nullptr, 20, RED).Pixels && !rlNewImageText(nullptr, "A", NAN, RED).Pixels, "rlNewImageText without a window");
    rlDestroyImage(image);

    for (RLImage none : { rlNewImageGradient(0, 5, 0, RED, RED), rlNewImageGradientRadial(5, 0, 0, RED, RED), rlNewImageWhiteNoise(0xffffffffu, 0xffffffffu, 1, 1) })
        isRight = isRight && !none.Pixels;
    rlTintImage(empty, RED);
    rlInvertImage(empty);
    rlFlipImageHorizontal(empty);
    rlFlipImageVertical(empty);
    rlPremultiplyImage(empty);
    rlReplaceImageColor(empty, RED, BLUE);
    Check(isRight && !rlBlurImage(empty, 2) && !rlFilterImage(empty, same, 1) && !rlDitherImage(empty, 8, 8, 8, 8) && !rlConvertImage(nullptr, RLPF_RGB8) && !rlMaskImage(nullptr, picture) && !rlCropImageBorder(nullptr, 0), "image functions refuse empty images");

    rlDestroyImage(picture);
}

// Drawing without a window
static void TestImageDrawing()
{
    RLImage image = rlNewImage(6, 4, true, BLANK);
    rlBeginImage(image);
    rlClearBackground(BLACK);
    rlDrawRectangle(RLRectangle2F{ 1, 1, 3, 2 }, RLColor{ 255, 0, 0, 255 });
    rlDrawPixel(RLPoint2F{ 5, 3 }, WHITE);
    rlDrawRectangle(RLRectangle2F{ -1e7f, 0, 2e7f, 1 }, RLColor{ 0, 0, 255, 255 });
    rlDrawRectangle(RLRectangle2F{ NAN, 0, 5, 5 }, WHITE);
    rlDrawRectangle(RLRectangle2F{ 0, 0, INFINITY, 5 }, WHITE);
    rlDrawTriangle(RLPoint2F{ 2, 2 }, RLPoint2F{ 2, 2 }, RLPoint2F{ 5, 5 }, WHITE);
    rlEndImage();
    Check(HasLetters(image, "bbbbbb/krrrkk/krrrkk/kkkkkw"), "drawing to an image");

    rlDrawRectangle(RLRectangle2F{ 0, 0, 6, 4 }, WHITE);
    rlBeginImage(RLImage{});
    rlDrawRectangle(RLRectangle2F{ 0, 0, 6, 4 }, WHITE);
    rlEndImage();
    Check(HasLetters(image, "bbbbbb/krrrkk/krrrkk/kkkkkw"), "drawing after rlEndImage does not change the image");

    rlBeginImage(image);
    rlBeginScissor(RLRectangle2F{ NAN, NAN, 5, 5 });
    rlDrawRectangle(RLRectangle2F{ 0, 0, 6, 4 }, WHITE);
    rlBeginScissor(RLRectangle2F{ -INFINITY, -9, INFINITY, 5 });
    rlDrawRectangle(RLRectangle2F{ 0, 0, 6, 4 }, WHITE);
    rlEndImage();
    Check(HasLetters(image, "bbbbbb/krrrkk/krrrkk/kkkkkw"), "an impossible scissor leaves nothing to draw in");

    RLImage other = NewImageFromLetters("rg/b.");
    RLTexture texture = rlMakeImageTexture(&other);
    texture.Filter = RLTF_NEAREST;
    Check(!texture.Texture && texture.Bounds.Width == 2 && !rlMakeImageTexture(nullptr).Image, "rlMakeImageTexture");

    // The state of each image is its own, and comes back after text was made in between
    rlBeginImage(image);
    rlClearBackground(BLANK);
    rlBeginScissor(RLRectangle2F{ 0, 0, 5, 4 });
    RLCamera2D camera = {};
    camera.Offset = RLPoint2F{ 1, 0 };
    camera.Zoom = 2;
    rlBeginCamera2D(camera);
    rlDestroyImage(rlNewImageText(nullptr, "A", 10, RED));
    rlDrawTextureAtPosition(texture, RLPoint2F{ 0, 0 }, WHITE);
    rlDrawTextureAtPosition(rlMakeImageTexture(&image), RLPoint2F{ 0, 0 }, WHITE);
    rlDrawRectangle(RLRectangle2F{ 1, 1, 50, 1 }, WHITE);
    rlEndCamera2D();
    rlEndImage();
    Check(HasLetters(image, ".rrgg./.rrgg./.bbww./.bbww."), "images on images, with a camera and a scissor");

    rlBeginImage(image);
    rlClearBackground(BLANK);
    rlDrawTextureRect(texture, RLRectangle2F{ 0, 0, -2, 2 }, RLRectangle2F{ 0, 0, 2, 2 }, WHITE);
    texture.Wrap = RLTW_REPEAT;
    rlDrawTextureRect(texture, RLRectangle2F{ 0, 0, 4, 2 }, RLRectangle2F{ 2, 2, 4, 2 }, WHITE);
    texture.Wrap = RLTW_MIRROR;
    rlDrawTextureRect(texture, RLRectangle2F{ -2, 0, 4, 1 }, RLRectangle2F{ 2, 0, 4, 1 }, WHITE);
    rlEndImage();
    Check(HasLetters(image, "grgrrg/.b..../..rgrg/..b.b."), "flipped, repeated and mirrored images");
    rlDestroyImage(image);

    // The same in every format, as far as that is possible
    bool isRight = true;
    for (RLPixelFormat format : { RLPF_GRAY8, RLPF_GRAY_ALPHA8, RLPF_RGB8, RLPF_RGBA8 })
    {
        image = rlNewImage(4, 4, true, BLACK);
        rlConvertImage(&image, format);
        rlBeginImage(image);
        rlDrawRectangle(RLRectangle2F{ 0, 0, 2, 4 }, RLColor{ 255, 255, 255, 128 });
        rlBeginBlendMode(RLBM_REPLACE);
        rlDrawRectangle(RLRectangle2F{ 2, 0, 1, 4 }, RLColor{ 255, 255, 255, 64 });
        rlEndBlendMode();
        rlEndImage();
        bool hasAlpha = format == RLPF_GRAY_ALPHA8 || format == RLPF_RGBA8;
        isRight = isRight && rlGetImagePixel(image, 1, 2) == RLColor{ 128, 128, 128, 255 } && rlGetImagePixel(image, 2, 2) == RLColor{ 255, 255, 255, (unsigned char)(hasAlpha ? 64 : 255) } && rlGetImagePixel(image, 3, 2) == BLACK;
        rlDestroyImage(image);
    }
    Check(isRight, "drawing to images of all formats");
    rlDestroyImage(other);

    // Triangles that share edges leave no gaps and do not overlap
    image = rlNewImage(100, 100, true, BLANK);
    rlBeginImage(image);
    rlDrawCircle(RLPoint2F{ 50.3f, 49.6f }, 40, RLColor{ 255, 255, 255, 100 });
    rlDrawLineStrip(nullptr, 0, false, 1, RED);
    rlEndImage();
    int covered = 0;
    isRight = true;
    for (uint32_t i = 0; i < 100 * 100; i++)
    {
        int alpha = rlGetImagePixel(image, i % 100, i / 100).A;
        isRight = isRight && (alpha == 0 || alpha == 100);
        covered += alpha == 100;
    }
    Check(isRight && SDL_abs(covered - 5026) < 30, "a transparent circle is even");
    rlDestroyImage(image);
}

typedef void (*DrawFunction)(const RLTexture* textures);

// Draws the same to an image and with the GPU, and returns how many pixels are different
static int CompareWithGPU(DrawFunction draw, const RLTexture* imageTextures, const RLTexture* gpuTextures, RLColor background)
{
    RLImage image = rlNewImage(200, 150, true, BLANK);
    rlBeginImage(image);
    rlClearBackground(background);
    draw(imageTextures);
    rlEndImage();

    RLRenderTarget target = rlCreateRenderTargetMultisampled(200, 150, 1);
    rlBeginRenderTarget(target);
    rlClearBackground(background);
    draw(gpuTextures);
    rlEndRenderTarget();
    RLImage expected = rlLoadImageFromTexture(target.Texture);
    rlDestroyRenderTarget(target);

    // The color of what is almost transparent is not exact
    int different = expected.Pixels ? 0 : 1000000;
    for (uint32_t i = 0; expected.Pixels && i < 200 * 150; i++)
    {
        RLColor a = rlGetImagePixel(image, i % 200, i / 200), b = rlGetImagePixel(expected, i % 200, i / 200);
        for (RLColor* color : { &a, &b })
        {
            color->R = (unsigned char)(color->R * color->A / 255);
            color->G = (unsigned char)(color->G * color->A / 255);
            color->B = (unsigned char)(color->B * color->A / 255);
        }
        different += !IsNear(a, b, 2);
    }
    rlDestroyImage(image);
    rlDestroyImage(expected);
    return different;
}

static void DrawShapesForComparison(const RLTexture*)
{
    const RLPoint2F points[] = { { 10.2f, 100 }, { 40, 60.7f }, { 77.7f, 130 }, { 110, 70 }, { 150, 120.1f }, { 190, 64 } };
    rlDrawCircle(RLPoint2F{ 40.3f, 40.2f }, 30, RLColor{ 255, 0, 0, 200 });
    rlDrawRectangleRounded(RLRectangle2F{ 60.5f, 10.25f, 70, 50 }, 12, BLUE);
    rlDrawRectangleRotated(RLRectangle2F{ 130, 20, 50, 30 }, 33, RLPoint2F{ 25, 15 }, RLColor{ 0, 200, 0, 99 });
    rlDrawCircleGradient(RLPoint2F{ 160, 110 }, 35, WHITE, RLColor{ 0, 0, 0, 30 });
    rlDrawRectangleGradient(RLRectangle2F{ 5, 90, 80, 50 }, RED, GREEN, BLUE, BLANK);
    rlDrawSplineCatmullRom(points, 6, 5, ORANGE);
    rlDrawLineStrip(points, 6, false, 1, WHITE);
    rlDrawRing(RLPoint2F{ 100, 75 }, 20, 30, 20, 290, RLColor{ 255, 255, 0, 128 });
    rlDrawPolygonOutline(RLPoint2F{ 100, 75 }, 5, 60, 10, 3, PURPLE);
    rlDrawEllipse(RLPoint2F{ 30, 75 }, RLVector2F{ 25, 8 }, RLColor{ 90, 90, 255, 180 });
    rlDrawTriangleGradient(RLPoint2F{ 90, 140 }, RLPoint2F{ 120, 90 }, RLPoint2F{ 145, 148 }, RED, GREEN, BLUE);
}

static void DrawTexturesForComparison(const RLTexture* textures)
{
    RLTexture smooth = textures[0], hard = textures[0];
    hard.Filter = RLTF_NEAREST;
    rlDrawTexture(smooth, RLRectangle2F{ 5, 5, 64, 48 }, WHITE);
    rlDrawTexture(hard, RLRectangle2F{ 80, 5, 64, 48 }, RLColor{ 255, 200, 100, 200 });
    rlDrawTextureRect(smooth, RLRectangle2F{ 3, 2, 7, 5 }, RLRectangle2F{ 150, 5, 45, 50 }, WHITE);
    RLTransform2D transform = { { 30, 80 }, 25, { 2, -2 } };
    rlDrawTextureAtTransform(smooth, transform, RLPoint2F{ 10, 10 }, WHITE);
    smooth.Wrap = RLTW_REPEAT;
    rlDrawTextureRect(smooth, RLRectangle2F{ -5, -5, 60, 40 }, RLRectangle2F{ 80, 65, 110, 70 }, RLColor{ 255, 255, 255, 180 });
    rlDrawTextureNinePatch(textures[0], textures[0].Bounds, RLBorder{ 4, 4, 4, 4 }, RLRectangle2F{ 10, 115, 60, 30 }, WHITE);
}

static void DrawTextForComparison(const RLTexture*)
{
    rlDrawText(nullptr, "The quick brown\nfox 123", RLPoint2F{ 5, 5 }, 20, WHITE);
    rlDrawText(nullptr, "jumps over", RLPoint2F{ 5.3f, 60.6f }, 10, RLColor{ 255, 0, 0, 128 });
    rlDrawTextRotated(nullptr, "the lazy dog", RLPoint2F{ 40, 80 }, 20, 20, RLPoint2F{ 0, 0 }, YELLOW);
}

static void DrawBlendingForComparison(const RLTexture*)
{
    RLCamera2D camera = {};
    camera.Offset = RLPoint2F{ 100, 75 };
    camera.Target = RLPoint2F{ 50, 50 };
    camera.Rotation = 15;
    camera.Zoom = 1.3f;
    rlDrawRectangleGradient(RLRectangle2F{ 0, 0, 200, 150 }, RED, GREEN, BLUE, WHITE);
    rlBeginCamera2D(camera);
    for (int mode = 0; mode < RLBM_MAX; mode++)
    {
        rlBeginBlendMode((RLBlendMode)mode);
        rlDrawRectangle(RLRectangle2F{ mode * 20.0f, 10, 15, 80 }, RLColor{ 200, 150, 100, 130 });
        rlDrawCircle(RLPoint2F{ 50, 50 }, 12, RLColor{ 60, 90, 220, 90 });
    }
    rlEndBlendMode();
    rlEndCamera2D();
    rlBeginScissor(RLRectangle2F{ 20.4f, 20.6f, 30, 30 });
    rlDrawRectangle(RLRectangle2F{ 0, 0, 200, 150 }, RLColor{ 255, 255, 255, 128 });
    rlEndScissor();
}

static void TestImageDrawingOnGPU()
{
    RLImage picture = rlNewImageGradient(16, 12, 30, RLColor{ 255, 40, 0, 255 }, RLColor{ 0, 80, 255, 60 });
    rlSetImagePixel(picture, 5, 5, WHITE);
    rlSetImagePixel(picture, 6, 5, BLANK);
    RLTexture fromImage = rlMakeImageTexture(&picture);
    RLTexture onGPU = rlLoadTextureFromImage(picture);

    const struct { const char* Name; DrawFunction Draw; } pictures[] =
    {
        { "shapes", DrawShapesForComparison }, { "textures", DrawTexturesForComparison }, { "text", DrawTextForComparison }, { "blending", DrawBlendingForComparison }
    };
    for (const auto& one : pictures)
    {
        int different = CompareWithGPU(one.Draw, &fromImage, &onGPU, BLANK);
        int differentOpaque = CompareWithGPU(one.Draw, &fromImage, &onGPU, DARKGRAY);
        printf("     %s: %d and %d of 30000 pixels are different from the GPU\n", one.Name, different, differentOpaque);
        Check(different <= 30 && differentOpaque <= 30, "drawing to an image looks the same as with the GPU");
    }

    // Pixels of other textures come from the GPU
    int different = CompareWithGPU(DrawTexturesForComparison, &onGPU, &onGPU, BLANK);
    Check(different <= 30, "textures in images");

    // A render target goes on after an image, and what was drawn to it is there when it is drawn to an image
    RLRenderTarget target = rlCreateRenderTargetMultisampled(8, 8, 1);
    RLImage image = rlNewImage(8, 8, true, BLANK);
    rlBeginRenderTarget(target);
    rlClearBackground(BLANK);
    rlBeginScissor(RLRectangle2F{ 0, 0, 4, 8 });
    rlDrawRectangle(RLRectangle2F{ 0, 0, 8, 4 }, RED);
    rlBeginImage(image);
    rlDrawTextureAtPosition(target.Texture, RLPoint2F{ 1, 0 }, WHITE);
    rlDrawRectangle(RLRectangle2F{ 7, 7, 1, 1 }, GREEN);
    rlEndImage();
    rlDrawRectangle(RLRectangle2F{ 0, 4, 8, 4 }, BLUE);
    rlEndRenderTarget();
    RLImage result = rlLoadImageFromTexture(target.Texture);
    Check(rlGetImagePixel(image, 1, 0) == RED && rlGetImagePixel(image, 4, 3) == RED && rlGetImagePixel(image, 5, 0) == BLANK && rlGetImagePixel(image, 7, 7) == GREEN
        && rlGetImagePixel(result, 3, 0) == RED && rlGetImagePixel(result, 3, 7) == BLUE && rlGetImagePixel(result, 7, 7) == BLANK, "a render target goes on after an image");
    rlDestroyImage(result);

    // Destroying the target that comes after the image does not stop drawing to the image
    rlBeginRenderTarget(target);
    rlBeginImage(image);
    rlDestroyRenderTarget(target);
    rlDrawRectangle(RLRectangle2F{ 0, 0, 1, 1 }, GOLD);
    rlEndImage();
    Check(rlGetImagePixel(image, 0, 0) == GOLD, "an image goes on after the target behind it is destroyed");

    // 3D does nothing, and a texture that is only an image does nothing in the window
    rlBeginImage(image);
    rlClearBackground(BLACK);
    RLCamera3D camera = {};
    camera.Position = RLPoint3F{ 0, 0, 5 };
    camera.Up = RLVector3F{ 0, 1, 0 };
    camera.FieldOfView = 60;
    rlBeginCamera3D(&camera);
    rlDrawCube(RLPoint3F{ 0, 0, 0 }, RLVector3F{ 4, 4, 4 }, WHITE);
    rlClearDepth();
    rlEndCamera3D();
    rlEndFrame();
    rlClearBackground(BLUE);
    rlDrawTexture(fromImage, RLRectangle2F{ 0, 0, 50, 50 }, WHITE);
    RLImage window = rlTakeScreenshot();
    Check(GetAverage(image) == BLACK && At(window, 10, 10) == BLUE, "what can not be drawn is left out, and the frame ends an image");
    rlEndFrame();

    rlDestroyImage(window);
    rlDestroyImage(image);
    rlDestroyImage(picture);
    rlDestroyTexture(onGPU);
}

// Four pictures of 4 x 4 pixels. After the second and the third it goes back to the picture before.
static void TestImageAnimation()
{
    static const unsigned char file[] =
    {
        71, 73, 70, 56, 57, 97, 4, 0, 4, 0, 145, 0, 0, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 33, 249, 4, 4, 10, 0, 0,
        0, 44, 0, 0, 0, 0, 4, 0, 4, 0, 0, 2, 10, 76, 152, 48, 97, 194, 132, 9, 19, 38, 5, 0, 33, 249, 4, 12, 20, 0, 0, 0,
        44, 0, 0, 0, 0, 2, 0, 2, 0, 0, 2, 3, 148, 40, 21, 0, 33, 249, 4, 12, 30, 0, 0, 0, 44, 2, 0, 2, 0, 2, 0, 2,
        0, 0, 2, 3, 220, 184, 21, 0, 33, 249, 4, 4, 40, 0, 0, 0, 44, 0, 0, 3, 0, 1, 0, 1, 0, 0, 2, 2, 84, 1, 0, 59
    };
    RLImageAnimation animation = rlLoadImageAnimationFromMemory(file, sizeof(file));
    Check(animation.ImageCount == 4 && HasLetters(animation.Images[0], "rrrr/rrrr/rrrr/rrrr") && HasLetters(animation.Images[1], "ggrr/ggrr/rrrr/rrrr")
        && HasLetters(animation.Images[2], "rrrr/rrrr/rrbb/rrbb") && HasLetters(animation.Images[3], "rrrr/rrrr/rrrr/grrr")
        && SDL_fabsf(animation.Durations[0] - 0.1f) < 0.001f && SDL_fabsf(animation.Durations[3] - 0.4f) < 0.001f, "rlLoadImageAnimation");

    // Other files have one picture, and go through memory both ways
    bool isRight = true;
    for (const char* format : { ".png", ".TGA", ".bmp", ".jpg" })
    {
        size_t size = 0;
        void* saved = rlSaveImageToMemory(animation.Images[0], format, &size);
        RLImageAnimation loaded = rlLoadImageAnimationFromMemory(saved, size);
        isRight = isRight && saved && size > 20 && loaded.ImageCount == 1 && loaded.Durations[0] == 0 && IsNear(rlGetImagePixel(loaded.Images[0], 2, 2), RLColor{ 255, 0, 0, 255 }, 4);
        rlDestroyImageAnimation(loaded);
        rlMemFree(saved);
    }
    size_t size = 5;
    Check(isRight && !rlSaveImageToMemory(animation.Images[0], ".xyz", &size) && size == 0 && !rlSaveImageToMemory(RLImage{}, ".png", &size) && !rlSaveImageToMemory(animation.Images[0], ".png", nullptr), "rlSaveImageToMemory");
    rlDestroyImageAnimation(animation);

    const std::string path = TestPath(".gif");
    SDL_SaveFile(path.c_str(), file, sizeof(file));
    animation = rlLoadImageAnimation(path.c_str());
    SDL_RemovePath(path.c_str());
    RLImageAnimation cut = rlLoadImageAnimationFromMemory(file, 80);
    Check(animation.ImageCount == 4 && cut.ImageCount >= 1 && cut.ImageCount < 4 && !rlLoadImageAnimation("no such file.gif").Images && !rlLoadImageAnimationFromMemory(file, 8).Images && !rlLoadImageAnimationFromMemory(nullptr, 8).Images, "animations from files, and damaged ones");
    rlDestroyImageAnimation(animation);
    rlDestroyImageAnimation(cut);
}

// What the threads in TestThreadLoading work with
struct LoadJob
{
    const RLModelData* Data;
    RLModel Model;
    RLTexture Texture;
    RLShader Shader;
    RLColor Color;
    bool IsGood;
};

static SDL_AtomicInt RunningJobs;

static int SDLCALL RunLoadJob(void* userData)
{
    LoadJob* job = (LoadJob*)userData;
    job->IsGood = true;
    for (int i = 0; i < 40; i++)
    {
        // Mipmaps and destroying are where threads meet
        RLImage image = rlNewImage(64, 64, i % 2 == 0, job->Color);
        RLTexture texture = rlLoadTextureFromImageWithMipmaps(image);
        RLModel model = rlLoadModelFromData(job->Data);
        rlDestroyImage(image);
        job->IsGood = job->IsGood && texture.Texture && texture.MipmapCount == 7 && model.Parts;

        rlDestroyTexture(job->Texture);
        rlDestroyModel(&job->Model);
        job->Texture = texture;
        job->Model = model;
    }
    job->Shader = rlLoadShaderFromData(&PlainShader);
    job->IsGood = job->IsGood && job->Shader.Shader;
    SDL_AddAtomicInt(&RunningJobs, -1);
    return 0;
}

static void TestThreadLoading()
{
    RLModelData data = MakeArm();
    const RLColor colors[4] = { RED, GREEN, BLUE, GOLD };
    LoadJob jobs[4] = {};
    SDL_Thread* threads[4] = {};
    SDL_SetAtomicInt(&RunningJobs, 4);
    for (int i = 0; i < 4; i++)
    {
        jobs[i].Data = &data;
        jobs[i].Color = colors[i];
        threads[i] = SDL_CreateThread(RunLoadJob, "load", &jobs[i]);
        if (!threads[i])
            SDL_AddAtomicInt(&RunningJobs, -1);
    }

    // The main thread goes on with drawing, loading and destroying
    int frames = 0;
    bool isGood = true;
    do
    {
        RLImage image = rlNewImage(32, 32, false, PURPLE);
        RLTexture texture = rlLoadTextureFromImageWithMipmaps(image);
        rlClearBackground(BLACK);
        rlDrawTexture(texture, RLRectangle2F{ 0, 0, 50, 50 }, WHITE);
        rlDestroyTexture(texture);
        if (frames % 10 == 0)
        {
            RLImage screen = rlTakeScreenshot();
            isGood = isGood && IsNear(At(screen, 25, 25), PURPLE);
            rlDestroyImage(screen);
        }
        rlDestroyImage(image);
        rlEndFrame();
        frames++;
    } while (SDL_GetAtomicInt(&RunningJobs) > 0);
    for (SDL_Thread* thread : threads)
        SDL_WaitThread(thread, NULL);
    Check(isGood, "drawing while other threads load");

    rlClearBackground(BLACK);
    for (int i = 0; i < 4; i++)
    {
        isGood = isGood && threads[i] && jobs[i].IsGood;
        rlDrawTexture(jobs[i].Texture, RLRectangle2F{ (float)i * 50, 0, 40, 40 }, WHITE);
    }
    RLCamera3D flat = {};
    flat.Projection = RLCP_ORTHOGRAPHIC;
    flat.FieldOfView = 10;
    flat.Position = { 0, 0, 10 };
    rlBeginCamera3D(flat);
    for (int i = 0; i < 4; i++)
        rlDrawModel(jobs[i].Model, rlMatrixTranslate(-6.0f + (float)i * 3, -4, 0), WHITE);
    rlEndCamera3D();
    RLImage screen = rlTakeScreenshot();
    for (int i = 0; i < 4; i++)
        isGood = isGood && IsNear(At(screen, (float)i * 50 + 20, 20), colors[i]) && At(screen, 40 + (float)i * 60, 170) == GREEN;
    Check(isGood, "textures, models and shaders from other threads");
    rlDestroyImage(screen);
    rlEndFrame();

    for (LoadJob& job : jobs)
    {
        rlDestroyTexture(job.Texture);
        rlDestroyModel(job.Model);
        rlDestroyShader(job.Shader);
    }
    rlDestroyModelData(data);
}

struct ListJob
{
    RLMeshList List;            // Without one it is drawn right away
    const RLModel* Model;
    const RLPose* Pose;
    const RLMesh* Cube;
    int Number;
};

// The same things, one time with a list and one time without
static int SDLCALL RunListJob(void* userData)
{
    const ListJob* job = (const ListJob*)userData;
    const RLMeshList list = job->List;
    const float x = -6.0f + (float)job->Number * 4;
    RLMaterial twoSided = RLMaterialDefault, red = RLMaterialDefault;
    twoSided.IsTwoSided = true;
    red.Color = RED;
    const RLMatrix mirrored = rlMatrixMultiply(rlMatrixTranslate(x, -3.5f, 0), rlMatrixScale(-1, 1, 1));
    const RLMatrix places[3] = { rlMatrixTranslate(x + 1.5f, 3, 0), mirrored, rlMatrixTranslate(x + 1.5f, 1, 0) };
    const RLPose poses[2] = { *job->Pose, RLPose{} };
    const RLMatrix bent[2] = { rlMatrixTranslate(x, 0, 0), rlMatrixTranslate(x, -3, 1) };

    if (list.List)
    {
        rlClearMeshList(list);
        rlAddModelInstanced(list, *job->Model, poses, bent, 2, job->Number == 1 ? GRAY : WHITE);
        rlAddMeshInstanced(list, *job->Cube, red, places, 3);
        rlAddMesh(list, *job->Cube, twoSided, rlMatrixTranslate(x, 4, 0));
        rlAddMesh(list, job->Cube, NULL, NULL);
        rlAddModelPose(list, *job->Model, *job->Pose, mirrored, WHITE);
        rlAddModel(list, *job->Model, rlMatrixTranslate(x + 2, -1, 0), WHITE);
    }
    else
    {
        rlDrawModelInstanced(*job->Model, poses, bent, 2, job->Number == 1 ? GRAY : WHITE);
        rlDrawMeshInstanced(*job->Cube, red, places, 3);
        rlDrawMesh(*job->Cube, twoSided, rlMatrixTranslate(x, 4, 0));
        rlDrawMesh(job->Cube, NULL, NULL);
        rlDrawModelPose(*job->Model, *job->Pose, mirrored, WHITE);
        rlDrawModel(*job->Model, rlMatrixTranslate(x + 2, -1, 0), WHITE);
    }
    return 0;
}

static void TestMeshLists()
{
    RLModelData data = MakeArm();
    RLModel model = rlLoadModelFromData(data);
    RLPose pose = rlNewPose(model);
    rlAnimatePose(&pose, rlFindAnimation(model, "Bend"), 1, false);
    RLMeshData cubeData = rlNewMeshDataCube(RLVector3F{ 1, 1, 1 });
    RLMesh cube = rlLoadMeshFromData(cubeData);

    RLCamera3D camera = {};
    camera.Position = { 3, 4, 14 };
    camera.FieldOfView = 50;
    camera.Up = { 0, 1, 0 };
    RLLight sun = rlMakeDirectionalLight(RLVector3F{ -1, -2, -3 }, WHITE);

    ListJob jobs[4] = {};
    for (int i = 0; i < 4; i++)
        jobs[i] = ListJob{ rlNewMeshList(), &model, &pose, &cube, i };

    // Without a transform, with one that turns, and with one that mirrors
    const RLMatrix transforms[3] = { RLMatrixIdentity, rlMatrixCompose(RLPoint3F{ 0.5f, 0, 0 }, rlQuaternionFromAxisAngle(RLVector3F{ 0, 1, 0 }, 0.5f), RLVector3F{ 1, 1.2f, 1 }), rlMatrixScale(-1, 1, 1) };
    bool isSame = true, hasPicture = true, isKept = true;
    for (int round = 0; round < 3; round++)
    {
        RLImage pictures[3] = {};
        for (int kind = 0; kind < 3; kind++)
        {
            SDL_Thread* threads[4] = {};
            for (int i = 0; kind == 1 && i < 4; i++)
                threads[i] = SDL_CreateThread(RunListJob, "list", &jobs[i]);
            for (SDL_Thread* thread : threads)
                SDL_WaitThread(thread, NULL);

            rlClearBackground(BLACK);
            rlBeginCamera3D(camera);
            rlBeginLights(&sun, 1, GRAY);
            rlBeginTransform3D(transforms[round]);
            for (const ListJob& job : jobs)
            {
                ListJob direct = job;
                direct.List.List = NULL;
                if (kind == 0)
                    RunListJob(&direct);
                else
                    rlDrawMeshList(job.List);
            }
            rlEndTransform3D();
            rlEndLights();
            rlEndCamera3D();
            pictures[kind] = rlTakeScreenshot();
            rlEndFrame();
        }

        int drawn = 0;
        for (uint32_t i = 0; pictures[0].Pixels && i < pictures[0].Width * pictures[0].Height; i++)
        {
            RLColor color = rlGetImagePixel(pictures[0], i % pictures[0].Width, i / pictures[0].Width);
            drawn += color.R + color.G + color.B > 0;
        }
        hasPicture = hasPicture && drawn > 2000;
        isSame = isSame && IsSameImage(pictures[0], pictures[1]);
        isKept = isKept && IsSameImage(pictures[1], pictures[2]);
        for (const RLImage& picture : pictures)
            rlDestroyImage(picture);
    }
    Check(hasPicture && isSame, "mesh lists from threads draw the same as without");
    Check(isKept, "a mesh list can be drawn again");

    // Nothing to draw, no camera, and lists that are not there
    rlClearBackground(BLACK);
    rlDrawMeshList(jobs[0].List);
    rlBeginCamera3D(camera);
    rlClearMeshList(jobs[1].List);
    rlDrawMeshList(jobs[1].List);
    rlAddMesh(RLMeshList{}, &cube, NULL, NULL);
    rlAddMesh(jobs[1].List, RLMesh{}, RLMaterialDefault, RLMatrixIdentity);
    rlAddModel(jobs[1].List, RLModel{}, RLMatrixIdentity, WHITE);
    rlAddModel(RLMeshList{}, model, RLMatrixIdentity, WHITE);
    rlClearMeshList(RLMeshList{});
    rlDrawMeshList(RLMeshList{});
    rlDestroyMeshList(RLMeshList{});
    rlDrawMeshList(jobs[1].List);
    rlEndCamera3D();
    RLImage screen = rlTakeScreenshot();
    RLImage black = rlNewImage(screen.Width, screen.Height, false, BLACK);
    Check(screen.Pixels && IsSameImage(screen, black), "empty mesh lists, and without a camera");
    rlDestroyImage(screen);
    rlDestroyImage(black);
    rlEndFrame();

    for (const ListJob& job : jobs)
        rlDestroyMeshList(job.List);
    rlDestroyMesh(cube);
    rlDestroyMeshData(cubeData);
    rlDestroyPose(pose);
    rlDestroyModel(model);
    rlDestroyModelData(data);
}

int main()
{
    TestTypes();
    TestClipboard();
    TestImageEditing();
    TestImageDrawing();
    TestImageAnimation();

    rlSetWindowSize(RLVector2F{ 10, 10 });
    rlSetWindowFlags(RLWF_FULLSCREEN, true);
    Check(!rlIsWindowReady() && !rlGetWindowHandle() && rlGetWindowFlags() == RLWF_NONE && rlGetMonitorCount() == 0 && rlGetMonitor(0).Name[0] == 0, "window functions do nothing without a window");

    char longName[1000];
    SDL_memset(longName, 'x', sizeof(longName) - 1);
    longName[sizeof(longName) - 1] = 0;

    EventLog eventLog = {};
    rlSetEventCallback(OnEvent, &eventLog);

    if (!rlInitAppSimple(320, 200, longName, RLWF_HIDDEN | RLWF_RESIZABLE | RLWF_NO_VSYNC))
    {
        printf("FAIL could not start\n");
        return 1;
    }

    RLVector2F size = rlGetWindowSize();
    Check(size.X == 320 && size.Y == 200, "structures returned from C arrive intact");

    int count = 0;
    SDL_Window** windows = SDL_GetWindows(&count);
    SDL_WindowFlags flags = count > 0 ? SDL_GetWindowFlags(windows[0]) : 0;
    Check((flags & SDL_WINDOW_RESIZABLE) && (flags & SDL_WINDOW_HIDDEN), "window flags are applied");
    SDL_free(windows);

    TestEventCallback(eventLog);
    TestImages();
    TestImageLoading();
    TestKeyboard();
    TestMouse();
    TestTextInput();
    TestGamepads();
    TestCamera();
    TestCollision();
    TestLineCollision();
    TestSplinePoints();
    TestUTF8();
    TestText();
    TestFontLoading();
    TestRenderTargets();
    TestAudio();
    TestColors();
    TestScreenshot();
    TestTextureOptions();
    TestMipmaps();
    TestNinePatch();
    TestTriangles();
    TestImageSaving();
    TestImageDrawingOnGPU();
    TestCamera3D();
    TestShapes3D();
    TestDrawing3D();
    TestCollision3D();
    TestBillboards();
    TestMeshData();
    TestMeshes();
    TestMeshRays();
    TestLights();
    TestObjLoading();
    TestGltfLoading();
    TestModels();
    TestPoses();
    TestAnimatedModels();
    TestAnimationLoading();
    TestShaders();
    TestShaderLoading();
    TestThreadLoading();
    TestMeshLists();
    // Before TestWindow: Windows slows down a hidden window after its opacity has changed
    TestTiming();
    TestWindow();
    TestMonitors();

    rlShutdown();
    Check(!SDL_WasInit(SDL_INIT_GAMEPAD) && !rlIsTextInputActive(), "rlShutdown turns input off");
    Check(!rlIsWindowReady() && rlGetWindowSize().X == 0, "no window after rlShutdown");

    printf("%d failed\n", Failures);
    return Failures;
}
