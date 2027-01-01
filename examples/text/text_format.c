// text_format.c : Numbers in text

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - text format", RLWF_RESIZABLE))
        return 1;

    int score = 100020, best = 200450, lives = 5;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // exText in examples.h is snprintf with a few buffers
        score += exRandom(0, 20);
        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, exText("Score: %08d", score), (RLPoint2F){ 200, 100 }, 20, RED);
        rlDrawText(NULL, exText("Best: %08d", best), (RLPoint2F){ 200, 140 }, 20, GREEN);
        rlDrawText(NULL, exText("Lives: %02d", lives), (RLPoint2F){ 200, 180 }, 40, BLUE);
        rlDrawText(NULL, exText("Frame time: %.2f ms", rlGetFrameTime() * 1000), (RLPoint2F){ 200, 250 }, 20, BLACK);
        rlDrawText(NULL, exText("Hexadecimal: 0x%06X, percent: %d%%", 0xbeef, 42), (RLPoint2F){ 200, 290 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
