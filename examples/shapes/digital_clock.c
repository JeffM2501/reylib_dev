// digital_clock.c : The time on a display with seven segments

#include "examples.h"
#include <time.h>

// Which segments each digit uses: top, upper right, lower right, bottom, lower left, upper left, middle
static const unsigned char Digits[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };

static void DrawSegment(RLPoint2F center, bool isUpright, RLColor color)
{
    RLPoint2F shape[6] = { { -38, 0 }, { -30, -8 }, { 30, -8 }, { 38, 0 }, { 30, 8 }, { -30, 8 } };
    for (int i = 0; i < 6; i++)
        shape[i] = rlVector2FAdd(center, isUpright ? (RLPoint2F){ shape[i].Y, shape[i].X } : shape[i]);
    rlDrawTriangleFan(shape, 6, color);
}

static void DrawDigit(RLPoint2F position, int digit)
{
    const RLPoint2F places[7] = { { 42, 0 }, { 84, 42 }, { 84, 126 }, { 42, 168 }, { 0, 126 }, { 0, 42 }, { 42, 84 } };
    for (int i = 0; i < 7; i++)
        DrawSegment(rlVector2FAdd(position, places[i]), i == 1 || i == 2 || i == 4 || i == 5, Digits[digit] >> i & 1 ? RED : (RLColor){ 50, 20, 25, 255 });
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - digital clock", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        time_t now = time(NULL);
        struct tm parts = *localtime(&now);
        const int values[3] = { parts.tm_hour, parts.tm_min, parts.tm_sec % 60 };

        rlClearBackground((RLColor){ 20, 20, 25, 255 });
        for (int i = 0; i < 3; i++)
        {
            float x = 70 + i * 300.0f;
            DrawDigit((RLPoint2F){ x, 180 }, values[i] / 10);
            DrawDigit((RLPoint2F){ x + 125, 180 }, values[i] % 10);
            if (i < 2)
            {
                rlDrawCircle((RLPoint2F){ x + 255, 225 }, 9, RED);
                rlDrawCircle((RLPoint2F){ x + 255, 305 }, 9, RED);
            }
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
