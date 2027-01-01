#pragma once

// Runs a program without anybody in front of it: plays input, saves screenshots and quits. For tests and AI tools.
// It is not part of reylib. premake includes it in every example, so that they do not have to know about it.
//
// tools/run_example.py is the easy way to use it. It does nothing unless the environment variable REYLIB_CAPTURE is set.
// That has one command on each line, or with ; between them. Each begins with the frame it is for, the first one is 1:
//
//     10 press Space           Down in this frame, and up in the next one
//     10 down Left Shift       Until there is an up. Keys have the names of SDL_GetScancodeFromName.
//     40 up Left Shift
//     10 press left-button     The mouse buttons are left-button, middle-button and right-button
//     10 mouse 400 300         Moves the mouse there
//     10 wheel -1
//     10 type Hello            Typed text, for programs that use rlStartTextInput
//     60 shot picture.png      What is in the window at the end of the frame
//     60 quit                  Also happens after the last command
//
// While it runs:
//  - The window is hidden, unless REYLIB_CAPTURE_SHOW is set. Real input is ignored.
//  - Every frame takes 1/60 of a second for the program, however long it really takes. So the result is the same every time,
//    except for programs that use the time of day, threads, real timers or the position of music. In 3D the GPU can round
//    a few pixels differently, so do not compare pictures byte by byte.
//  - Input can not come before frame 2.
//
// For your own game: include this after reylib.h in every file that uses it, and define CAPTURE_IMPLEMENTATION before it in exactly one.
// That file needs SDL3 and the external folder in its include path. If another file already has the implementation of
// reylib_io_image_save.h, define CAPTURE_NO_IMAGE_SAVE too.

#include "reylib.h"

#if defined(__cplusplus)
extern "C" {
#endif

bool captureInitApp(uint32_t width, uint32_t height, const char* name, uint32_t flags, RLFrameCallback updateCallback, RLFrameCallback renderCallback, RLFrameCallback initCallback, RLFrameCallback shutdownCallback);
bool captureInitAppSimple(uint32_t width, uint32_t height, const char* name, uint32_t flags);
void captureEndFrame(void);
bool captureWantExit(void);
double captureGetTime(void);
float captureGetFrameTime(void);
uint32_t captureGetFPS(void);
void captureDrawFPS(RLPoint2F position, RLColor color);
void captureWaitTime(double seconds);
void captureSetTargetFPS(uint32_t fps);
void captureSetEventWaiting(bool enabled);
bool captureIsCursorInWindow(void);

#if defined(__cplusplus)
}
#endif

#if defined(CAPTURE_IMPLEMENTATION)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "SDL3/SDL.h"

#if !defined(CAPTURE_NO_IMAGE_SAVE)
#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
#endif
#include "reylib_io_image_save.h"
#undef REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION      // Programs can still define it, the second one does nothing

#define CAPTURE_MAX_COMMANDS 512
#define CAPTURE_FRAME_TIME (1.0 / 60.0)

typedef enum CaptureAction
{
    CAPTURE_DOWN,
    CAPTURE_UP,
    CAPTURE_MOUSE,
    CAPTURE_WHEEL,
    CAPTURE_TYPE,
    CAPTURE_SHOT,
    CAPTURE_QUIT
}CaptureAction;

typedef struct CaptureCommand
{
    uint32_t Frame;
    CaptureAction Action;
    SDL_Scancode Key;
    uint8_t Button;             // 0 if it is a key
    float X, Y;
    char Text[1024];
}CaptureCommand;

static struct
{
    bool IsChecked;
    bool IsOn;
    bool WantExit;
    bool HasMouse;
    uint32_t Frame;             // The one that is being drawn, from 1
    uint32_t LastFrame;
    double WaitedTime;
    float MouseX, MouseY;
    RLFrameCallback Render;
    CaptureCommand Commands[CAPTURE_MAX_COMMANDS];
    uint32_t CommandCount;
}Capture;

static void captureFail(const char* message, const char* detail)
{
    fprintf(stderr, "CAPTURE: %s: %s\n", message, detail);
    exit(2);
}

static CaptureCommand* captureAdd(uint32_t frame, CaptureAction action)
{
    if (Capture.CommandCount == CAPTURE_MAX_COMMANDS)
        captureFail("too many commands", "the limit is 512");

    CaptureCommand* command = &Capture.Commands[Capture.CommandCount++];
    command->Frame = frame;
    command->Action = action;
    Capture.LastFrame = SDL_max(Capture.LastFrame, frame);
    return command;
}

