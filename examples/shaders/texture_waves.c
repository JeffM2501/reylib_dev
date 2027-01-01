// texture_waves.c : A mirrored picture in moving water

#include "examples.h"
#include "wave.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - texture waves", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&WaveShader);
    RLTexture picture = exMakeTexture(exMakePicture(960, 270));
    rlSetShaderVector2F(shader, "Waves", (RLVector2F){ 3, 7 });
    rlSetShaderVector2F(shader, "Strength", (RLVector2F){ 0.006f, 0.015f });

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlSetShaderFloat(shader, "Time", (float)rlGetTime());
        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);

        // The lower half is the same picture upside down
        rlBeginShader(shader);
        rlDrawTextureRect(picture, (RLRectangle2F){ 0, 0, 960, -270 }, (RLRectangle2F){ 0, 270, 960, 270 }, (RLColor){ 150, 190, 255, 255 });
        rlEndShader();
        rlDrawText(NULL, "The shader moves the place where the texture is read", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(picture);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
