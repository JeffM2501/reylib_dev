// basic_window.c : This file contains the 'main' function. Program execution begins and ends there.
//

#include "reylib.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

#define REYLIB_IO_IMAGE_SAVE_IMPLEMENTATION
#include "reylib_io_image_save.h"

RLPoint2F Position = { 0 };

RLCamera2D Camera = { 0 };

RLImage Image = { 0 };
RLTexture Texture = { 0 };
RLTexture Parots = { 0 };

RLSound Beep = { 0 };

// Text that is typed in and shown under the square
char Label[64] = "";

// A short tone that fades out. To load a file instead, see reylib_io_audio.h.
static RLSound CreateBeep(void)
{
    RLWave wave = rlNewWave(9600, 48000, 1);
    for (uint32_t i = 0; i < wave.FrameCount; i++)
    {
        float time = (float)i / wave.SampleRate;
        float fade = 1 - (float)i / wave.FrameCount;
        wave.Samples[i] = sinf(time * 660 * 2 * RL_PI) * fade * fade * 0.3f;
    }

    RLSound sound = rlLoadSoundFromWave(wave);
    rlDestroyWave(wave);
    return sound;
}

bool Init(void)
{
    Camera = RLCamera2DIdentity;

    Position = (RLPoint2F){ 400, 300 };

    Image = rlLoadImageFile("resources/test.png");
    Texture = rlLoadTextureFromImage(Image);
    rlDestroyImage(Image);

    Parots = rlLoadTexture("resources/parrots.png");

    rlInitAudio();
    Beep = CreateBeep();

    rlInitGamepads();

    return false;
}

bool Update(void)
{
    if (rlWantExit())
        return true;

    // While typing, the keys do not control the game
    bool isTyping = rlIsTextInputActive();
    if (isTyping)
        rlEditText(Label, sizeof(Label));

    if (rlIsPhysicalKeyPressed(RLPK_RETURN))
    {
        if (isTyping)
            rlStopTextInput();
        else
            rlStartTextInput();
    }

    if (rlIsPhysicalKeyPressed(RLPK_F11))
        rlToggleFullscreen();

    float speed = 100;

    if (!isTyping)
    {
        if (rlIsPhysicalKeyDown(RLPK_W))
            Position.Y -= speed * rlGetFrameTime();

        if (rlIsPhysicalKeyDown(RLPK_S))
            Position.Y += speed * rlGetFrameTime();

        if (rlIsPhysicalKeyDown(RLPK_D))
            Position.X += speed * rlGetFrameTime();

        if (rlIsPhysicalKeyDown(RLPK_A))
            Position.X -= speed * rlGetFrameTime();
    }

    Position = rlVector2FAdd(Position, rlVector2FScale(rlGetGamepadStick(0, RLGS_LEFT), speed * rlGetFrameTime()));

    // Drag the view with the right button
    if (rlIsMouseButtonDown(RLMB_RIGHT))
        Camera.Offset = rlVector2FAdd(Camera.Offset, rlGetMouseDelta());

    // Zoom with the wheel, around the point under the mouse
    float wheel = rlGetMouseWheelMove().Y;
    if (wheel != 0)
    {
        Camera.Target = rlGetScreenToWorld2D(rlGetMousePosition(), Camera);
        Camera.Offset = rlGetMousePosition();
        Camera.Zoom = rlClamp(Camera.Zoom * powf(1.1f, wheel), 0.1f, 10.0f);
    }

    if (rlIsMouseButtonDown(RLMB_LEFT))
        Position = rlGetScreenToWorld2D(rlGetMousePosition(), Camera);

    // From the side where the square is
    bool isButtonPressed = rlIsGamepadButtonPressed(0, RLGB_SOUTH);
    if (isButtonPressed || (!isTyping && rlIsPhysicalKeyPressed(RLPK_SPACE)))
    {
        if (isButtonPressed)
            rlSetGamepadVibration(0, 0.5f, 0.5f, 0.2f);

        float side = rlGetWorldToScreen2D(Position, Camera).X / rlGetWindowSize().X * 2 - 1;
        rlPlaySoundWithOptions(Beep, 1, 1, side, false);
    }

    return false;
}

bool Render(void)
{
    rlClearBackground(DARKBLUE);

    rlBeginCamera2D(Camera);

    rlDrawTexture(Parots, (RLRectangle2F){ 150, 150, rlGetWindowSize().X - 150, rlGetWindowSize().Y - 150 }, WHITE);

    // The square lights up under the mouse
    RLRectangle2F square = { Position.X - 16, Position.Y - 16, 32, 32 };
    bool isUnderMouse = rlCheckCollisionPointRectangle(rlGetScreenToWorld2D(rlGetMousePosition(), Camera), square);

    rlDrawRectangleRounded(square, 6, isUnderMouse ? ORANGE : RED);
    rlDrawRectangleRoundedOutline(square, 6, 3, WHITE);

    RLPoint2F labelPosition = { square.X, square.Y + 40 };
    rlDrawText(NULL, Label, labelPosition, 20, WHITE);
    if (rlIsTextInputActive())
        rlDrawRectangle((RLRectangle2F){ labelPosition.X + rlMeasureText(NULL, Label, 20).X + 2, labelPosition.Y, 2, 20 }, WHITE);

    rlEndCamera2D();

    // Outside of the camera, so it stays in the corner of the window

    rlDrawTextureAtPosition(Texture, RLPoint2FZeros, WHITE);

    rlDrawFPS((RLPoint2F){ 80, 10 }, LIME);
    rlDrawText(NULL, "Left button, WASD or left stick: move the square\nRight button: drag the view\nWheel: zoom\nSpace or lower gamepad button: beep\nEnter: start and stop typing\nF11: fullscreen\nF12: save screenshot.png", (RLPoint2F){ 80, 35 }, 20, WHITE);

    // Last, so that everything is on it
    if (rlIsPhysicalKeyPressed(RLPK_F12))
    {
        RLImage screenshot = rlTakeScreenshot();
        rlSaveImage(screenshot, "screenshot.png");
        rlDestroyImage(screenshot);
    }

    return false;
}

bool Shutdown(void)
{
    rlDestroySound(Beep);
    rlDestroyTexture(Parots);
    rlDestroyTexture(Texture);
    return false;
}

int main(void)
{
    bool useCallbacks = true;

    if (useCallbacks)
    {
        rlInitApp(800, 600, "ReyLib TestWindow", 0, Update, Render, Init, Shutdown);
    }
    else
    {
        rlInitAppSimple(800, 600, "ReyLib TestWindow-loop", 0);
        Init();
        while (!rlWantExit())
        {
            rlBeginFrame();

            if (Update() || Render())
                break;

            rlEndFrame();
        }
        Shutdown();

        rlShutdown();
    }
}
