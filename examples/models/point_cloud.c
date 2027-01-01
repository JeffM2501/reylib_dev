// point_cloud.c : Thousands of points in space

#include "examples.h"

#define POINTS 30000

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - point cloud", RLWF_RESIZABLE))
        return 1;

    // A galaxy with three arms
    static RLPoint3F points[POINTS];
    static RLColor colors[POINTS];
    for (int i = 0; i < POINTS; i++)
    {
        float distance = powf(exRandomFloat(0, 1), 0.6f) * 5, spread = exRandomFloat(-1, 1);
        float angle = i % 3 * 2 * RL_PI / 3 + distance * 0.9f + spread * spread * spread * 1.2f;
        points[i] = (RLPoint3F){ cosf(angle) * distance, exRandomFloat(-1, 1) * exRandomFloat(0, 0.7f) * expf(-distance * 0.5f), sinf(angle) * distance };
        colors[i] = rlColorAlpha(rlColorLerp((RLColor){ 255, 220, 160, 255 }, (RLColor){ 110, 150, 255, 255 }, distance / 5), 0.7f);
    }
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 4, 8 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        rlClearBackground((RLColor){ 5, 5, 15, 255 });
        rlBeginCamera3D(&camera);
        rlBeginBlendMode(RLBM_ADD);
        for (int i = 0; i < POINTS; i++)
            rlDrawPoint3D(points[i], 2, colors[i]);
        rlEndBlendMode();
        rlEndCamera3D();
        rlDrawText(NULL, exText("%d points", POINTS), (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);
        rlDrawFPS((RLPoint2F){ 860, 20 }, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
