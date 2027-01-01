#include "reylib.h"
#include "reylib_core_data.h"
#include "reylib_gpu.h"
#include "reylib_log.h"
#include "platforms/reylib_platform.h"

RLCoreData rlCoreData;

RLPlatformConfig rlPlatformConfig = { 0 };
RLPlaformWindowState rlPlatformWindowState = { 0 };

void rlSdlUpdateKeyboardFrame(void);

// In nanoseconds, 0 without a limit
static Uint64 TargetFrameTime = 0;
static Uint64 NextFrameTime = 0;

static void LogStart(void)
{
    int version = SDL_GetVersion();

    RL_LOG_INFO("Initializing reylib");
    RL_LOG_INFO("Platform backend: %s (SDL %d.%d.%d)", SDL_GetPlatform(), SDL_VERSIONNUM_MAJOR(version), SDL_VERSIONNUM_MINOR(version), SDL_VERSIONNUM_MICRO(version));
}

static void rlInitCoreData(void)
{
    rlCoreData.WantClose = false;
}

bool rlInitApp(uint32_t width, uint32_t height, const char* name, uint32_t flags, RLFrameCallback updateCallback, RLFrameCallback renderCallback, RLFrameCallback initCallback, RLFrameCallback shutdownCallback)
{
    LogStart();
    rlInitCoreData();

    // SDL's clock may have started again since the last app
    NextFrameTime = 0;

    rlPlatformConfig.Width = width;
    rlPlatformConfig.Height = height;
    rlPlatformConfig.Init = initCallback;
    rlPlatformConfig.Update = updateCallback;
    rlPlatformConfig.Render = renderCallback;
    rlPlatformConfig.Shutdown = shutdownCallback;
    rlPlatformConfig.Flags = flags;

    SDL_strlcpy(rlPlatformConfig.WindowName, name ? name : "", MAX_WINDOW_NAME_SIZE);

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        RL_LOG_WARNING("SYSTEM: Could not start SDL: %s", SDL_GetError());
        rlCoreData.WantClose = true;
        return false;
    }

    if (rlPlatformConfig.Render)
        return SDL_EnterAppMainCallbacks(0, NULL, rlSdlInit, rlSdlIterate, rlSdlEvent, rlSdlShutdown) == 0;

    // Without a window or device the game loop has nothing to run on
    if (rlSdlInit(NULL, 0, NULL) != SDL_APP_CONTINUE)
    {
        rlCoreData.WantClose = true;
        return false;
    }

    return true;
}

bool rlInitAppSimple(uint32_t width, uint32_t height, const char* name, uint32_t flags)
{
    return rlInitApp(width, height, name, flags, NULL, NULL, NULL, NULL);
}

void rlShutdown(void)
{
    rlShutdownAudio();
    rlShutdownGamepads();
    rlSdlShutdownText();
    rlSdlShutdownMouse();
    rlShutdownText();
    rlGpuShutdown();

    if (rlPlatformWindowState.GameWindow)
    {
        SDL_DestroyWindow(rlPlatformWindowState.GameWindow);
        RL_LOG_INFO("Window closed successfully");
    }

    rlSetEventWaiting(false);
    SDL_zero(rlPlatformWindowState);
}

void rlBeginFrame(void)
{
    // drawing is recorded into the 2D batch, rlEndFrame sends it to the GPU
}

static void ClearEndOfFrameData(void)
{
    rlCoreData.WantClose = false;

    rlPlatformWindowState.WasWindowMoved = false;
    rlPlatformWindowState.WasWindowResized = false;

    rlSdlUpdateKeyboardFrame();
    rlSdlUpdateMouseFrame();
    rlSdlUpdateTextFrame();
    rlSdlUpdateGamepadFrame();
}

void rlSetTargetFPS(uint32_t fps)
{
    Uint64 frameTime = fps > 0 ? SDL_NS_PER_SECOND / fps : 0;

    // Some apps set it in every frame
    if (frameTime != TargetFrameTime && frameTime > 0)
        RL_LOG_INFO("TIMER: Target time per frame: %.3f milliseconds", frameTime / 1000000.0);

    TargetFrameTime = frameTime;
    NextFrameTime = 0;
}

void rlWaitTime(double seconds)
{
    if (seconds > 0)
        SDL_DelayPrecise((Uint64)(seconds * SDL_NS_PER_SECOND));
}

static void WaitForTargetFPS(void)
{
    if (TargetFrameTime == 0)
        return;

    // Counts from when the last frame should have ended, so that small errors do not add up.
    // After a slow frame it starts again, instead of rushing to catch up.
    Uint64 now = SDL_GetTicksNS();
    if (NextFrameTime > now)
        SDL_DelayPrecise(NextFrameTime - now);
    else
        NextFrameTime = now;

    NextFrameTime += TargetFrameTime;
}

void rlEndFrame(void)
{
    ClearEndOfFrameData();

    rlGpuPresent();
    WaitForTargetFPS();

    if (rlPlatformConfig.Render)
        return;

    if (rlPlatformWindowState.IsEventWaiting)
        SDL_WaitEvent(NULL);

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        rlSdlEvent(NULL, &event);
    }
    
    // do end frame work (like waiting)

    rlUpdateFrameTime();
}

void rlSetEventCallback(RLEventCallback callback, void* userData)
{
    rlPlatformWindowState.EventCallback = callback;
    rlPlatformWindowState.EventUserData = userData;
}

void rlUpdateFrameTime(void)
{
    double now = rlGetTime();
    rlCoreData.DeltaTime = (float)(now - rlCoreData.LastFrameTime);
    rlCoreData.LastFrameTime = now;

    // Follows changes within about half a second, at any frame rate
    float weight = SDL_min(rlCoreData.DeltaTime * 4, 1.0f);
    if (rlCoreData.AverageDeltaTime == 0)
        weight = 1;
    rlCoreData.AverageDeltaTime += (rlCoreData.DeltaTime - rlCoreData.AverageDeltaTime) * weight;
}

bool rlWantExit(void)
{
    return rlCoreData.WantClose;
}

double rlGetTime(void)
{
    return SDL_GetTicksNS() / 1000000000.0;
}

float rlGetFrameTime(void)
{
    return rlCoreData.DeltaTime;
}

uint32_t rlGetFPS(void)
{
    if (rlCoreData.AverageDeltaTime <= 0)
        return 0;

    return (uint32_t)(1.0f / rlCoreData.AverageDeltaTime + 0.5f);
}
