// rounded_rectangle.c : Rectangles with round corners

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - rounded rectangle", RLWF_RESIZABLE))
        return 1;

    float width = 400, height = 240, radius = 40, thickness = 4;
    bool isFilled = true, hasOutline = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLRectangle2F box = { 340 - width / 2, 280 - height / 2, width, height };
        rlClearBackground(RAYWHITE);
        if (isFilled)
            rlDrawRectangleRounded(box, radius, rlColorAlpha(LIME, 0.4f));
        if (hasOutline)
            rlDrawRectangleRoundedOutline(box, radius, thickness, DARKGREEN);

        width = exSlider((RLRectangle2F){ 680, 60, 240, 26 }, "Width", width, 10, 600);
        height = exSlider((RLRectangle2F){ 680, 95, 240, 26 }, "Height", height, 10, 480);
        radius = exSlider((RLRectangle2F){ 680, 145, 240, 26 }, "Radius", radius, 0, 240);
        thickness = exSlider((RLRectangle2F){ 680, 180, 240, 26 }, "Thickness", thickness, 1, 30);
        isFilled = exCheckBox((RLPoint2F){ 680, 230 }, "Filled", isFilled);
        hasOutline = exCheckBox((RLPoint2F){ 680, 260 }, "Outline", hasOutline);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
