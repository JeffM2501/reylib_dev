// image_drawing.c : Puts a picture together without the GPU

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image drawing", RLWF_RESIZABLE))
        return 1;

    RLImage picture = exMakePicture(640, 420);
    RLImage robots = exMakeRobotSheet();
    rlResizeImageNearest(&robots, robots.Width * 4, robots.Height * 4);

    // All 2d functions work here, edges are just not smooth
    rlBeginImage(picture);
    rlDrawTextureRect(rlMakeImageTexture(&robots), (RLRectangle2F){ 0, 0, 128, 128 }, (RLRectangle2F){ 60, 260, 128, 128 }, WHITE);
    rlDrawTextureRect(rlMakeImageTexture(&robots), (RLRectangle2F){ 256, 0, -128, 128 }, (RLRectangle2F){ 440, 270, 128, 128 }, WHITE);
    rlDrawRectangleRounded((RLRectangle2F){ 180, 180, 200, 60 }, 16, WHITE);
    rlDrawTriangle((RLPoint2F){ 200, 235 }, (RLPoint2F){ 230, 235 }, (RLPoint2F){ 180, 270 }, WHITE);
    rlDrawText(NULL, "Nice weather!", (RLPoint2F){ 200, 200 }, 20, BLACK);
    rlEndImage();
    rlDestroyImage(robots);
    RLTexture texture = exMakeTexture(picture);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawTextureAtPosition(texture, (RLPoint2F){ 160, 80 }, WHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 160, 80, 640, 420 }, 3, DARKGRAY);
        rlDrawText(NULL, "This was drawn to an image in memory, and became one texture", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlShutdown();
    return 0;
}
