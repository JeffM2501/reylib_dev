// multiple_textures.c : Goes from one picture to another with a shader that reads three

#include "examples.h"
#include "mix.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - multiple textures", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&MixShader);
    RLTexture day = exMakeTexture(exMakePicture(960, 540));
    RLImage image = exMakePicture(960, 540);
    rlTintImage(image, (RLColor){ 60, 80, 160, 255 });
    rlBeginImage(image);
    for (int i = 0; i < 90; i++)
        rlDrawCircle((RLPoint2F){ exRandomFloat(0, 960), exRandomFloat(0, 180) }, exRandomFloat(0.6f, 2), WHITE);
    rlEndImage();
    RLTexture night = exMakeTexture(image);
    RLTexture map = exMakeTexture(rlNewImagePerlinNoise(240, 135, (RLPoint2F){ 0, 0 }, 60, 4));
    rlSetShaderTexture(shader, "Second", night);
    rlSetShaderTexture(shader, "Map", map);
    rlSetShaderFloat(shader, "Softness", 0.05f);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlSetShaderFloat(shader, "Border", 0.5f + 0.6f * sinf((float)rlGetTime() + 0.2f));
        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawTextureAtPosition(day, (RLPoint2F){ 0, 0 }, WHITE);
        rlEndShader();
        rlDrawTexture(map, (RLRectangle2F){ 20, 430, 160, 90 }, WHITE);
        rlDrawText(NULL, "Day, night, and the noise that decides where it begins", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(day);
    rlDestroyTexture(night);
    rlDestroyTexture(map);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
