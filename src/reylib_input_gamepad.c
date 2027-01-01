#include "reylib_input_gamepad.h"
#include "reylib_log.h"

#include "platforms/reylib_platform.h"

// RLGamepadButton is SDL's number plus one, so that 0 can mean none
SDL_COMPILE_TIME_ASSERT(FirstGamepadButton, RLGB_SOUTH == SDL_GAMEPAD_BUTTON_SOUTH + 1);
SDL_COMPILE_TIME_ASSERT(MiddleGamepadButton, RLGB_DPAD_RIGHT == SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1);
SDL_COMPILE_TIME_ASSERT(TouchpadGamepadButton, RLGB_TOUCHPAD == SDL_GAMEPAD_BUTTON_TOUCHPAD + 1);
SDL_COMPILE_TIME_ASSERT(LastGamepadButton, RLGB_MISC6 == SDL_GAMEPAD_BUTTON_MISC6 + 1);
SDL_COMPILE_TIME_ASSERT(FirstGamepadAxis, RLGA_LEFT_X == SDL_GAMEPAD_AXIS_LEFTX + 0);
SDL_COMPILE_TIME_ASSERT(LastGamepadAxis, RLGA_RIGHT_TRIGGER == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER + 0);

// Apart, so that a trigger held near the middle does not flicker
#define TRIGGER_DOWN 0.5f
#define TRIGGER_UP 0.4f

typedef struct GamepadState
{
    SDL_Gamepad* Handle;        // NULL if there is no gamepad with this number
    SDL_JoystickID Id;

    bool Down[RLGB_MAX];
    float Axis[RLGA_MAX];

    // What happened this frame
    bool Pressed[RLGB_MAX];
    bool Released[RLGB_MAX];
    RLGamepadButton LastPressed;
    bool WasConnected;
    bool WasDisconnected;
}GamepadState;

static GamepadState Gamepads[RL_MAX_GAMEPADS] = { 0 };
static bool IsReady = false;
static float DeadZone = 0.2f;

static GamepadState* FindGamepad(SDL_JoystickID id)
{
    for (int i = 0; i < RL_MAX_GAMEPADS; i++)
    {
        if (Gamepads[i].Handle && Gamepads[i].Id == id)
            return &Gamepads[i];
    }
    return NULL;
}

static void SetButton(GamepadState* gamepad, RLGamepadButton button, bool down)
{
    if (gamepad->Down[button] == down)
        return;

    gamepad->Down[button] = down;
    if (down)
    {
        gamepad->Pressed[button] = true;
        gamepad->LastPressed = button;
    }
    else
    {
        gamepad->Released[button] = true;
    }
}

static void SetAxis(GamepadState* gamepad, RLGamepadAxis axis, Sint16 value)
{
    gamepad->Axis[axis] = SDL_max(value / 32767.0f, -1.0f);

    if (axis != RLGA_LEFT_TRIGGER && axis != RLGA_RIGHT_TRIGGER)
        return;

    RLGamepadButton button = axis == RLGA_LEFT_TRIGGER ? RLGB_LEFT_TRIGGER : RLGB_RIGHT_TRIGGER;
    float limit = gamepad->Down[button] ? TRIGGER_UP : TRIGGER_DOWN;
    SetButton(gamepad, button, gamepad->Axis[axis] > limit);
}

