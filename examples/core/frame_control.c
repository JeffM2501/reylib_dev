// frame_control.c : The game runs in steps of the same length, and drawing goes as fast as it can

#include "examples.h"

#define STEP (1.0f / 20)

typedef struct Ball
{
    RLPoint2F Position, Speed;
}Ball;

static Ball MoveBall(Ball ball)
{
    ball.Speed.Y += 900 * STEP;
    ball.Position = rlVector2FAdd(ball.Position, rlVector2FScale(ball.Speed, STEP));
    if (ball.Position.Y > 440)
    {
        ball.Position.Y = 440;
        ball.Speed.Y = -780;
    }
    if (ball.Position.X < 60 || ball.Position.X > 900)
    {
        ball.Position.X = rlClamp(ball.Position.X, 60, 900);
        ball.Speed.X = -ball.Speed.X;
    }
    return ball;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - frame control", RLWF_RESIZABLE))
        return 1;

    Ball now = { { 100, 100 }, { 220, 0 } }, before = now;
    float left = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // After a long pause, do not try to catch up with all of it
        left += fminf(rlGetFrameTime(), 0.25f);
        while (left >= STEP)
        {
            before = now;
            now = MoveBall(now);
            left -= STEP;
        }

        rlClearBackground(RAYWHITE);
        rlDrawRectangle((RLRectangle2F){ 0, 470, 960, 70 }, LIGHTGRAY);
        rlDrawCircle(now.Position, 30, rlColorAlpha(RED, 0.4f));
        rlDrawCircle(rlVector2FLerp(before.Position, now.Position, left / STEP), 30, BLUE);
        rlDrawText(NULL, "Red: where the game is, in 20 steps per second", (RLPoint2F){ 20, 20 }, 20, RED);
        rlDrawText(NULL, "Blue: drawn between the last two steps", (RLPoint2F){ 20, 50 }, 20, BLUE);
        rlDrawFPS((RLPoint2F){ 860, 20 }, LIME);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
