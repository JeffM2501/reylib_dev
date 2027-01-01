// raymarching.c : A 3d world that is only calculated by a shader

#include "examples.h"
#include "raymarching.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - raymarching", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&RaymarchingShader);
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 2, 2.5f, 7 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        RLVector2F window = rlGetWindowSize();
        RLVector3F forward = rlVector3FNormalize(rlVector3FSubtract(camera.Target, camera.Position));
        RLVector3F right = rlVector3FNormalize(rlVector3FCross(forward, (RLVector3F){ 0, 1, 0 }));
        rlSetShaderVector2F(shader, "WindowSize", window);
        rlSetShaderFloat(shader, "Time", (float)rlGetTime());
        rlSetShaderVector3F(shader, "Eye", camera.Position);
        rlSetShaderVector3F(shader, "Right", right);
        rlSetShaderVector3F(shader, "Up", rlVector3FCross(right, forward));
        rlSetShaderVector3F(shader, "Forward", forward);

        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawRectangle((RLRectangle2F){ 0, 0, window.X, window.Y }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "This is one rectangle. Drag to turn.", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
