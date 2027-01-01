// top_down_lights.c : Lamps with shadows, seen from above

#include "examples.h"

#define MAX_BOXES 20
#define MAX_LAMPS 8

static RLRectangle2F Boxes[MAX_BOXES];

// The dark area behind a box, as far as the light could reach
static void DrawShadows(RLPoint2F lamp)
{
    for (int i = 0; i < MAX_BOXES; i++)
    {
        RLRectangle2F box = Boxes[i];
        const RLPoint2F corners[4] = { { box.X, box.Y }, { box.X + box.Width, box.Y }, { box.X + box.Width, box.Y + box.Height }, { box.X, box.Y + box.Height } };
        for (int j = 0; j < 4; j++)
        {
            RLPoint2F a = corners[j], b = corners[(j + 1) % 4];
            RLPoint2F farA = rlVector2FAdd(a, rlVector2FScale(rlVector2FNormalize(rlVector2FSubtract(a, lamp)), 2000));
            RLPoint2F farB = rlVector2FAdd(b, rlVector2FScale(rlVector2FNormalize(rlVector2FSubtract(b, lamp)), 2000));
            rlDrawTriangle(a, farA, farB, BLACK);
            rlDrawTriangle(a, farB, b, BLACK);
        }
        rlDrawRectangle(box, BLACK);
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - top down lights", RLWF_NONE))
        return 1;

    for (int i = 0; i < MAX_BOXES; i++)
        Boxes[i] = (RLRectangle2F){ (float)exRandom(0, 900), (float)exRandom(0, 500), (float)exRandom(20, 70), (float)exRandom(20, 70) };
    RLPoint2F lamps[MAX_LAMPS] = { { 480, 270 }, { 200, 130 } };
    const RLColor colors[] = { WHITE, GOLD, SKYBLUE, PINK, GREEN, ORANGE, PURPLE, BEIGE };
    int count = 2;
    RLRenderTarget one = rlCreateRenderTarget(960, 540), all = rlCreateRenderTarget(960, 540);
    RLTexture glow = exMakeTexture(exMakeGlow(256));
    RLTexture floor = exMakeTexture(rlNewImageChecked(960, 540, 60, 60, DARKBROWN, DARKGRAY));

    while (!rlWantExit())
    {
        rlBeginFrame();

        lamps[0] = rlGetMousePosition();
        if (rlIsMouseButtonPressed(RLMB_RIGHT) && count < MAX_LAMPS)
            lamps[count++] = rlGetMousePosition();

        // Every lamp is drawn on its own, and then added to the others
        rlBeginRenderTarget(all);
        rlClearBackground((RLColor){ 25, 25, 35, 255 });
        rlEndRenderTarget();
        for (int i = 0; i < count; i++)
        {
            rlBeginRenderTarget(one);
            rlClearBackground(BLACK);
            rlDrawTexture(glow, (RLRectangle2F){ lamps[i].X - 300, lamps[i].Y - 300, 600, 600 }, colors[i]);
            DrawShadows(lamps[i]);
            rlEndRenderTarget();

            rlBeginRenderTarget(all);
            rlBeginBlendMode(RLBM_ADD);
            rlDrawTextureAtPosition(one.Texture, (RLPoint2F){ 0, 0 }, WHITE);
            rlEndBlendMode();
            rlEndRenderTarget();
        }

        // The light is multiplied with the picture
        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(floor, (RLPoint2F){ 0, 0 }, WHITE);
        rlBeginBlendMode(RLBM_MULTIPLY);
        rlDrawTextureAtPosition(all.Texture, (RLPoint2F){ 0, 0 }, WHITE);
        rlEndBlendMode();
        for (int i = 0; i < MAX_BOXES; i++)
            rlDrawRectangle(Boxes[i], rlColorFromHSV(i * 18.0f, 0.4f, 0.5f));
        rlDrawText(NULL, "Move the lamp with the mouse, the right button leaves one there", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(one);
    rlDestroyRenderTarget(all);
    rlDestroyTexture(glow);
    rlDestroyTexture(floor);
    rlShutdown();
    return 0;
}
