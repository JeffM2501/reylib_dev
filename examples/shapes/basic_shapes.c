// basic_shapes.c : One of each

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - basic shapes", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float turn = (float)rlGetTime() * 30;
        rlClearBackground(RAYWHITE);

        rlDrawCircle((RLPoint2F){ 150, 130 }, 50, DARKBLUE);
        rlDrawCircleGradient((RLPoint2F){ 150, 270 }, 60, GREEN, SKYBLUE);
        rlDrawCircleOutline((RLPoint2F){ 150, 420 }, 60, 3, DARKBLUE);

        rlDrawRectangle((RLRectangle2F){ 300, 90, 140, 80 }, RED);
        rlDrawRectangleGradient((RLRectangle2F){ 300, 220, 140, 100 }, MAROON, GOLD, ORANGE, MAROON);
        rlDrawRectangleRoundedOutline((RLRectangle2F){ 300, 370, 140, 100 }, 16, 4, ORANGE);

        rlDrawTriangle((RLPoint2F){ 590, 80 }, (RLPoint2F){ 530, 180 }, (RLPoint2F){ 650, 180 }, VIOLET);
        rlDrawTriangleGradient((RLPoint2F){ 590, 220 }, (RLPoint2F){ 530, 320 }, (RLPoint2F){ 650, 320 }, RED, LIME, BLUE);
        rlDrawTriangleOutline((RLPoint2F){ 590, 370 }, (RLPoint2F){ 530, 470 }, (RLPoint2F){ 650, 470 }, 4, DARKBLUE);

        rlDrawPolygon((RLPoint2F){ 800, 130 }, 6, 60, turn, BROWN);
        rlDrawPolygonOutline((RLPoint2F){ 800, 270 }, 5, 60, turn, 5, BROWN);
        rlDrawEllipse((RLPoint2F){ 800, 420 }, (RLVector2F){ 80, 45 }, BEIGE);

        rlDrawLine((RLPoint2F){ 20, 50 }, (RLPoint2F){ 940, 50 }, 2, BLACK);
        rlDrawText(NULL, "Some of the shapes", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
