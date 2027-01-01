// mouse_gestures.c : Tells taps, double taps, holds and swipes apart

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - mouse gestures", RLWF_RESIZABLE))
        return 1;

    RLPoint2F start = { 0 };
    double startTime = 0, lastTap = -1;
    bool isHeld = false;
    const char* history[10] = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        const char* gesture = NULL;
        RLPoint2F mouse = rlGetMousePosition();
        if (rlIsMouseButtonPressed(RLMB_LEFT))
        {
            start = mouse;
            startTime = rlGetTime();
            isHeld = false;
        }

        RLVector2F way = rlVector2FSubtract(mouse, start);
        if (rlIsMouseButtonDown(RLMB_LEFT) && !isHeld && rlVector2FLength(way) < 20 && rlGetTime() - startTime > 0.5)
        {
            isHeld = true;
            gesture = "Hold";
        }
        if (rlIsMouseButtonReleased(RLMB_LEFT) && !isHeld)
        {
            if (rlVector2FLength(way) > 60)
            {
                if (fabsf(way.X) > fabsf(way.Y))
                    gesture = way.X > 0 ? "Swipe right" : "Swipe left";
                else
                    gesture = way.Y > 0 ? "Swipe down" : "Swipe up";
            }
            else
            {
                bool isDouble = rlGetTime() - lastTap < 0.3;
                gesture = isDouble ? "Double tap" : "Tap";
                lastTap = isDouble ? -1 : rlGetTime();
            }
        }
        if (gesture)
        {
            memmove(&history[1], &history[0], sizeof(history) - sizeof(history[0]));
            history[0] = gesture;
        }

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Click, double click, hold or swipe with the left button", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        for (int i = 0; i < 10; i++)
            if (history[i])
                rlDrawText(NULL, history[i], (RLPoint2F){ 20, 70.0f + i * 30 }, 20, rlColorAlpha(MAROON, 1 - i * 0.1f));
        if (rlIsMouseButtonDown(RLMB_LEFT))
        {
            rlDrawLine(start, mouse, 4, ORANGE);
            rlDrawCircle(mouse, 25, isHeld ? RED : ORANGE);
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
