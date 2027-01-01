// kaleidoscope.c : Lines that are repeated all around

#include "examples.h"

#define SIDES 6

static void DrawStroke(RLPoint2F from, RLPoint2F to, RLColor color)
{
    const RLPoint2F center = { 480, 270 };
    for (int i = 0; i < SIDES; i++)
    {
        float angle = i * 2 * RL_PI / SIDES;
        for (int j = 0; j < 2; j++)
        {
            RLVector2F mirror = { 1, j ? -1.0f : 1.0f };
            RLPoint2F a = rlVector2FAdd(center, rlVector2FRotate(rlVector2FMultiply(from, mirror), angle));
            RLPoint2F b = rlVector2FAdd(center, rlVector2FRotate(rlVector2FMultiply(to, mirror), angle));
            rlDrawLine(a, b, 4, color);
            rlDrawCircle(b, 2, color);
        }
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - kaleidoscope", RLWF_NONE))
        return 1;

    RLRenderTarget picture = rlCreateRenderTarget(960, 540);
    bool isClearing = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlBeginRenderTarget(picture);
        if (isClearing)
        {
            // Some lines to begin with
            rlClearBackground((RLColor){ 15, 15, 25, 255 });
            for (int i = 0; i < 90; i++)
                DrawStroke((RLPoint2F){ i * 2.5f, sinf(i * 0.15f) * 60 }, (RLPoint2F){ (i + 1) * 2.5f, sinf((i + 1) * 0.15f) * 60 }, rlColorFromHSV(i * 4.0f, 0.6f, 1));
        }
        RLPoint2F to = rlVector2FSubtract(rlGetMousePosition(), (RLPoint2F){ 480, 270 }), from = rlVector2FSubtract(to, rlGetMouseDelta());
        if (rlIsMouseButtonDown(RLMB_LEFT))
            DrawStroke(from, to, rlColorFromHSV(fmodf((float)rlGetTime() * 60, 360), 0.7f, 1));
        rlEndRenderTarget();

        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(picture.Texture, (RLPoint2F){ 0, 0 }, WHITE);
        rlDrawText(NULL, "Draw with the left button, C clears it", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);
        isClearing = rlIsPhysicalKeyPressed(RLPK_C);

        rlEndFrame();
    }

    rlDestroyRenderTarget(picture);
    rlShutdown();
    return 0;
}
