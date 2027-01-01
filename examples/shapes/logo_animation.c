// logo_animation.c : The same logo, drawn step by step

#include "examples.h"

// From 0 to 1 between two times
static float GetPart(float time, float start, float length, ExEasing easing)
{
    return exEase(easing, (time - start) / length);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - logo animation", RLWF_RESIZABLE))
        return 1;

    float time = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        time += rlGetFrameTime();
        if (rlIsPhysicalKeyPressed(RLPK_R) || time > 7)
            time = 0;

        float grow = GetPart(time, 0.2f, 0.8f, EXE_BACK_OUT), fold = GetPart(time, 1.1f, 0.5f, EXE_CUBIC_OUT);
        float letters = GetPart(time, 1.6f, 1, EXE_LINEAR), line = GetPart(time, 2.6f, 0.8f, EXE_CUBIC_IN_OUT), out = GetPart(time, 5.5f, 1, EXE_LINEAR);
        RLPoint2F center = rlVector2FScale(rlGetWindowSize(), 0.5f);

        rlClearBackground(RAYWHITE);
        float half = 130 * grow, corner = 70 * fold;
        rlDrawRectangleRounded((RLRectangle2F){ center.X - half, center.Y - half, half * 2, half * 2 }, 30 * grow, DARKBLUE);
        rlDrawTriangle((RLPoint2F){ center.X + half - corner, center.Y - half }, (RLPoint2F){ center.X + half, center.Y - half }, (RLPoint2F){ center.X + half, center.Y - half + corner }, RAYWHITE);
        rlDrawTriangle((RLPoint2F){ center.X + half - corner, center.Y - half }, (RLPoint2F){ center.X + half - corner, center.Y - half + corner }, (RLPoint2F){ center.X + half, center.Y - half + corner }, SKYBLUE);

        const char* name = "reylib";
        float x = center.X - rlMeasureText(NULL, name, 60).X / 2;
        for (int i = 0; i < 6; i++)
        {
            char letter[2] = { name[i], 0 };
            float part = rlClamp(letters * 6 - i, 0, 1);
            rlDrawText(NULL, letter, (RLPoint2F){ x, center.Y - 20 + 20 * (1 - part) }, 60, rlColorAlpha(WHITE, part));
            x += rlGetGlyph(NULL, (uint32_t)name[i])->Advance * 60 / rlGetDefaultFont()->Size + rlGetDefaultFont()->LetterSpacing * 60 / rlGetDefaultFont()->Size;
        }

        RLPoint2F wave[13];
        for (int i = 0; i < 13; i++)
            wave[i] = (RLPoint2F){ center.X - 120 + i * 20, center.Y + 70 + (i % 2 ? -12.0f : 12.0f) };
        rlBeginScissor((RLRectangle2F){ center.X - 110, center.Y, 220 * line, 120 });
        rlDrawSplineCatmullRom(wave, 13, 6, ORANGE);
        rlEndScissor();

        rlDrawRectangle((RLRectangle2F){ 0, 0, rlGetWindowSize().X, rlGetWindowSize().Y }, rlColorAlpha(RAYWHITE, out));
        rlDrawText(NULL, "R starts again", (RLPoint2F){ 20, 20 }, 10, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
