#include "reylib.h"
#include "reylib_core_data.h"
#include "reylib_gpu.h"
#include "reylib_log.h"

#include "platforms/reylib_platform.h"

void rlSdlProcessKeyEvents(SDL_Event* event);


static SDL_WindowFlags GetSdlWindowFlags(uint32_t flags)
{
    SDL_WindowFlags sdlFlags = 0;

    if (flags & RLWF_RESIZABLE)
        sdlFlags |= SDL_WINDOW_RESIZABLE;
    if (flags & RLWF_FULLSCREEN)
        sdlFlags |= SDL_WINDOW_FULLSCREEN;
    if (flags & RLWF_UNDECORATED)
        sdlFlags |= SDL_WINDOW_BORDERLESS;
    if (flags & RLWF_HIDDEN)
        sdlFlags |= SDL_WINDOW_HIDDEN;
    if (flags & RLWF_MINIMIZED)
        sdlFlags |= SDL_WINDOW_MINIMIZED;
    if (flags & RLWF_MAXIMIZED)
        sdlFlags |= SDL_WINDOW_MAXIMIZED;
    if (flags & RLWF_TOPMOST)
        sdlFlags |= SDL_WINDOW_ALWAYS_ON_TOP;
    if (flags & RLWF_HIGHDPI)
        sdlFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    return sdlFlags;
}

void rlSdlUpdateWindowBounds(void)
{
    int x, y;
    if (SDL_GetWindowSize(rlPlatformWindowState.GameWindow, &x, &y))
    {
        rlPlatformWindowState.WindowSize.X = (float)x;
        rlPlatformWindowState.WindowSize.Y = (float)y;
    }

    if (SDL_GetWindowPosition(rlPlatformWindowState.GameWindow, &x, &y))
    {
        rlPlatformWindowState.WindowPosition.X = (float)x;
        rlPlatformWindowState.WindowPosition.Y = (float)y;
    }
}

static void LogDisplay(void)
{
    SDL_Window* window = rlPlatformWindowState.GameWindow;
    bool isHighDpi = rlPlatformConfig.Flags & RLWF_HIGHDPI;

    RL_LOG_INFO("DISPLAY: Window initialized successfully%s", isHighDpi ? " (HighDPI)" : "");

    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    if (mode)
        RL_LOG_INFO("    > Display size: %d x %d", mode->w, mode->h);

    int width = 0, height = 0;
    if (SDL_GetWindowSize(window, &width, &height))
        RL_LOG_INFO("    > Screen size:  %d x %d", width, height);
    if (SDL_GetWindowSizeInPixels(window, &width, &height))
        RL_LOG_INFO("    > Render size:  %d x %d", width, height);
}

static void LogWorkingDirectory(void)
{
    char* directory = SDL_GetCurrentDirectory();
    if (directory)
        RL_LOG_INFO("SYSTEM: Working Directory: %s", directory);
    SDL_free(directory);
}

SDL_AppResult rlSdlInit(void** appstate, int argc, char* argv[])
{
    rlPlatformWindowState.GameWindow = SDL_CreateWindow(rlPlatformConfig.WindowName, rlPlatformConfig.Width, rlPlatformConfig.Height, GetSdlWindowFlags(rlPlatformConfig.Flags));

    if (!rlPlatformWindowState.GameWindow)
    {
        RL_LOG_WARNING("DISPLAY: Could not create the window: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    bool vsync = !(rlPlatformConfig.Flags & RLWF_NO_VSYNC);
    bool antialiasing = !(rlPlatformConfig.Flags & RLWF_NO_ANTIALIASING);
    if (!rlGpuInit(rlPlatformWindowState.GameWindow, vsync, antialiasing))
    {
        RL_LOG_WARNING("GPU: Could not start SDL_GPU: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    rlSdlUpdateWindowBounds();
    LogDisplay();
    rlGpuLogDevice();
    LogWorkingDirectory();

    SDL_GetMouseState(&rlPlatformMouseState.Position.X, &rlPlatformMouseState.Position.Y);

    // The window and device are ready, so the callback can load textures and ask for the window size
    if (rlPlatformConfig.Init && rlPlatformConfig.Init())
        return SDL_APP_SUCCESS;

    rlCoreData.LastFrameTime = rlGetTime();
    rlCoreData.DeltaTime = 0;
    rlCoreData.AverageDeltaTime = 0;

    return SDL_APP_CONTINUE;
}

SDL_AppResult rlSdlIterate(void* appstate)
{
    if (rlPlatformConfig.Render == NULL)
        return SDL_APP_FAILURE;

    rlUpdateFrameTime();

    bool exit = false;

    if (rlPlatformConfig.Update)
        exit = rlPlatformConfig.Update();
    
    if (!exit)
    {
        rlBeginFrame();
        exit = rlPlatformConfig.Render();
        rlEndFrame();
    }

    return exit ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

SDL_AppResult rlSdlEvent(void* appstate, SDL_Event* event)
{
    switch (event->type)
    {
    case SDL_EVENT_QUIT:
        rlCoreData.WantClose = true;
        break;

    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_WHEEL:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        rlSdlProcessMouseEvents(event);
        break;

    case SDL_EVENT_WINDOW_RESIZED:
        rlSdlUpdateWindowBounds();
        rlPlatformWindowState.WasWindowResized = true;
        break;

    case SDL_EVENT_WINDOW_MOVED:
        rlSdlUpdateWindowBounds();
        rlPlatformWindowState.WasWindowMoved = true;
        break;

    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        rlSdlProcessKeyEvents(event);
        rlSdlProcessTextEvents(event);
        break;

    case SDL_EVENT_TEXT_EDITING:
    case SDL_EVENT_TEXT_INPUT:
        rlSdlProcessTextEvents(event);
        break;

    case SDL_EVENT_GAMEPAD_ADDED:
    case SDL_EVENT_GAMEPAD_REMOVED:
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        rlSdlProcessGamepadEvents(event);
        break;

    default:
        break;
    }

    if (rlPlatformWindowState.EventCallback)
        rlPlatformWindowState.EventCallback(event, rlPlatformWindowState.EventUserData);

    return SDL_APP_CONTINUE;
}

void rlSdlShutdown(void* appstate, SDL_AppResult result)
{
    if (rlPlatformConfig.Shutdown)
    {
        rlPlatformConfig.Shutdown();
    }

    // SDL quits after this callback, so the device has to go first
    rlShutdown();
}
