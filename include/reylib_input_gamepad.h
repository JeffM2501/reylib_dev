#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

// Gamepads are numbered from 0. A number stays with its gamepad until that is disconnected.
#define RL_MAX_GAMEPADS 8

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // The buttons are named after their place, because their labels differ. The south button is A on an Xbox gamepad,
    // Cross on a PlayStation one and B on a Nintendo one. Use rlGetGamepadButtonName to show the right name.
    typedef enum RLGamepadButton
    {
        RLGB_NONE = 0,

        RLGB_SOUTH,
        RLGB_EAST,
        RLGB_WEST,
        RLGB_NORTH,
        RLGB_BACK,                  // Also called View, Select, Share or Minus
        RLGB_GUIDE,                 // The logo in the middle, often used by the system
        RLGB_START,                 // Also called Menu, Options or Plus
        RLGB_LEFT_STICK,            // Pressing the stick down
        RLGB_RIGHT_STICK,
        RLGB_LEFT_SHOULDER,
        RLGB_RIGHT_SHOULDER,
        RLGB_DPAD_UP,
        RLGB_DPAD_DOWN,
        RLGB_DPAD_LEFT,
        RLGB_DPAD_RIGHT,
        RLGB_MISC1,                 // Only on some gamepads, such as a share or microphone button
        RLGB_RIGHT_PADDLE1,
        RLGB_LEFT_PADDLE1,
        RLGB_RIGHT_PADDLE2,
        RLGB_LEFT_PADDLE2,
        RLGB_TOUCHPAD,              // Pressing the touchpad down
        RLGB_MISC2,
        RLGB_MISC3,
        RLGB_MISC4,
        RLGB_MISC5,
        RLGB_MISC6,

        // The triggers as buttons, down when they are pulled about halfway. For how far, use rlGetGamepadAxis.
        RLGB_LEFT_TRIGGER,
        RLGB_RIGHT_TRIGGER,

        RLGB_MAX
    }RLGamepadButton;

    typedef enum RLGamepadAxis
    {
        RLGA_LEFT_X = 0,
        RLGA_LEFT_Y,
        RLGA_RIGHT_X,
        RLGA_RIGHT_Y,
        RLGA_LEFT_TRIGGER,
        RLGA_RIGHT_TRIGGER,

        RLGA_MAX
    }RLGamepadAxis;

    typedef enum RLGamepadStick
    {
        RLGS_LEFT = 0,
        RLGS_RIGHT
    }RLGamepadStick;

    // Gamepads are off until this is called. Without it, the functions below act as if none is connected.
    // Those that are already connected can be used right after it. rlShutdown also shuts them down.
    // Looking for gamepads can take a quarter of a second, so call it while the game loads.
    RL_API bool rlInitGamepads(void);
    RL_API void rlShutdownGamepads(void);
    RL_API bool rlAreGamepadsReady(void);

    RL_API bool rlIsGamepadAvailable(uint32_t gamepad);

    // True for one frame, for example to pause the game when a gamepad runs out of battery
    RL_API bool rlWasGamepadConnected(uint32_t gamepad);
    RL_API bool rlWasGamepadDisconnected(uint32_t gamepad);

    // Empty if there is no such gamepad
    RL_API const char* rlGetGamepadName(uint32_t gamepad);

    // Pressed and released are true for one frame, even if the button did both within it.
    // Disconnecting a gamepad releases its buttons.
    RL_API bool rlIsGamepadButtonDown(uint32_t gamepad, RLGamepadButton button);
    RL_API bool rlIsGamepadButtonUp(uint32_t gamepad, RLGamepadButton button);
    RL_API bool rlIsGamepadButtonPressed(uint32_t gamepad, RLGamepadButton button);
    RL_API bool rlIsGamepadButtonReleased(uint32_t gamepad, RLGamepadButton button);

    // The last button that was pressed this frame, or RLGB_NONE. For screens that let the player choose the buttons.
    RL_API RLGamepadButton rlGetGamepadButtonPressed(uint32_t gamepad);

    // What is written on the button of this gamepad, for example "A" or "Cross"
    RL_API const char* rlGetGamepadButtonName(uint32_t gamepad, RLGamepadButton button);

    // The position of a stick, with a length of at most 1. Y is positive downwards, like when drawing.
    // Sticks do not rest exactly in the middle, so small movements inside the dead zone are ignored.
    RL_API RLVector2F rlGetGamepadStick(uint32_t gamepad, RLGamepadStick stick);

    // From 0 to less than 1, 0.2 if it is not set. Applies to all gamepads.
    RL_API void rlSetGamepadDeadZone(float deadZone);

    // One axis without a dead zone, from -1 to 1 for the sticks and from 0 to 1 for the triggers
    RL_API float rlGetGamepadAxis(uint32_t gamepad, RLGamepadAxis axis);

    // Both strengths are from 0 to 1. low is the heavy motor, high the light one. A new call replaces the last one.
    // Returns false if the gamepad can not vibrate.
    RL_API bool rlSetGamepadVibration(uint32_t gamepad, float low, float high, float seconds);

    // Adds support for unusual gamepads, from text in the format of SDL_GameControllerDB with one gamepad on each line.
    // Lines for other systems, or without a platform, are skipped. Call it after rlInitGamepads. Returns how many were added.
    RL_API uint32_t rlAddGamepadMappings(const char* mappings);

#if defined(__cplusplus)
}
#endif
