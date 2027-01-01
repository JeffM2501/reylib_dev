// input_keys.c : Move a ball with the arrow keys or WASD

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - input keys", RLWF_RESIZABLE))
        return 1;

    RLPoint2F ball = (RLPoint2F){ 480, 270 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        // Physical keys are places on the keyboard, so WASD also works where the letters are somewhere else
        RLVector2F move = { 0 };
        move.X += rlIsPhysicalKeyDown(RLPK_RIGHT) || rlIsPhysicalKeyDown(RLPK_D);
        move.X -= rlIsPhysicalKeyDown(RLPK_LEFT) || rlIsPhysicalKeyDown(RLPK_A);
        move.Y += rlIsPhysicalKeyDown(RLPK_DOWN) || rlIsPhysicalKeyDown(RLPK_S);
        move.Y -= rlIsPhysicalKeyDown(RLPK_UP) || rlIsPhysicalKeyDown(RLPK_W);

        // Without this it would be faster when it goes diagonally
        move = rlVector2FNormalize(move);
        ball = rlVector2FAdd(ball, rlVector2FScale(move, 300 * rlGetFrameTime()));

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Move the ball with the arrow keys or WASD", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawCircle(ball, 50, rlIsPhysicalKeyDown(RLPK_SPACE) ? ORANGE : MAROON);
        rlDrawText(NULL, "Space changes the color", (RLPoint2F){ 20, 50 }, 10, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
