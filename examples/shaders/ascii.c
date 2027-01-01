// ascii.c : A 3d scene that is drawn with characters

#include "examples.h"
#include "scene.h"
#include "ascii.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - ascii", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&AsciiShader);
    Scene scene = MakeScene();
    RLRenderTarget screen = rlCreateRenderTarget(960, 540);
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);
    float size = 10;

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&scene.Camera);
        size = rlClamp(size + (rlIsPhysicalKeyPressed(RLPK_UP) - rlIsPhysicalKeyPressed(RLPK_DOWN)) * 2.0f, 6, 30);

        rlBeginRenderTarget(screen);
        rlClearBackground(BLACK);
        rlBeginCamera3D(&scene.Camera);
        rlBeginLights(&sun, 1, (RLColor){ 50, 50, 60, 255 });
        DrawScene(&scene);
        rlEndCamera3D();
        rlEndRenderTarget();

        rlSetShaderVector2F(shader, "PictureSize", (RLVector2F){ 960, 540 });
        rlSetShaderFloat(shader, "CellSize", size);
        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawTextureAtPosition(screen.Texture, (RLPoint2F){ 0, 0 }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "Up and down change the size", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(screen);
    DestroyScene(&scene);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
