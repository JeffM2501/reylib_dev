// swirl.c : Values that the program sends to a shader in every frame

#include "examples.h"
#include "swirl.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - swirl", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&SwirlShader);
    RLTexture picture = exMakeTexture(exMakePicture(960, 540));
    rlSetShaderVector2F(shader, "Size", (RLVector2F){ 960, 540 });
    rlSetShaderFloat(shader, "Radius", 220);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlSetShaderVector2F(shader, "Center", rlGetMousePosition());
        rlSetShaderFloat(shader, "Angle", 4 * sinf((float)rlGetTime()));
        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "The swirl follows the mouse", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(picture);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
