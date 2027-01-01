// bouncing_ball.c : A ball that stays in the window

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - bouncing ball", RLWF_RESIZABLE))
        return 1;

    RLPoint2F ball = (RLPoint2F){ 480, 270 };
    RLVector2F speed = (RLVector2F){ 300, 240 };
    bool hasGravity = true, isPaused = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_G))
            hasGravity = !hasGravity;
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isPaused = !isPaused;

        if (!isPaused)
        {
            float time = fminf(rlGetFrameTime(), 0.05f);
            RLVector2F window = rlGetWindowSize();
            speed.Y += hasGravity ? 700 * time : 0;
            ball = rlVector2FAdd(ball, rlVector2FScale(speed, time));
            if ((ball.X < 30 && speed.X < 0) || (ball.X > window.X - 30 && speed.X > 0))
                speed.X *= -0.95f;
            if ((ball.Y < 30 && speed.Y < 0) || (ball.Y > window.Y - 30 && speed.Y > 0))
                speed.Y *= -0.95f;
            ball = rlVector2FClamp(ball, (RLPoint2F){ 30, 30 }, (RLPoint2F){ window.X - 30, window.Y - 30 });
        }

        rlClearBackground(RAYWHITE);
        rlDrawCircle(ball, 30, MAROON);
        rlDrawText(NULL, isPaused ? "Paused" : "Space: pause", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, hasGravity ? "G: gravity is on" : "G: gravity is off", (RLPoint2F){ 20, 50 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
