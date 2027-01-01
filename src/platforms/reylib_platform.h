#pragma once

#include "reylib_app.h"
#include "reylib_geometry_types.h"
#include "reylib_input_keyboard.h"
#include "reylib_input_mouse.h"

 // SDL Platform data

#include "SDL3/SDL.h"

#define SDL_MAIN_HANDLED
#include "SDL3/SDL_main.h"

#define MAX_WINDOW_NAME_SIZE 256

typedef struct RLPlatformConfig
{
    RLFrameCallback Init;
    RLFrameCallback Update;
    RLFrameCallback Render;
    RLFrameCallback Shutdown;

    uint32_t Flags;

    char WindowName[MAX_WINDOW_NAME_SIZE];

    uint32_t Width;
    uint32_t Height;
}RLPlatformConfig;
extern RLPlatformConfig rlPlatformConfig;

typedef struct RLPlaformWindowState
{
    SDL_Window* GameWindow;

    RLPoint2F WindowPosition;
    RLPoint2F WindowSize;

    bool WasWindowResized;
    bool WasWindowMoved;

    // rlEndFrame waits for an event
    bool IsEventWaiting;

    // Gets every event after reylib, NULL without one
    RLEventCallback EventCallback;
    void* EventUserData;
}RLPlaformWindowState;
extern RLPlaformWindowState rlPlatformWindowState;

#define MAX_KEY_EVENT_SIZE 64

typedef struct RLPlaformKeyboardEvent
{
    RLKeyboardPhysicalKey Key;
    bool Down;
}RLPlaformKeyboardEvent;

typedef struct RLPlaformKeyboardState
{
    bool Down[RLPK_MAX];

    // What happened this frame, a quick tap sets both
    bool Pressed[RLPK_MAX];
    bool Released[RLPK_MAX];
    bool Repeated[RLPK_MAX];

    RLPlaformKeyboardEvent KeyEventMap[MAX_KEY_EVENT_SIZE];
    uint32_t KeyEventMapSize;
}RLPlaformKeyboardState;
extern RLPlaformKeyboardState rlPlatformKeyboardState;

typedef struct RLPlaformMouseState
{
    RLPoint2F Position;

    // These add up over a frame
    RLVector2F Delta;
    RLVector2F WheelMove;
    bool Pressed[RLMB_MAX];
    bool Released[RLMB_MAX];

    bool Down[RLMB_MAX];
}RLPlaformMouseState;
extern RLPlaformMouseState rlPlatformMouseState;

void rlSdlProcessMouseEvents(SDL_Event* event);
void rlSdlUpdateMouseFrame(void);
void rlSdlShutdownMouse(void);

void rlSdlProcessTextEvents(SDL_Event* event);
void rlSdlUpdateTextFrame(void);
void rlSdlShutdownText(void);

void rlSdlProcessGamepadEvents(SDL_Event* event);
void rlSdlUpdateGamepadFrame(void);

// Reads the size and position of the window
void rlSdlUpdateWindowBounds(void);

SDL_AppResult rlSdlInit(void** appstate, int argc, char* argv[]);

SDL_AppResult rlSdlIterate(void* appstate);

SDL_AppResult rlSdlEvent(void* appstate, SDL_Event* event);

void rlSdlShutdown(void* appstate, SDL_AppResult result);
