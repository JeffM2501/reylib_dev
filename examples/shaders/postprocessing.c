// postprocessing.c : Effects for the whole picture

#include "examples.h"
#include "scene.h"
#include "postprocessing.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - postprocessing", RLWF_RESIZABLE))
        return 1;

    const char* const names[] = { "None", "Gray", "Few colors", "Large pixels", "Blur", "Bloom", "Edges", "Ink", "Dots", "Night vision" };
    RLShader shader = rlLoadShaderFromData(&PostprocessingShader);
    Scene scene = MakeScene();
    RLRenderTarget screen = rlCreateRenderTarget(960, 540);
    rlSetShaderVector2F(shader, "Pixel", (RLVector2F){ 1 / 960.0f, 1 / 540.0f });
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);
    int effect = 7;

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&scene.Camera);
        effect = (effect + rlIsPhysicalKeyPressed(RLPK_RIGHT) + 9 * rlIsPhysicalKeyPressed(RLPK_LEFT)) % 10;

        // The scene goes to a texture first
        rlBeginRenderTarget(screen);
        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&scene.Camera);
        rlBeginLights(&sun, 1, (RLColor){ 90, 90, 110, 255 });
        DrawScene(&scene);
        rlEndCamera3D();
        rlEndRenderTarget();

        RLVector2F window = rlGetWindowSize();
        rlClearBackground(BLACK);
        rlSetShaderInt(shader, "Effect", effect);
        rlBeginShader(shader);
        rlDrawTexture(screen.Texture, (RLRectangle2F){ 0, 0, window.X, window.Y }, WHITE);
        rlEndShader();
        rlDrawRectangle((RLRectangle2F){ 0, 0, window.X, 40 }, BLACK);
        rlDrawText(NULL, exText("Left and right: %s", names[effect]), (RLPoint2F){ 20, 10 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(screen);
    DestroyScene(&scene);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
