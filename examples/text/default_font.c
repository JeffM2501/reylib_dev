// default_font.c : The built-in font, at all sizes and colors

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - default font", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        float y = 20;
        for (int i = 1; i <= 6; i++)
        {
            rlDrawText(NULL, exText("Size %d: The quick brown fox", i * 10), (RLPoint2F){ 20, y }, (float)(i * 10), rlColorFromHSV(i * 50.0f, 0.7f, 0.7f));
            y += i * 10 + 12.0f;
        }

        // These are all characters that it has
        char line[2] = " ";
        for (int i = 33; i < 127; i++)
        {
            line[0] = (char)i;
            rlDrawText(NULL, line, (RLPoint2F){ 20 + (i - 33) % 47 * 20.0f, 350 + (i - 33) / 47 * 30.0f }, 20, DARKGRAY);
        }
        rlDrawTextRotated(NULL, "turned", (RLPoint2F){ 700, 440 }, 40, 15 * sinf((float)rlGetTime()), (RLPoint2F){ 70, 20 }, MAROON);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
