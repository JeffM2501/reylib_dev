// spotlights.c : Darkness with a few lights in it, in 2d

#include "examples.h"
#include "spotlights.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - spotlights", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&SpotlightsShader);
    RLTexture picture = exMakeTexture(exMakePicture(960, 540));

    while (!rlWantExit())
    {
        rlBeginFrame();

        // The coordinates are the same as for drawing
        float time = (float)rlGetTime();
        RLPoint2F mouse = rlGetMousePosition();
        const RLVector4F spots[3] =
        {
            { mouse.X, mouse.Y, 60, 110 },
            { 480 + cosf(time) * 300, 270 + sinf(time * 1.3f) * 150, 80, 100 },
            { 480 + cosf(time * 0.8f + 2) * 350, 270 + sinf(time * 1.1f) * 180, 20, 160 }
        };
        rlSetShaderFloat(shader, "Darkness", 0.95f);
        rlSetShaderInt(shader, "Count", 3);
        rlSetShaderValues(shader, "Spots", spots, 3);

        rlClearBackground(BLACK);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);
        rlBeginShader(shader);
        rlDrawRectangle((RLRectangle2F){ 0, 0, 960, 540 }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "One of the lights follows the mouse", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(picture);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
