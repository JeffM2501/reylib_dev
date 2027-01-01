#pragma once

#include "reylib_lib_utils.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Options for the flags parameter of rlInitApp, combine them with |. To change them later, see rlSetWindowFlags.
    typedef enum RLWindowFlags
    {
        RLWF_NONE = 0,
        RLWF_RESIZABLE = 1 << 0,
        RLWF_FULLSCREEN = 1 << 1,       // borderless at desktop resolution
        RLWF_UNDECORATED = 1 << 2,
        RLWF_HIDDEN = 1 << 3,
        RLWF_MINIMIZED = 1 << 4,
        RLWF_MAXIMIZED = 1 << 5,
        RLWF_TOPMOST = 1 << 6,
        RLWF_HIGHDPI = 1 << 7,
        RLWF_NO_VSYNC = 1 << 8,         // ignored if the system can only present with vsync
        RLWF_NO_ANTIALIASING = 1 << 9   // hard edges on shapes and turned textures, a little faster
    }RLWindowFlags;

    // Return true to exit the app
    typedef bool(*RLFrameCallback)(void);

    union SDL_Event;

    // Include SDL3/SDL.h to read the event
    typedef void(*RLEventCallback)(const union SDL_Event* event, void* userData);

    // Both return false if the app could not start. rlWantExit is then already true, so a game loop will not run.
    // With a render callback, rlInitApp runs the whole app and only returns after it has closed.
    RL_API bool rlInitApp(uint32_t width, uint32_t height, const char* name, uint32_t flags, RLFrameCallback updateCallback, RLFrameCallback renderCallback, RLFrameCallback initCallback, RLFrameCallback shutdownCallback);
    RL_API bool rlInitAppSimple(uint32_t width, uint32_t height, const char* name, uint32_t flags);

    RL_API void rlShutdown(void);

    RL_API void rlBeginFrame(void);
    RL_API void rlEndFrame(void);

    RL_API bool rlWantExit(void);

    // Called for every SDL event, also those that reylib does not use, for libraries and apps that need more than the input functions.
    // reylib has already handled the event then, and the event is only valid during the call.
    // Can be set before rlInitApp, NULL turns it off. rlShutdown also does.
    RL_API void rlSetEventCallback(RLEventCallback callback, void* userData);

    // Both are in seconds
    RL_API double rlGetTime(void);
    RL_API float rlGetFrameTime(void);

    // Waits at the end of each frame, so that there are not more than this many per second. 0 turns it off.
    // It does not replace vsync, which already limits an app to the refresh rate of the screen and moves smoother.
    RL_API void rlSetTargetFPS(uint32_t fps);

    RL_API void rlWaitTime(double seconds);

    // Frames per second, averaged over about half a second
    RL_API uint32_t rlGetFPS(void);

#if defined(__cplusplus)
}
#endif