static void captureParseLine(const char* line)
{
    unsigned int frame = 0;
    char word[16] = "";
    int length = 0;
    if (SDL_sscanf(line, "%u %15s%n", &frame, word, &length) < 2 || frame == 0)
        captureFail("this is not a frame and a command", line);

    const char* rest = line + length;
    while (*rest == ' ')
        rest++;

    bool isPress = SDL_strcmp(word, "press") == 0;
    bool isDown = SDL_strcmp(word, "down") == 0;
    if (isPress || isDown || SDL_strcmp(word, "up") == 0)
    {
        uint8_t button = 0;
        SDL_Scancode key = SDL_SCANCODE_UNKNOWN;
        if (SDL_strcmp(rest, "left-button") == 0)
            button = SDL_BUTTON_LEFT;
        else if (SDL_strcmp(rest, "middle-button") == 0)
            button = SDL_BUTTON_MIDDLE;
        else if (SDL_strcmp(rest, "right-button") == 0)
            button = SDL_BUTTON_RIGHT;
        else if ((key = SDL_GetScancodeFromName(rest)) == SDL_SCANCODE_UNKNOWN)
            captureFail("there is no key with this name", line);

        frame = SDL_max(frame, 2);
        CaptureCommand* command = captureAdd(frame, isPress || isDown ? CAPTURE_DOWN : CAPTURE_UP);
        command->Key = key;
        command->Button = button;
        if (isPress)
        {
            command = captureAdd(frame + 1, CAPTURE_UP);
            command->Key = key;
            command->Button = button;
        }
    }
    else if (SDL_strcmp(word, "mouse") == 0)
    {
        CaptureCommand* command = captureAdd(SDL_max(frame, 2), CAPTURE_MOUSE);
        if (SDL_sscanf(rest, "%f %f", &command->X, &command->Y) != 2)
            captureFail("mouse needs two numbers", line);
    }
    else if (SDL_strcmp(word, "wheel") == 0)
    {
        CaptureCommand* command = captureAdd(SDL_max(frame, 2), CAPTURE_WHEEL);
        if (SDL_sscanf(rest, "%f", &command->Y) != 1)
            captureFail("wheel needs a number", line);
    }
    else if (SDL_strcmp(word, "type") == 0 || SDL_strcmp(word, "shot") == 0)
    {
        bool isShot = word[0] == 's';
        CaptureCommand* command = captureAdd(isShot ? frame : SDL_max(frame, 2), isShot ? CAPTURE_SHOT : CAPTURE_TYPE);
        if (!*rest || SDL_strlcpy(command->Text, rest, sizeof(command->Text)) >= sizeof(command->Text))
            captureFail("the text is missing or too long", line);
    }
    else if (SDL_strcmp(word, "quit") == 0)
        captureAdd(frame, CAPTURE_QUIT);
    else
        captureFail("there is no such command", line);
}

static bool captureIsOn(void)
{
    if (Capture.IsChecked)
        return Capture.IsOn;
    Capture.IsChecked = true;

    const char* script = SDL_getenv("REYLIB_CAPTURE");
    if (!script || !*script)
        return false;

    while (*script)
    {
        char line[1100];
        size_t length = strcspn(script, ";\r\n");
        if (length >= sizeof(line))
            captureFail("a line is too long", script);
        SDL_memcpy(line, script, length);
        line[length] = 0;
        if (line[strspn(line, " ")])
            captureParseLine(line);
        script += length;
        script += strspn(script, ";\r\n");
    }

    Capture.IsOn = Capture.CommandCount > 0;
    Capture.Frame = 1;
    return Capture.IsOn;
}

// Keeps out the real keyboard, mouse and gamepads. SDL_PeepEvents adds events without asking this.
static bool SDLCALL captureFilter(void* userData, SDL_Event* event)
{
    (void)userData;
    return event->type < SDL_EVENT_KEY_DOWN || event->type >= SDL_EVENT_FINGER_DOWN;
}

static void captureSendInput(const CaptureCommand* command)
{
    SDL_Event event;
    SDL_zero(event);
    SDL_WindowID window = SDL_GetWindowID((SDL_Window*)rlGetWindowHandle());
    bool isDown = command->Action == CAPTURE_DOWN;

    if (command->Action == CAPTURE_MOUSE)
    {
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.windowID = window;
        event.motion.x = command->X;
        event.motion.y = command->Y;
        event.motion.xrel = command->X - Capture.MouseX;
        event.motion.yrel = command->Y - Capture.MouseY;
        Capture.MouseX = command->X;
        Capture.MouseY = command->Y;
        Capture.HasMouse = true;
    }
    else if (command->Action == CAPTURE_WHEEL)
    {
        event.type = SDL_EVENT_MOUSE_WHEEL;
        event.wheel.windowID = window;
        event.wheel.y = command->Y;
    }
    else if (command->Action == CAPTURE_TYPE)
    {
        event.type = SDL_EVENT_TEXT_INPUT;
        event.text.windowID = window;
        event.text.text = command->Text;
    }
    else if (command->Button)
    {
        event.type = isDown ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = window;
        event.button.button = command->Button;
        event.button.down = isDown;
        event.button.clicks = 1;
        event.button.x = Capture.MouseX;
        event.button.y = Capture.MouseY;
    }
    else
    {
        // For rlIsKeyModifierDown, which asks SDL
        SDL_Keymod modifier = SDL_KMOD_NONE;
        switch (command->Key)
        {
        case SDL_SCANCODE_LSHIFT: modifier = SDL_KMOD_LSHIFT; break;
        case SDL_SCANCODE_RSHIFT: modifier = SDL_KMOD_RSHIFT; break;
        case SDL_SCANCODE_LCTRL: modifier = SDL_KMOD_LCTRL; break;
        case SDL_SCANCODE_RCTRL: modifier = SDL_KMOD_RCTRL; break;
        case SDL_SCANCODE_LALT: modifier = SDL_KMOD_LALT; break;
        case SDL_SCANCODE_RALT: modifier = SDL_KMOD_RALT; break;
        default: break;
        }
        SDL_Keymod modifiers = SDL_GetModState();
        SDL_SetModState((SDL_Keymod)(isDown ? modifiers | modifier : modifiers & ~modifier));

        event.type = isDown ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        event.key.windowID = window;
        event.key.scancode = command->Key;
        event.key.key = SDL_GetKeyFromScancode(command->Key, SDL_KMOD_NONE, false);
        event.key.mod = SDL_GetModState();
        event.key.down = isDown;
    }

    if (SDL_PeepEvents(&event, 1, SDL_ADDEVENT, 0, 0) != 1)
        captureFail("could not send input", SDL_GetError());
}

