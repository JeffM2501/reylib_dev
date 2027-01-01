// circle_sector.c : A slice of a circle

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - circle sector", RLWF_RESIZABLE))
        return 1;

    float radius = 180, start = -90, end = 150;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawCircleSector((RLPoint2F){ 350, 280 }, radius, start, end, rlColorAlpha(BLUE, 0.4f));
        rlDrawCircleSectorOutline((RLPoint2F){ 350, 280 }, radius, start, end, 3, DARKBLUE);

        start = exSlider((RLRectangle2F){ 680, 60, 240, 26 }, "Start", start, -360, 360);
        end = exSlider((RLRectangle2F){ 680, 95, 240, 26 }, "End", end, -360, 360);
        radius = exSlider((RLRectangle2F){ 680, 145, 240, 26 }, "Radius", radius, 1, 240);
        rlDrawText(NULL, "0 points right, and angles go clockwise", (RLPoint2F){ 680, 185 }, 10, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
