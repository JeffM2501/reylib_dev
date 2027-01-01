// window_flags.c : Changes the window while the program runs

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - window flags", RLWF_RESIZABLE))
        return 1;

    const struct { const char* Name; uint32_t Flag; } options[] =
    {
        { "Can be resized", RLWF_RESIZABLE }, { "Without a border", RLWF_UNDECORATED }, { "Always on top", RLWF_TOPMOST },
        { "Fullscreen", RLWF_FULLSCREEN }, { "Without vsync", RLWF_NO_VSYNC }
    };
    RLPoint2F ball = (RLPoint2F){ 480, 270 };
    RLVector2F speed = (RLVector2F){ 300, 220 };
    float opacity = 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLVector2F window = rlGetWindowSize();
        ball = rlVector2FAdd(ball, rlVector2FScale(speed, rlGetFrameTime()));
        if ((ball.X < 20 && speed.X < 0) || (ball.X > window.X - 20 && speed.X > 0)) speed.X = -speed.X;
        if ((ball.Y < 20 && speed.Y < 0) || (ball.Y > window.Y - 20 && speed.Y > 0)) speed.Y = -speed.Y;

        rlClearBackground(RAYWHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 0, 0, window.X, window.Y }, 4, MAROON);
        rlDrawCircle(ball, 20, MAROON);

        uint32_t flags = rlGetWindowFlags();
        for (int i = 0; i < 5; i++)
        {
            bool isOn = (flags & options[i].Flag) != 0;
            bool wanted = exCheckBox((RLPoint2F){ 20, 20.0f + i * 28 }, options[i].Name, isOn);
            if (wanted != isOn)
                rlSetWindowFlags(options[i].Flag, wanted);
        }

        float wanted = exSlider((RLRectangle2F){ 20, 165, 200, 22 }, "Opacity", opacity, 0.2f, 1);
        if (wanted != opacity)
        {
            opacity = wanted;
            rlSetWindowOpacity(opacity);
        }
        if (exButton((RLRectangle2F){ 20, 200, 95, 26 }, rlIsWindowMaximized() ? "Restore" : "Maximize"))
        {
            if (rlIsWindowMaximized())
                rlRestoreWindow();
            else
                rlMaximizeWindow();
        }
        if (exButton((RLRectangle2F){ 125, 200, 95, 26 }, "Minimize"))
            rlMinimizeWindow();
        rlDrawText(NULL, exText("%.0f x %.0f", window.X, window.Y), (RLPoint2F){ 20, 240 }, 20, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
