// starfield.c : Stars that fly past

#include "examples.h"

#define STARS 600

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - starfield", RLWF_RESIZABLE))
        return 1;

    static RLPoint3F stars[STARS];
    for (int i = 0; i < STARS; i++)
        stars[i] = (RLPoint3F){ exRandomFloat(-1, 1), exRandomFloat(-1, 1), exRandomFloat(0.01f, 1) };
    float speed = 0.4f;
    bool isLines = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isLines = !isLines;
        speed = rlClamp(speed + rlGetMouseWheelMove().Y * 0.1f, 0.05f, 3);
        RLPoint2F center = rlVector2FScale(rlGetWindowSize(), 0.5f);

        rlClearBackground(BLACK);
        for (int i = 0; i < STARS; i++)
        {
            RLPoint3F* star = &stars[i];
            star->Z -= speed * rlGetFrameTime();
            if (star->Z < 0.01f)
                *star = (RLPoint3F){ exRandomFloat(-1, 1), exRandomFloat(-1, 1), 1 };

            // Near ones are further from the middle
            RLPoint2F now = (RLPoint2F){ center.X + star->X * center.X * 0.3f / star->Z, center.Y + star->Y * center.Y * 0.3f / star->Z };
            float before = star->Z + speed * 0.04f, light = 1 - star->Z;
            if (isLines)
                rlDrawLine((RLPoint2F){ center.X + star->X * center.X * 0.3f / before, center.Y + star->Y * center.Y * 0.3f / before }, now, 0.5f + light * 2, rlColorAlpha(WHITE, light));
            else
                rlDrawCircle(now, 0.5f + light * 3, rlColorAlpha(WHITE, light));
        }
        rlDrawText(NULL, "Wheel: speed, Space: lines or dots", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
