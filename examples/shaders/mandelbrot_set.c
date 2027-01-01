// mandelbrot_set.c : Zooms into a fractal

#include "examples.h"
#include "fractal.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - mandelbrot set", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&FractalShader);
    rlSetShaderInt(shader, "IsJulia", false);
    RLVector2F center = { -0.6f, 0 };
    float zoom = 0.8f;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLVector2F window = rlGetWindowSize();
        float scale = 2 / (window.Y * zoom);
        if (rlIsMouseButtonDown(RLMB_LEFT))
            center = rlVector2FSubtract(center, rlVector2FScale(rlGetMouseDelta(), scale));

        // The place under the mouse stays there. A float has no more digits after about 50000.
        float wheel = rlGetMouseWheelMove().Y + (rlIsPhysicalKeyDown(RLPK_UP) - rlIsPhysicalKeyDown(RLPK_DOWN)) * 5 * rlGetFrameTime();
        float newZoom = rlClamp(zoom * powf(1.2f, wheel), 0.3f, 50000);
        RLVector2F fromMiddle = rlVector2FSubtract(rlGetMousePosition(), rlVector2FScale(window, 0.5f));
        center = rlVector2FAdd(center, rlVector2FScale(fromMiddle, scale - 2 / (window.Y * newZoom)));
        zoom = newZoom;

        rlSetShaderVector2F(shader, "WindowSize", window);
        rlSetShaderVector2F(shader, "Center", center);
        rlSetShaderFloat(shader, "Zoom", zoom);
        rlSetShaderInt(shader, "Steps", 100 + (int)(40 * log2f(zoom + 1)));

        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawRectangle((RLRectangle2F){ 0, 0, window.X, window.Y }, WHITE);
        rlEndShader();
        rlDrawText(NULL, "The wheel zooms to the mouse, drag to move", (RLPoint2F){ 20, 20 }, 20, WHITE);
        rlDrawText(NULL, exText("%.0f times", zoom), (RLPoint2F){ 20, 50 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
