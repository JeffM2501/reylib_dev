#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    typedef enum RLMouseButton
    {
        RLMB_LEFT = 1,
        RLMB_MIDDLE = 2,
        RLMB_RIGHT = 3,
        RLMB_BACK = 4,          // The first side button
        RLMB_FORWARD = 5,       // The second side button

        RLMB_MAX = 32
    }RLMouseButton;

    // The shapes of the mouse cursor that the system provides
    typedef enum RLMouseCursor
    {
        RLMC_DEFAULT = 0,
        RLMC_TEXT,
        RLMC_WAIT,
        RLMC_CROSSHAIR,
        RLMC_PROGRESS,
        RLMC_RESIZE_NWSE,
        RLMC_RESIZE_NESW,
        RLMC_RESIZE_EW,
        RLMC_RESIZE_NS,
        RLMC_MOVE,
        RLMC_NOT_ALLOWED,
        RLMC_POINTER,           // The hand shown over links and buttons

        RLMC_MAX
    }RLMouseCursor;

    // Pressed and released are true for one frame, even if the button did both within it
    RL_API bool rlIsMouseButtonDown(RLMouseButton button);
    RL_API bool rlIsMouseButtonUp(RLMouseButton button);
    RL_API bool rlIsMouseButtonPressed(RLMouseButton button);
    RL_API bool rlIsMouseButtonReleased(RLMouseButton button);

    // In the same coordinates as drawing. With a camera, use rlGetScreenToWorld2D to get the position in the world.
    RL_API RLPoint2F rlGetMousePosition(void);
    RL_API void rlSetMousePosition(RLPoint2F position);

    // How far the mouse moved since the last frame
    RL_API RLVector2F rlGetMouseDelta(void);

    // How far the wheel turned since the last frame. Y is positive away from the user, X is positive to the right.
    // Touchpads and some mice report fractions.
    RL_API RLVector2F rlGetMouseWheelMove(void);

    RL_API void rlShowCursor(void);
    RL_API void rlHideCursor(void);
    RL_API bool rlIsCursorHidden(void);

    // Hides the cursor and keeps it in the window, for games that turn the view with the mouse.
    // Use rlGetMouseDelta while it is locked, the position means nothing then.
    RL_API void rlLockCursor(void);
    RL_API void rlUnlockCursor(void);
    RL_API bool rlIsCursorLocked(void);

    RL_API bool rlIsCursorInWindow(void);

    RL_API void rlSetMouseCursor(RLMouseCursor cursor);

#if defined(__cplusplus)
}
#endif
