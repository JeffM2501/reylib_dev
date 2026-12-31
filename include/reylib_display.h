#pragma once

#include "reylib_lib_utils.h"
#include "reylib_geometry_types.h"
#include "reylib_image.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // All of these need a running app, before rlInitApp and after rlShutdown they do nothing.
    // Changes are requests to the system. It can refuse them or, on a phone for example, not have them at all.

    RL_API bool rlIsWindowReady(void);

    // In the same coordinates as drawing and the mouse
    RL_API RLVector2F rlGetWindowSize(void);
    RL_API RLPoint2F rlGetWindowPosition(void);

    // True for one frame
    RL_API bool rlWasWindowMoved(void);
    RL_API bool rlWasWindowResized(void);

    // The size in pixels, which is larger than rlGetWindowSize on some screens if the app started with RLWF_HIGHDPI.
    // Use it for a render target that has to be as sharp as the window.
    RL_API RLVector2F rlGetWindowPixelSize(void);

    // How much larger the user wants things to be on this monitor, for example 1.5 for 150%
    RL_API float rlGetWindowScale(void);

    // The size is without the border. Both are ignored while the window is fullscreen or maximized.
    RL_API void rlSetWindowSize(RLVector2F size);
    RL_API void rlSetWindowPosition(RLPoint2F position);

    // How small and large the user can make the window. 0 is no limit.
    RL_API void rlSetWindowSizeLimits(RLVector2F smallest, RLVector2F largest);

    RL_API void rlSetWindowTitle(const char* title);

    // From 0, which can not be seen, to 1
    RL_API void rlSetWindowOpacity(float opacity);

    // The image can be destroyed after this. Returns false if it could not be used.
    RL_API bool rlSetWindowIcon(RLImage image);

    // The same icon in several sizes, the first one is for a scale of 100%. The system picks the one that fits best.
    RL_API bool rlSetWindowIcons(const RLImage* images, uint32_t count);

    // The RLWF_ flags as they are now, also when the user changed them
    RL_API uint32_t rlGetWindowFlags(void);

    // Turns flags on or off, combine them with |. The others stay as they are.
    // RLWF_HIGHDPI and RLWF_NO_ANTIALIASING can only be chosen when the app starts.
    RL_API void rlSetWindowFlags(uint32_t flags, bool enabled);

    // Fullscreen is borderless at the resolution of the desktop. For a fixed resolution, draw to a render target.
    RL_API void rlToggleFullscreen(void);
    RL_API bool rlIsWindowFullscreen(void);

    // Only a window with RLWF_RESIZABLE can be maximized
    RL_API void rlMaximizeWindow(void);
    RL_API void rlMinimizeWindow(void);
    RL_API void rlRestoreWindow(void);
    RL_API bool rlIsWindowMaximized(void);
    RL_API bool rlIsWindowMinimized(void);
    RL_API bool rlIsWindowHidden(void);

    // The window that gets the keyboard input. Systems often do not let an app take it from another one.
    RL_API void rlFocusWindow(void);
    RL_API bool rlIsWindowFocused(void);

    // When on, rlEndFrame waits until there is input or another event. For tools that only change when they are used.
    // Games need it off, as nothing moves while waiting.
    RL_API void rlSetEventWaiting(bool enabled);

    // The SDL_Window*, for everything in SDL that reylib has no function for
    RL_API void* rlGetWindowHandle(void);

    typedef struct RLMonitor
    {
        const char* Name;           // Valid until the monitor is disconnected

        RLRectangle2F Bounds;       // In the same coordinates as rlSetWindowPosition
        RLRectangle2F UsableArea;   // Without the taskbar, menu bar or dock

        RLVector2F PixelSize;       // The resolution
        float RefreshRate;          // In Hz, 0 if it is not known
        float Scale;                // See rlGetWindowScale
    }RLMonitor;

    // Monitors are numbered from 0, which is the main one. The numbers can change when one is connected or disconnected.
    RL_API uint32_t rlGetMonitorCount(void);

    // Empty if there is no such monitor
    RL_API RLMonitor rlGetMonitor(uint32_t monitor);

    // The monitor that most of the window is on
    RL_API uint32_t rlGetWindowMonitor(void);

    // Centers the window on a monitor. A fullscreen window fills that monitor instead.
    RL_API void rlSetWindowMonitor(uint32_t monitor);

#if defined(__cplusplus)
}
#endif