static void Connect(SDL_JoystickID id)
{
    if (FindGamepad(id))
        return;

    for (int i = 0; i < RL_MAX_GAMEPADS; i++)
    {
        GamepadState* gamepad = &Gamepads[i];
        if (gamepad->Handle)
            continue;

        gamepad->Handle = SDL_OpenGamepad(id);
        if (!gamepad->Handle)
            return;

        gamepad->Id = id;
        gamepad->WasConnected = true;

        // Buttons that are already held only count as pressed after they were released
        for (int button = 0; button < SDL_GAMEPAD_BUTTON_COUNT; button++)
            gamepad->Down[button + 1] = SDL_GetGamepadButton(gamepad->Handle, (SDL_GamepadButton)button);

        gamepad->Down[RLGB_LEFT_TRIGGER] = SDL_GetGamepadAxis(gamepad->Handle, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f > TRIGGER_DOWN;
        gamepad->Down[RLGB_RIGHT_TRIGGER] = SDL_GetGamepadAxis(gamepad->Handle, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f > TRIGGER_DOWN;

        for (int axis = 0; axis < RLGA_MAX; axis++)
            SetAxis(gamepad, (RLGamepadAxis)axis, SDL_GetGamepadAxis(gamepad->Handle, (SDL_GamepadAxis)axis));
        return;
    }
}

// Also finds those that did not get a number while there were too many
static void ConnectAll(void)
{
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count; i++)
        Connect(ids[i]);
    SDL_free(ids);
}

static void Disconnect(GamepadState* gamepad)
{
    SDL_CloseGamepad(gamepad->Handle);
    gamepad->Handle = NULL;
    gamepad->Id = 0;
    gamepad->WasDisconnected = true;

    for (int button = 0; button < RLGB_MAX; button++)
        SetButton(gamepad, (RLGamepadButton)button, false);
    SDL_zeroa(gamepad->Axis);
}

void rlSdlProcessGamepadEvents(SDL_Event* event)
{
    if (!IsReady)
        return;

    GamepadState* gamepad = NULL;

    switch (event->type)
    {
    case SDL_EVENT_GAMEPAD_ADDED:
        Connect(event->gdevice.which);
        break;

    case SDL_EVENT_GAMEPAD_REMOVED:
        gamepad = FindGamepad(event->gdevice.which);
        if (gamepad)
        {
            Disconnect(gamepad);
            ConnectAll();
        }
        break;

    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        gamepad = FindGamepad(event->gbutton.which);
        if (gamepad && event->gbutton.button < SDL_GAMEPAD_BUTTON_COUNT)
            SetButton(gamepad, (RLGamepadButton)(event->gbutton.button + 1), event->gbutton.down);
        break;

    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        gamepad = FindGamepad(event->gaxis.which);
        if (gamepad && event->gaxis.axis < RLGA_MAX)
            SetAxis(gamepad, (RLGamepadAxis)event->gaxis.axis, event->gaxis.value);
        break;

    default:
        break;
    }
}

void rlSdlUpdateGamepadFrame(void)
{
    for (int i = 0; i < RL_MAX_GAMEPADS; i++)
    {
        SDL_zeroa(Gamepads[i].Pressed);
        SDL_zeroa(Gamepads[i].Released);
        Gamepads[i].LastPressed = RLGB_NONE;
        Gamepads[i].WasConnected = false;
        Gamepads[i].WasDisconnected = false;
    }
}

bool rlInitGamepads(void)
{
    if (IsReady)
        return true;

    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
    {
        RL_LOG_WARNING("GAMEPAD: Could not start gamepads: %s", SDL_GetError());
        return false;
    }

    IsReady = true;
    ConnectAll();
    return true;
}

void rlShutdownGamepads(void)
{
    if (!IsReady)
        return;

    for (int i = 0; i < RL_MAX_GAMEPADS; i++)
    {
        if (Gamepads[i].Handle)
            SDL_CloseGamepad(Gamepads[i].Handle);
    }

    SDL_zeroa(Gamepads);
    IsReady = false;
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

bool rlAreGamepadsReady(void)
{
    return IsReady;
}

static bool IsValidButton(uint32_t gamepad, RLGamepadButton button)
{
    return gamepad < RL_MAX_GAMEPADS && (int)button > RLGB_NONE && (int)button < RLGB_MAX;
}

bool rlIsGamepadAvailable(uint32_t gamepad)
{
    return gamepad < RL_MAX_GAMEPADS && Gamepads[gamepad].Handle;
}

bool rlWasGamepadConnected(uint32_t gamepad)
{
    return gamepad < RL_MAX_GAMEPADS && Gamepads[gamepad].WasConnected;
}

bool rlWasGamepadDisconnected(uint32_t gamepad)
{
    return gamepad < RL_MAX_GAMEPADS && Gamepads[gamepad].WasDisconnected;
}

const char* rlGetGamepadName(uint32_t gamepad)
{
    const char* name = rlIsGamepadAvailable(gamepad) ? SDL_GetGamepadName(Gamepads[gamepad].Handle) : NULL;
    return name ? name : "";
}

bool rlIsGamepadButtonDown(uint32_t gamepad, RLGamepadButton button)
{
    return IsValidButton(gamepad, button) && Gamepads[gamepad].Down[button];
}

bool rlIsGamepadButtonUp(uint32_t gamepad, RLGamepadButton button)
{
    return !rlIsGamepadButtonDown(gamepad, button);
}

bool rlIsGamepadButtonPressed(uint32_t gamepad, RLGamepadButton button)
{
    return IsValidButton(gamepad, button) && Gamepads[gamepad].Pressed[button];
}

bool rlIsGamepadButtonReleased(uint32_t gamepad, RLGamepadButton button)
{
    return IsValidButton(gamepad, button) && Gamepads[gamepad].Released[button];
}

RLGamepadButton rlGetGamepadButtonPressed(uint32_t gamepad)
{
    return gamepad < RL_MAX_GAMEPADS ? Gamepads[gamepad].LastPressed : RLGB_NONE;
}

const char* rlGetGamepadButtonName(uint32_t gamepad, RLGamepadButton button)
{
    static const char* names[RLGB_MAX] =
    {
        "", "South", "East", "West", "North", "Back", "Guide", "Start", "Left stick", "Right stick",
        "Left shoulder", "Right shoulder", "Up", "Down", "Left", "Right", "Misc 1",
        "Right paddle 1", "Left paddle 1", "Right paddle 2", "Left paddle 2", "Touchpad",
        "Misc 2", "Misc 3", "Misc 4", "Misc 5", "Misc 6", "Left trigger", "Right trigger"
    };

    if (!IsValidButton(gamepad, button))
        return "";

    if (rlIsGamepadAvailable(gamepad) && button < RLGB_LEFT_TRIGGER)
    {
        switch (SDL_GetGamepadButtonLabel(Gamepads[gamepad].Handle, (SDL_GamepadButton)(button - 1)))
        {
        case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
        case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
        case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
        case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
        case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "Cross";
        case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "Circle";
        case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return "Square";
        case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return "Triangle";
        default: break;
        }
    }

    return names[button];
}

RLVector2F rlGetGamepadStick(uint32_t gamepad, RLGamepadStick stick)
{
    bool isRight = stick == RLGS_RIGHT;
    RLVector2F position =
    {
        rlGetGamepadAxis(gamepad, isRight ? RLGA_RIGHT_X : RLGA_LEFT_X),
        rlGetGamepadAxis(gamepad, isRight ? RLGA_RIGHT_Y : RLGA_LEFT_Y)
    };

    float length = SDL_sqrtf(position.X * position.X + position.Y * position.Y);
    if (length <= DeadZone)
        return RLVector2FZeros;

    // Starts at 0 at the edge of the dead zone, so there is no jump
    float scale = SDL_min((length - DeadZone) / (1 - DeadZone), 1.0f) / length;
    return (RLVector2F) { position.X * scale, position.Y * scale };
}

void rlSetGamepadDeadZone(float deadZone)
{
    DeadZone = SDL_clamp(deadZone, 0.0f, 0.99f);
}

float rlGetGamepadAxis(uint32_t gamepad, RLGamepadAxis axis)
{
    if (gamepad >= RL_MAX_GAMEPADS || (int)axis < 0 || (int)axis >= RLGA_MAX)
        return 0;

    return Gamepads[gamepad].Axis[axis];
}

bool rlSetGamepadVibration(uint32_t gamepad, float low, float high, float seconds)
{
    if (!rlIsGamepadAvailable(gamepad))
        return false;

    // The longest that SDL can do is a bit over a minute
    Uint16 lowStrength = (Uint16)(SDL_clamp(low, 0.0f, 1.0f) * 65535);
    Uint16 highStrength = (Uint16)(SDL_clamp(high, 0.0f, 1.0f) * 65535);
    Uint32 milliseconds = (Uint32)(SDL_clamp(seconds, 0.0f, 65.0f) * 1000);
    return SDL_RumbleGamepad(Gamepads[gamepad].Handle, lowStrength, highStrength, milliseconds);
}

uint32_t rlAddGamepadMappings(const char* mappings)
{
    if (!IsReady || !mappings || !mappings[0])
        return 0;

    int added = SDL_AddGamepadMappingsFromIO(SDL_IOFromConstMem(mappings, SDL_strlen(mappings)), true);

    // Some that are already connected may be usable now
    ConnectAll();
    return added > 0 ? (uint32_t)added : 0;
}
