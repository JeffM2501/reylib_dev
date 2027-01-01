// logo.c : A logo that is made of shapes

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - logo", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F center = rlVector2FScale(rlGetWindowSize(), 0.5f);
        rlClearBackground(RAYWHITE);

        // A sheet with a folded corner, and a wave below the name
        rlDrawRectangleRounded((RLRectangle2F){ center.X - 130, center.Y - 130, 260, 260 }, 30, DARKBLUE);
        rlDrawTriangle((RLPoint2F){ center.X + 60, center.Y - 130 }, (RLPoint2F){ center.X + 130, center.Y - 130 }, (RLPoint2F){ center.X + 130, center.Y - 60 }, RAYWHITE);
        rlDrawTriangle((RLPoint2F){ center.X + 60, center.Y - 130 }, (RLPoint2F){ center.X + 60, center.Y - 60 }, (RLPoint2F){ center.X + 130, center.Y - 60 }, SKYBLUE);
        exDrawTextCentered("reylib", center.X, center.Y - 20, 60, WHITE);
        RLPoint2F wave[13];
        for (int i = 0; i < 13; i++)
            wave[i] = (RLPoint2F){ center.X - 120 + i * 20, center.Y + 70 + (i % 2 ? -12.0f : 12.0f) };
        rlDrawSplineCatmullRom(wave, 13, 6, ORANGE);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
