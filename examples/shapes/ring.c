// ring.c : Parts of rings

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - ring", RLWF_RESIZABLE))
        return 1;

    float inner = 80, outer = 190, start = 0, end = 250;
    bool isFilled = true, hasOutline = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (isFilled)
            rlDrawRing((RLPoint2F){ 350, 280 }, fminf(inner, outer), outer, start, end, rlColorAlpha(MAROON, 0.4f));
        if (hasOutline)
            rlDrawRingOutline((RLPoint2F){ 350, 280 }, fminf(inner, outer), outer, start, end, 3, MAROON);

        start = exSlider((RLRectangle2F){ 680, 60, 240, 26 }, "Start", start, -360, 360);
        end = exSlider((RLRectangle2F){ 680, 95, 240, 26 }, "End", end, -360, 360);
        inner = exSlider((RLRectangle2F){ 680, 145, 240, 26 }, "Inner radius", inner, 0, 200);
        outer = exSlider((RLRectangle2F){ 680, 180, 240, 26 }, "Outer radius", outer, 1, 240);
        isFilled = exCheckBox((RLPoint2F){ 680, 230 }, "Filled", isFilled);
        hasOutline = exCheckBox((RLPoint2F){ 680, 260 }, "Outline", hasOutline);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
