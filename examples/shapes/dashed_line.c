// dashed_line.c : Lines with gaps

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - dashed line", RLWF_RESIZABLE))
        return 1;

    float thickness = 3, dash = 20, gap = 12;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawLineDashed((RLPoint2F){ 480, 290 }, rlGetMousePosition(), thickness, dash, gap, BLUE);
        rlDrawLineDashed((RLPoint2F){ 20, 510 }, (RLPoint2F){ 940, 510 }, thickness, dash, gap, MAROON);

        thickness = exSlider((RLRectangle2F){ 20, 50, 240, 24 }, "Thickness", thickness, 1, 20);
        dash = exSlider((RLRectangle2F){ 20, 80, 240, 24 }, "Dash", dash, 1, 60);
        gap = exSlider((RLRectangle2F){ 20, 110, 240, 24 }, "Gap", gap, 1, 60);
        rlDrawText(NULL, "The blue line goes to the mouse", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
