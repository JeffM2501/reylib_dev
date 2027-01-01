#pragma once

// Small helpers that several examples need. They are not part of reylib, copy what you like.
//
// The pictures, sounds and models of the examples are made in code, so that they do not need any files.

#include "reylib.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Like printf, but returns the text. It is valid until this was called 8 more times.
static inline const char* exText(const char* format, ...)
{
    static char buffers[8][512];
    static int next = 0;
    char* buffer = buffers[next];
    next = (next + 1) % 8;

    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffers[0]), format, args);
    va_end(args);
    return buffer;
}

// Both ends are included
static inline int exRandom(int lowest, int highest)
{
    return lowest + rand() % (highest - lowest + 1);
}

static inline float exRandomFloat(float lowest, float highest)
{
    return lowest + (highest - lowest) * ((float)rand() / (float)RAND_MAX);
}

static inline void exDrawTextCentered(const char* text, float centerX, float y, float size, RLColor color)
{
    rlDrawText(NULL, text, (RLPoint2F){ floorf(centerX - rlMeasureText(NULL, text, size).X / 2), y }, size, color);
}

// Returns true when it is clicked
static inline bool exButton(RLRectangle2F area, const char* label)
{
    bool isUnderMouse = rlCheckCollisionPointRectangle(rlGetMousePosition(), area);
    rlDrawRectangleRounded(area, 5, isUnderMouse ? SKYBLUE : LIGHTGRAY);
    rlDrawRectangleRoundedOutline(area, 5, 1, GRAY);
    exDrawTextCentered(label, area.X + area.Width / 2, floorf(area.Y + area.Height / 2 - 5), 10, BLACK);
    return isUnderMouse && rlIsMouseButtonPressed(RLMB_LEFT);
}

// Both return the new value
static inline bool exCheckBox(RLPoint2F position, const char* label, bool isOn)
{
    RLRectangle2F box = { position.X, position.Y, 18, 18 };
    RLRectangle2F area = { position.X, position.Y, 26 + rlMeasureText(NULL, label, 10).X, 18 };
    rlDrawRectangle(box, WHITE);
    rlDrawRectangleOutline(box, 2, GRAY);
    if (isOn)
        rlDrawRectangle((RLRectangle2F){ box.X + 4, box.Y + 4, 10, 10 }, BLUE);
    rlDrawText(NULL, label, (RLPoint2F){ box.X + 26, box.Y + 4 }, 10, GRAY);
    return rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointRectangle(rlGetMousePosition(), area) ? !isOn : isOn;
}

static inline float exSlider(RLRectangle2F area, const char* label, float value, float lowest, float highest)
{
    if (rlIsMouseButtonDown(RLMB_LEFT) && rlCheckCollisionPointRectangle(rlGetMousePosition(), area))
        value = rlClamp(rlRemap(rlGetMousePosition().X, area.X + 4, area.X + area.Width - 4, lowest, highest), lowest, highest);

    rlDrawRectangleRounded(area, 4, LIGHTGRAY);
    rlDrawRectangleRounded((RLRectangle2F){ area.X, area.Y, area.Width * rlNormalize(value, lowest, highest), area.Height }, 4, SKYBLUE);
    rlDrawText(NULL, exText("%s: %.2f", label, value), (RLPoint2F){ area.X + 6, floorf(area.Y + area.Height / 2 - 5) }, 10, BLACK);
    return value;
}

// Looks around a 3d scene: drag with the left or right button, zoom with the wheel. Until then it turns on its own.
static inline void exOrbitCamera(RLCamera3D* camera)
{
    static bool isUsed = false;
    float wheel = rlGetMouseWheelMove().Y;
    bool isDragging = rlIsMouseButtonDown(RLMB_LEFT) || rlIsMouseButtonDown(RLMB_RIGHT);
    isUsed = isUsed || isDragging || wheel != 0;

    RLVector2F move = rlGetMouseDelta();
    if (!isUsed)
        rlOrbitCamera3D(camera, 15 * rlGetFrameTime(), 0, 1);
    else
        rlOrbitCamera3D(camera, isDragging ? move.X * 0.3f : 0, isDragging ? -move.Y * 0.3f : 0, powf(0.9f, wheel));
}

