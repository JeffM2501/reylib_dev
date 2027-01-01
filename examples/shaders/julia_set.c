// julia_set.c : A fractal that changes its shape

#include "examples.h"
#include "fractal.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - julia set", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&FractalShader);
    rlSetShaderInt(shader, "IsJulia", true);
    rlSetShaderInt(shader, "Steps", 200);
    RLVector2F constant = { -0.745f, 0.12f };
    bool isMoving = true;
    float time = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isMoving = !isMoving;
        RLVector2F window = rlGetWindowSize();
        if (rlIsMouseButtonDown(RLMB_LEFT))
        {
            constant = (RLVector2F){ rlGetMousePosition().X / window.X * 2 - 1.5f, rlGetMousePosition().Y / window.Y * 2 - 1 };
            isMoving = false;
        }
        else if (isMoving)
        {
            time += rlGetFrameTime() * 0.2f;
            constant = (RLVector2F){ 0.7885f * cosf(time + 2.9f), 0.7885f * sinf(time + 2.9f) };
        }
        rlSetShaderVector2F(shader, "WindowSize", window);
        rlSetShaderFloat(shader, "Zoom", 0.75f);
        rlSetShaderVector2F(shader, "Constant", constant);

        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawRectangle((RLRectangle2F){ 0, 0, window.X, window.Y }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "Left button: choose the shape, Space: stop and go on", (RLPoint2F){ 20, 20 }, 20, WHITE);
        rlDrawText(NULL, exText("%.3f, %.3f", constant.X, constant.Y), (RLPoint2F){ 20, 50 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
