#include "reylib_display.h"
#include "reylib_core_data.h"
#include "reylib_gpu.h"

#include "platforms/reylib_platform.h"

static SDL_Window* GetWindow(void)
{
    return rlPlatformWindowState.GameWindow;
}

// Waits for the system to apply a change, so that the new size and position can be used right away.
// The events for it still arrive with the next frame.
static void ApplyChanges(void)
{
    SDL_SyncWindow(GetWindow());
    rlSdlUpdateWindowBounds();
}

static bool HasSdlFlags(SDL_WindowFlags flags)
{
    return GetWindow() && (SDL_GetWindowFlags(GetWindow()) & flags) != 0;
}

bool rlIsWindowReady(void)
{
    return GetWindow() != NULL;
}

RLVector2F rlGetWindowSize(void)
{
    return rlPlatformWindowState.WindowSize;
}

RLPoint2F rlGetWindowPosition(void)
{
    return rlPlatformWindowState.WindowPosition;
}

bool rlWasWindowMoved(void)
{
    return rlPlatformWindowState.WasWindowMoved;
}

bool rlWasWindowResized(void)
{
    return rlPlatformWindowState.WasWindowResized;
}

RLVector2F rlGetWindowPixelSize(void)
{
    int width = 0, height = 0;
    if (GetWindow())
        SDL_GetWindowSizeInPixels(GetWindow(), &width, &height);

    return (RLVector2F) { (float)width, (float)height };
}

float rlGetWindowScale(void)
{
    float scale = GetWindow() ? SDL_GetWindowDisplayScale(GetWindow()) : 0;
    return scale > 0 ? scale : 1;
}

void rlSetWindowSize(RLVector2F size)
{
    // Systems differ in what they do with a size for later, some forget it
    if (!GetWindow() || size.X < 1 || size.Y < 1 || HasSdlFlags(SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))
        return;

    SDL_SetWindowSize(GetWindow(), (int)size.X, (int)size.Y);
    ApplyChanges();
}

void rlSetWindowPosition(RLPoint2F position)
{
    if (!GetWindow() || HasSdlFlags(SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))
        return;

    SDL_SetWindowPosition(GetWindow(), (int)position.X, (int)position.Y);
    ApplyChanges();
}

void rlSetWindowSizeLimits(RLVector2F smallest, RLVector2F largest)
{
    if (!GetWindow())
        return;

    // SDL refuses a smallest size over the old largest one, so that has to go first
    SDL_SetWindowMinimumSize(GetWindow(), 0, 0);
    SDL_SetWindowMaximumSize(GetWindow(), 0, 0);

    SDL_SetWindowMinimumSize(GetWindow(), (int)SDL_max(smallest.X, 0.0f), (int)SDL_max(smallest.Y, 0.0f));
    SDL_SetWindowMaximumSize(GetWindow(), (int)SDL_max(largest.X, 0.0f), (int)SDL_max(largest.Y, 0.0f));
    ApplyChanges();
}

void rlSetWindowTitle(const char* title)
{
    if (GetWindow())
        SDL_SetWindowTitle(GetWindow(), title ? title : "");
}

void rlSetWindowOpacity(float opacity)
{
    if (GetWindow())
        SDL_SetWindowOpacity(GetWindow(), SDL_clamp(opacity, 0.0f, 1.0f));
}

static SDL_Surface* CreateSurface(const RLImage* image)
{
    uint32_t pixelSize = rlGetPixelFormatSize(image->Format);
    if (!image->Pixels || pixelSize == 0 || image->Width > SDL_MAX_SINT32 || image->Height > SDL_MAX_SINT32)
        return NULL;

    SDL_Surface* surface = SDL_CreateSurface((int)image->Width, (int)image->Height, SDL_PIXELFORMAT_RGBA32);
    if (!surface)
        return NULL;

    bool isGray = image->Format == RLPF_GRAY8 || image->Format == RLPF_GRAY_ALPHA8;
    bool hasAlpha = image->Format == RLPF_RGBA8 || image->Format == RLPF_GRAY_ALPHA8;

    const uint8_t* source = (const uint8_t*)image->Pixels;
    for (uint32_t y = 0; y < image->Height; y++)
    {
        uint8_t* destination = (uint8_t*)surface->pixels + (size_t)y * surface->pitch;
        for (uint32_t x = 0; x < image->Width; x++)
        {
            for (int channel = 0; channel < 3; channel++)
                destination[channel] = source[isGray ? 0 : channel];
            destination[3] = hasAlpha ? source[pixelSize - 1] : 255;

            destination += 4;
            source += pixelSize;
        }
    }
    return surface;
}