// Makes a mesh, and destroys the data that it was made from
static inline RLMesh exMakeMesh(RLMeshData data)
{
    RLMesh mesh = rlLoadMeshFromData(data);
    rlDestroyMeshData(data);
    return mesh;
}

// The same for a texture
static inline RLTexture exMakeTexture(RLImage image)
{
    RLTexture texture = rlLoadTextureFromImage(image);
    rlDestroyImage(image);
    return texture;
}

// A landscape at sunset, as a picture to try things on
static inline RLImage exMakePicture(uint32_t width, uint32_t height)
{
    float w = (float)width, h = (float)height;
    RLImage image = rlNewImage(width, height, false, BLACK);

    rlBeginImage(image);
    rlDrawRectangleGradient((RLRectangle2F){ 0, 0, w, h * 0.7f }, DARKBLUE, DARKPURPLE, ORANGE, GOLD);
    rlDrawCircle((RLPoint2F){ w * 0.68f, h * 0.5f }, h * 0.13f, (RLColor){ 255, 240, 170, 255 });
    for (int i = 0; i < 5; i++)
    {
        float x = w * (i * 0.26f - 0.05f), top = h * (0.3f + 0.13f * (i % 3));
        rlDrawTriangle((RLPoint2F){ x, top }, (RLPoint2F){ x - w * 0.24f, h * 0.72f }, (RLPoint2F){ x + w * 0.24f, h * 0.72f }, i % 2 ? (RLColor){ 92, 60, 120, 255 } : (RLColor){ 70, 50, 105, 255 });
    }
    rlDrawRectangleGradient((RLRectangle2F){ 0, h * 0.7f, w, h * 0.3f }, LIME, DARKGREEN, (RLColor){ 10, 50, 30, 255 }, DARKGREEN);
    for (int i = 0; i < 9; i++)
    {
        float x = w * (0.06f + i * 0.115f), y = h * (0.8f + 0.06f * (i * 5 % 4)), size = h * 0.11f;
        rlDrawRectangle((RLRectangle2F){ x - size * 0.1f, y, size * 0.2f, size * 0.5f }, DARKBROWN);
        rlDrawTriangle((RLPoint2F){ x, y - size }, (RLPoint2F){ x - size * 0.5f, y + size * 0.1f }, (RLPoint2F){ x + size * 0.5f, y + size * 0.1f }, (RLColor){ 20, 80, 50, 255 });
    }
    rlEndImage();
    return image;
}

// A robot that walks to the right, in 6 pictures of 32 x 32 pixels next to each other
static inline RLImage exMakeRobotSheet(void)
{
    RLImage image = rlNewImage(192, 32, true, BLANK);
    rlBeginImage(image);
    for (int i = 0; i < 6; i++)
    {
        float x = i * 32.0f, step = sinf(i * 2 * RL_PI / 6) * 5, y = i % 3 == 1 ? 1.0f : 0.0f;
        rlDrawLine((RLPoint2F){ x + 14, 22 + y }, (RLPoint2F){ x + 14 - step, 31 }, 3, DARKGRAY);
        rlDrawLine((RLPoint2F){ x + 18, 22 + y }, (RLPoint2F){ x + 18 + step, 31 }, 3, GRAY);
        rlDrawRectangle((RLRectangle2F){ x + 9, 12 + y, 14, 11 }, ORANGE);
        rlDrawRectangle((RLRectangle2F){ x + 9, 20 + y, 14, 3 }, BROWN);
        rlDrawRectangle((RLRectangle2F){ x + 10, 3 + y, 13, 8 }, SKYBLUE);
        rlDrawRectangle((RLRectangle2F){ x + 18, 5 + y, 3, 3 }, WHITE);
        rlDrawRectangle((RLRectangle2F){ x + 20, 6 + y, 1, 2 }, BLACK);
        rlDrawRectangle((RLRectangle2F){ x + 15, y, 1, 3 }, RED);
        rlDrawLine((RLPoint2F){ x + 16, 14 + y }, (RLPoint2F){ x + 16 + step, 20 + y }, 3, GOLD);
    }
    rlEndImage();
    return image;
}

