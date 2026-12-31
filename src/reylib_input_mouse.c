#include "reylib_input_mouse.h"

#include "platforms/reylib_platform.h"

// RLMouseCursor is passed on to SDL as it is, so both have to use the same numbers
SDL_COMPILE_TIME_ASSERT(FirstCursor, RLMC_DEFAULT == 0 && SDL_SYSTEM_CURSOR_DEFAULT == 0);
SDL_COMPILE_TIME_ASSERT(ResizeCursor, RLMC_RESIZE_NWSE == 5 && SDL_SYSTEM_CURSOR_NWSE_RESIZE == 5);
SDL_COMPILE_TIME_ASSERT(LastCursor, RLMC_POINTER == 11 && SDL_SYSTEM_CURSOR_POINTER == 11);

RLPlaformMouseState rlPlatformMouseState = { 0 };

static SDL_Cursor* Cursors[RLMC_MAX] = { 0 };

void rlSdlProcessMouseEvents(SDL_Event* event)
{
    switch (event->type)
    {
    case SDL_EVENT_MOUSE_MOTION:
        rlPlatformMouseState.Position.X = event->motion.x;
        rlPlatformMouseState.Position.Y = event->motion.y;
        rlPlatformMouseState.Delta.X += event->motion.xrel;
        rlPlatformMouseState.Delta.Y += event->motion.yrel;
        break;

    case SDL_EVENT_MOUSE_WHEEL:
        rlPlatformMouseState.WheelMove.X += event->wheel.x;
        rlPlatformMouseState.WheelMove.Y += event->wheel.y;
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.button >= RLMB_MAX)
            break;

        rlPlatformMouseState.Down[event->button.button] = event->button.down;
        if (event->button.down)
            rlPlatformMouseState.Pressed[event->button.button] = true;
        else
            rlPlatformMouseState.Released[event->button.button] = true;
        break;

    default:
        break;
    }
}

void rlSdlUpdateMouseFrame(void)
{
    SDL_zeroa(rlPlatformMouseState.Pressed);
    SDL_zeroa(rlPlatformMouseState.Released);

    rlPlatformMouseState.Delta = RLVector2FZeros;
    rlPlatformMouseState.WheelMove = RLVector2FZeros;
}

void rlSdlShutdownMouse(void)
{
    for (int i = 0; i < RLMC_MAX; i++)
    {
        if (Cursors[i])
            SDL_DestroyCursor(Cursors[i]);
        Cursors[i] = NULL;
    }

    SDL_zero(rlPlatformMouseState);
}

static bool IsValidButton(RLMouseButton button)
{
    return (int)button > 0 && (int)button < RLMB_MAX;
}

bool rlIsMouseButtonDown(RLMouseButton button)
{
    return IsValidButton(button) && rlPlatformMouseState.Down[button];
}

bool rlIsMouseButtonUp(RLMouseButton button)
{
    return !rlIsMouseButtonDown(button);
}

bool rlIsMouseButtonPressed(RLMouseButton button)
{
    return IsValidButton(button) && rlPlatformMouseState.Pressed[button];
}

bool rlIsMouseButtonReleased(RLMouseButton button)
{
    return IsValidButton(button) && rlPlatformMouseState.Released[button];
}

RLPoint2F rlGetMousePosition(void)
{
    return rlPlatformMouseState.Position;
}

void rlSetMousePosition(RLPoint2F position)
{
    if (!rlPlatformWindowState.GameWindow)
        return;

    SDL_WarpMouseInWindow(rlPlatformWindowState.GameWindow, position.X, position.Y);

    // The event for this only arrives with the next frame
    rlPlatformMouseState.Position = position;
}

RLVector2F rlGetMouseDelta(void)
{
    return rlPlatformMouseState.Delta;
}

RLVector2F rlGetMouseWheelMove(void)
{
    return rlPlatformMouseState.WheelMove;
}

void rlShowCursor(void)
{
    SDL_ShowCursor();
}

void rlHideCursor(void)
{
    SDL_HideCursor();
}

bool rlIsCursorHidden(void)
{
    return !SDL_CursorVisible() || rlIsCursorLocked();
}

void rlLockCursor(void)
{
    if (rlPlatformWindowState.GameWindow)
        SDL_SetWindowRelativeMouseMode(rlPlatformWindowState.GameWindow, true);
}

void rlUnlockCursor(void)
{
    if (rlPlatformWindowState.GameWindow)
        SDL_SetWindowRelativeMouseMode(rlPlatformWindowState.GameWindow, false);
}

bool rlIsCursorLocked(void)
{
    return rlPlatformWindowState.GameWindow && SDL_GetWindowRelativeMouseMode(rlPlatformWindowState.GameWindow);
}

bool rlIsCursorInWindow(void)
{
    return rlPlatformWindowState.GameWindow && SDL_GetMouseFocus() == rlPlatformWindowState.GameWindow;
}

void rlSetMouseCursor(RLMouseCursor cursor)
{
    if ((int)cursor < 0 || cursor >= RLMC_MAX || !rlPlatformWindowState.GameWindow)
        return;

    if (!Cursors[cursor])
        Cursors[cursor] = SDL_CreateSystemCursor((SDL_SystemCursor)cursor);

    if (Cursors[cursor])
        SDL_SetCursor(Cursors[cursor]);
}