bool rlSetWindowIcon(RLImage image)
{
    return rlSetWindowIcons(&image, 1);
}

bool rlSetWindowIcons(const RLImage* images, uint32_t count)
{
    if (!GetWindow() || !images || count == 0)
        return false;

    SDL_Surface* icon = CreateSurface(&images[0]);
    bool isComplete = icon != NULL;

    for (uint32_t i = 1; isComplete && i < count; i++)
    {
        SDL_Surface* other = CreateSurface(&images[i]);
        isComplete = other && SDL_AddSurfaceAlternateImage(icon, other);

        // The icon keeps the ones that were added
        SDL_DestroySurface(other);
    }

    isComplete = isComplete && SDL_SetWindowIcon(GetWindow(), icon);
    SDL_DestroySurface(icon);
    return isComplete;
}

uint32_t rlGetWindowFlags(void)
{
    if (!GetWindow())
        return RLWF_NONE;

    SDL_WindowFlags sdlFlags = SDL_GetWindowFlags(GetWindow());
    uint32_t flags = RLWF_NONE;

    if (sdlFlags & SDL_WINDOW_RESIZABLE)
        flags |= RLWF_RESIZABLE;
    if (sdlFlags & SDL_WINDOW_FULLSCREEN)
        flags |= RLWF_FULLSCREEN;
    if (sdlFlags & SDL_WINDOW_BORDERLESS)
        flags |= RLWF_UNDECORATED;
    if (sdlFlags & SDL_WINDOW_HIDDEN)
        flags |= RLWF_HIDDEN;
    if (sdlFlags & SDL_WINDOW_MINIMIZED)
        flags |= RLWF_MINIMIZED;
    if (sdlFlags & SDL_WINDOW_MAXIMIZED)
        flags |= RLWF_MAXIMIZED;
    if (sdlFlags & SDL_WINDOW_ALWAYS_ON_TOP)
        flags |= RLWF_TOPMOST;
    if (sdlFlags & SDL_WINDOW_HIGH_PIXEL_DENSITY)
        flags |= RLWF_HIGHDPI;
    if (!rlGpuHasVsync())
        flags |= RLWF_NO_VSYNC;
    if (rlGpuGetWindowSampleCount() == SDL_GPU_SAMPLECOUNT_1)
        flags |= RLWF_NO_ANTIALIASING;

    return flags;
}

static void SetResizable(bool enabled)
{
    SDL_SetWindowResizable(GetWindow(), enabled);

#if defined(SDL_PLATFORM_WINDOWS)
    // Windows only measures the new border when the frame changes. Without this,
    // the window is a few pixels smaller after it was maximized.
    if (!HasSdlFlags(SDL_WINDOW_BORDERLESS | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED))
    {
        SDL_SetWindowBordered(GetWindow(), false);
        SDL_SetWindowBordered(GetWindow(), true);
    }
#endif
}

void rlSetWindowFlags(uint32_t flags, bool enabled)
{
    SDL_Window* window = GetWindow();
    if (!window)
        return;

    // Only what is different, showing a window again would also move it to the front
    flags &= enabled ? ~rlGetWindowFlags() : rlGetWindowFlags();

    if (flags & RLWF_NO_VSYNC)
        rlGpuSetVsync(!enabled);
    if (flags & RLWF_RESIZABLE)
        SetResizable(enabled);
    if (flags & RLWF_UNDECORATED)
        SDL_SetWindowBordered(window, !enabled);
    if (flags & RLWF_TOPMOST)
        SDL_SetWindowAlwaysOnTop(window, enabled);
    if (flags & RLWF_FULLSCREEN)
        SDL_SetWindowFullscreen(window, enabled);

    if (flags & RLWF_HIDDEN)
    {
        if (enabled)
            SDL_HideWindow(window);
        else
            SDL_ShowWindow(window);
    }

    if (enabled && (flags & RLWF_MAXIMIZED))
        SDL_MaximizeWindow(window);
    if (enabled && (flags & RLWF_MINIMIZED))
        SDL_MinimizeWindow(window);
    if (!enabled && (flags & (RLWF_MAXIMIZED | RLWF_MINIMIZED)))
        SDL_RestoreWindow(window);

    ApplyChanges();
}

void rlToggleFullscreen(void)
{
    rlSetWindowFlags(RLWF_FULLSCREEN, !rlIsWindowFullscreen());
}

