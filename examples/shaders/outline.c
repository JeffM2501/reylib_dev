// outline.c : A line around a sprite

#include "examples.h"
#include "outline.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - outline", RLWF_RESIZABLE))
        return 1;

    // It needs some free room around the picture for the line
    RLImage image = exMakeRobotSheet();
    rlCropImage(&image, (RLRectangle2F){ 0, 0, 32, 32 });
    rlResizeImageNearest(&image, 128, 128);
    RLImage larger = rlNewImage(160, 160, true, BLANK);
    rlBeginImage(larger);
    rlDrawTextureAtPosition(rlMakeImageTexture(&image), (RLPoint2F){ 16, 16 }, WHITE);
    rlEndImage();
    rlDestroyImage(image);
    RLTexture robot = exMakeTexture(larger);
    RLShader shader = rlLoadShaderFromData(&OutlineShader);
    rlSetShaderVector2F(shader, "Pixel", (RLVector2F){ 1 / 160.0f, 1 / 160.0f });
    float width = 4;

    while (!rlWantExit())
    {
        rlBeginFrame();

        width = rlClamp(width + rlGetMouseWheelMove().Y * 0.5f, 0, 14);
        rlClearBackground(LIME);
        for (int i = 0; i < 3; i++)
        {
            RLRectangle2F place = { 60 + i * 290.0f, 140, 260, 260 };
            bool isHovered = rlCheckCollisionPointRectangle(rlGetMousePosition(), place);
            rlSetShaderFloat(shader, "Width", width);
            rlSetShaderColor(shader, "LineColor", isHovered ? WHITE : i == 0 ? BLACK : i == 1 ? RED : DARKBLUE);
            rlBeginShader(shader);
            rlDrawTexture(robot, place, WHITE);
            rlEndShader();
        }
        rlDrawText(NULL, exText("The wheel changes the width: %.1f", width), (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(robot);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
