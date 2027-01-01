// color_correction.c : Changes the colors of a picture while it is drawn

#include "examples.h"

#define REYLIB_IO_IMAGE_IMPLEMENTATION
#include "reylib_io_image.h"

#include "grading.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - color correction", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&GradingShader);
    RLTexture picture = rlLoadTexture("resources/parrots.png");
    if (!picture.Texture)
        picture = exMakeTexture(exMakePicture(512, 384));
    const char* const names[5] = { "Brightness", "Contrast", "Saturation", "Warmth", "Gamma" };
    float values[5] = { 0, 0.3f, 0.5f, 0.1f, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(DARKGRAY);
        for (int i = 0; i < 5; i++)
        {
            values[i] = exSlider((RLRectangle2F){ 20, 60 + i * 40.0f, 240, 28 }, names[i], values[i], -1, 1);
            rlSetShaderFloat(shader, names[i], values[i]);
        }
        if (exButton((RLRectangle2F){ 20, 270, 240, 34 }, "Back to the original"))
            memset(values, 0, sizeof(values));

        rlBeginShader(shader);
        rlDrawTexture(picture, (RLRectangle2F){ 300, 40, 620, 460 }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "Color correction", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(picture);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