bool rlIsWindowFullscreen(void)
{
    return HasSdlFlags(SDL_WINDOW_FULLSCREEN);
}

void rlMaximizeWindow(void)
{
    rlSetWindowFlags(RLWF_MAXIMIZED, true);
}

void rlMinimizeWindow(void)
{
    rlSetWindowFlags(RLWF_MINIMIZED, true);
}

void rlRestoreWindow(void)
{
    rlSetWindowFlags(RLWF_MAXIMIZED | RLWF_MINIMIZED, false);
}

bool rlIsWindowMaximized(void)
{
    return HasSdlFlags(SDL_WINDOW_MAXIMIZED);
}

bool rlIsWindowMinimized(void)
{
    return HasSdlFlags(SDL_WINDOW_MINIMIZED);
}

bool rlIsWindowHidden(void)
{
    return HasSdlFlags(SDL_WINDOW_HIDDEN);
}

void rlFocusWindow(void)
{
    if (GetWindow())
        SDL_RaiseWindow(GetWindow());
}

bool rlIsWindowFocused(void)
{
    return HasSdlFlags(SDL_WINDOW_INPUT_FOCUS);
}

void rlSetEventWaiting(bool enabled)
{
    rlPlatformWindowState.IsEventWaiting = enabled;

    // With callbacks, SDL runs the loop
    SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, enabled ? "waitevent" : NULL);
}

void* rlGetWindowHandle(void)
{
    return GetWindow();
}

// Returns NULL if there are none, SDL_free it. The main one is first.
static SDL_DisplayID* GetDisplays(uint32_t* count)
{
    int displayCount = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&displayCount);
    SDL_DisplayID primary = SDL_GetPrimaryDisplay();

    for (int i = 1; displays && i < displayCount; i++)
    {
        if (displays[i] == primary)
        {
            displays[i] = displays[0];
            displays[0] = primary;
        }
    }

    *count = displays ? (uint32_t)displayCount : 0;
    return displays;
}

// 0 if there is no such monitor
static SDL_DisplayID GetDisplay(uint32_t monitor)
{
    uint32_t count = 0;
    SDL_DisplayID* displays = GetDisplays(&count);
    SDL_DisplayID display = monitor < count ? displays[monitor] : 0;
    SDL_free(displays);
    return display;
}

static RLRectangle2F ToRectangle(const SDL_Rect* rectangle)
{
    return (RLRectangle2F) { (float)rectangle->x, (float)rectangle->y, (float)rectangle->w, (float)rectangle->h };
}

uint32_t rlGetMonitorCount(void)
{
    uint32_t count = 0;
    SDL_free(GetDisplays(&count));
    return count;
}

RLMonitor rlGetMonitor(uint32_t monitor)
{
    RLMonitor info = { 0 };
    info.Name = "";

    SDL_DisplayID display = GetDisplay(monitor);
    if (!display)
        return info;

    const char* name = SDL_GetDisplayName(display);
    if (name)
        info.Name = name;

    SDL_Rect rectangle = { 0 };
    if (SDL_GetDisplayBounds(display, &rectangle))
        info.Bounds = ToRectangle(&rectangle);

    info.UsableArea = info.Bounds;
    if (SDL_GetDisplayUsableBounds(display, &rectangle))
        info.UsableArea = ToRectangle(&rectangle);

    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display);
    if (mode)
    {
        info.PixelSize.X = SDL_roundf(mode->w * mode->pixel_density);
        info.PixelSize.Y = SDL_roundf(mode->h * mode->pixel_density);
        info.RefreshRate = mode->refresh_rate;
    }

    float scale = SDL_GetDisplayContentScale(display);
    info.Scale = scale > 0 ? scale : 1;
    return info;
}

uint32_t rlGetWindowMonitor(void)
{
    if (!GetWindow())
        return 0;

    SDL_DisplayID current = SDL_GetDisplayForWindow(GetWindow());
    uint32_t count = 0;
    uint32_t monitor = 0;
    SDL_DisplayID* displays = GetDisplays(&count);
    for (uint32_t i = 0; i < count; i++)
    {
        if (displays[i] == current)
            monitor = i;
    }
    SDL_free(displays);
    return monitor;
}

void rlSetWindowMonitor(uint32_t monitor)
{
    SDL_DisplayID display = GetDisplay(monitor);
    if (!GetWindow() || !display)
        return;

    int position = (int)SDL_WINDOWPOS_CENTERED_DISPLAY(display);
    SDL_SetWindowPosition(GetWindow(), position, position);
    ApplyChanges();
}