// A soft spot of light, for particles
static inline RLImage exMakeGlow(uint32_t size)
{
    return rlNewImageGradientRadial(size, size, 0, WHITE, (RLColor){ 255, 255, 255, 0 });
}

// A short tone that fades out
static inline RLWave exMakeTone(float frequency, float seconds)
{
    RLWave wave = rlNewWave((uint32_t)(seconds * 48000), 48000, 1);
    for (uint32_t i = 0; wave.Samples && i < wave.FrameCount; i++)
    {
        float time = (float)i / wave.SampleRate, fade = 1 - (float)i / wave.FrameCount;
        wave.Samples[i] = (sinf(time * frequency * 2 * RL_PI) + 0.3f * sinf(time * frequency * 4 * RL_PI)) * fade * fade * 0.3f * rlClamp(time * 200, 0, 1);
    }
    return wave;
}

static inline RLSound exMakeBeep(float frequency, float seconds)
{
    RLWave wave = exMakeTone(frequency, seconds);
    RLSound sound = rlLoadSoundFromWave(wave);
    rlDestroyWave(wave);
    return sound;
}

// A font that comes with the system, or NULL if none of these is there
static inline const char* exFindFont(void)
{
    static const char* const paths[] =
    {
        "C:/Windows/Fonts/georgia.ttf", "C:/Windows/Fonts/arial.ttf",
        "/System/Library/Fonts/Supplemental/Georgia.ttf", "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf", "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"
    };
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++)
    {
        FILE* file = fopen(paths[i], "rb");
        if (file)
        {
            fclose(file);
            return paths[i];
        }
    }
    return NULL;
}

// Curves for movements. Amount goes from 0 to 1, and so does the result.
typedef enum ExEasing
{
    EXE_LINEAR = 0, EXE_SINE_IN_OUT, EXE_CUBIC_IN, EXE_CUBIC_OUT, EXE_CUBIC_IN_OUT, EXE_BACK_OUT, EXE_ELASTIC_OUT, EXE_BOUNCE_OUT, EXE_MAX
}ExEasing;

static inline const char* exGetEasingName(ExEasing easing)
{
    static const char* const names[EXE_MAX] = { "Linear", "Sine in and out", "Cubic in", "Cubic out", "Cubic in and out", "Back out", "Elastic out", "Bounce out" };
    return names[easing];
}

static inline float exEase(ExEasing easing, float amount)
{
    float t = rlClamp(amount, 0, 1), left = 1 - t;
    switch (easing)
    {
        case EXE_SINE_IN_OUT: return 0.5f - cosf(t * RL_PI) / 2;
        case EXE_CUBIC_IN: return t * t * t;
        case EXE_CUBIC_OUT: return 1 - left * left * left;
        case EXE_CUBIC_IN_OUT: return t < 0.5f ? 4 * t * t * t : 1 - 4 * left * left * left;
        case EXE_BACK_OUT: return 1 - left * left * (2.7f * left - 1.7f);
        case EXE_ELASTIC_OUT: return t == 0 || t == 1 ? t : 1 - powf(2, -10 * t) * cosf(t * 20 * RL_PI / 3);
        case EXE_BOUNCE_OUT:
        {
            // Each bounce is a parabola, and half as long as the one before
            float start = -1 / 2.75f, length = 2 / 2.75f;
            while (t > start + length)
            {
                start += length;
                length /= 2;
            }
            float x = (t - start) / length * 2 - 1, height = length * 2.75f / 2;
            return 1 - height * height * (1 - x * x);
        }
        default: return t;
    }
}