// After the program has drawn a frame, and before it is shown
static void captureFinishFrame(void)
{
    for (uint32_t i = 0; i < Capture.CommandCount; i++)
    {
        const CaptureCommand* command = &Capture.Commands[i];
        if (command->Action == CAPTURE_SHOT && command->Frame == Capture.Frame)
        {
            RLImage image = rlTakeScreenshot();
            if (!image.Pixels || !rlSaveImage(image, command->Text))
                captureFail("could not save the picture", command->Text);
            rlDestroyImage(image);
        }
        else if (command->Action == CAPTURE_QUIT && command->Frame <= Capture.Frame)
            Capture.WantExit = true;
        else if (command->Action < CAPTURE_SHOT && command->Frame == Capture.Frame + 1)
            captureSendInput(command);
    }

    if (Capture.Frame >= Capture.LastFrame)
        Capture.WantExit = true;
    Capture.Frame++;
}

static bool captureRender(void)
{
    bool wantExit = Capture.Render();
    captureFinishFrame();
    return wantExit || Capture.WantExit;
}

bool captureInitApp(uint32_t width, uint32_t height, const char* name, uint32_t flags, RLFrameCallback updateCallback, RLFrameCallback renderCallback, RLFrameCallback initCallback, RLFrameCallback shutdownCallback)
{
    if (captureIsOn())
    {
        flags |= RLWF_NO_VSYNC;
        if (!SDL_getenv("REYLIB_CAPTURE_SHOW"))
            flags = (flags & ~(uint32_t)RLWF_FULLSCREEN) | RLWF_HIDDEN;
        SDL_SetEventFilter(captureFilter, NULL);

        Capture.Render = renderCallback;
        if (renderCallback)
            renderCallback = captureRender;
    }
    return rlInitApp(width, height, name, flags, updateCallback, renderCallback, initCallback, shutdownCallback);
}

bool captureInitAppSimple(uint32_t width, uint32_t height, const char* name, uint32_t flags)
{
    return captureInitApp(width, height, name, flags, NULL, NULL, NULL, NULL);
}

void captureEndFrame(void)
{
    if (captureIsOn())
        captureFinishFrame();
    rlEndFrame();
}

bool captureWantExit(void)
{
    return Capture.WantExit || rlWantExit();
}

double captureGetTime(void)
{
    return captureIsOn() ? (Capture.Frame - 1) * CAPTURE_FRAME_TIME + Capture.WaitedTime : rlGetTime();
}

float captureGetFrameTime(void)
{
    if (!captureIsOn())
        return rlGetFrameTime();
    return Capture.Frame > 1 ? (float)CAPTURE_FRAME_TIME : 0;
}

uint32_t captureGetFPS(void)
{
    return captureIsOn() ? 60 : rlGetFPS();
}

void captureDrawFPS(RLPoint2F position, RLColor color)
{
    if (captureIsOn())
        rlDrawText(NULL, "60 FPS", position, 20, color);
    else
        rlDrawFPS(position, color);
}

void captureWaitTime(double seconds)
{
    if (!captureIsOn())
        rlWaitTime(seconds);
    else if (seconds > 0)
        Capture.WaitedTime += seconds;
}

void captureSetTargetFPS(uint32_t fps)
{
    if (!captureIsOn())
        rlSetTargetFPS(fps);
}

void captureSetEventWaiting(bool enabled)
{
    if (!captureIsOn())
        rlSetEventWaiting(enabled);
}

bool captureIsCursorInWindow(void)
{
    return captureIsOn() ? Capture.HasMouse : rlIsCursorInWindow();
}

#endif

// From here on the program calls the functions above
#define rlInitApp captureInitApp
#define rlInitAppSimple captureInitAppSimple
#define rlEndFrame captureEndFrame
#define rlWantExit captureWantExit
#define rlGetTime captureGetTime
#define rlGetFrameTime captureGetFrameTime
#define rlGetFPS captureGetFPS
#define rlDrawFPS captureDrawFPS
#define rlWaitTime captureWaitTime
#define rlSetTargetFPS captureSetTargetFPS
#define rlSetEventWaiting captureSetEventWaiting
#define rlIsCursorInWindow captureIsCursorInWindow
