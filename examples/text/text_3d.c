// text_3d.c : Text in the 3d world

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - text 3d", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ -4, 5, 11 };
    camera.Target = (RLPoint3F){ 0, 1.5f, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&camera);
        float time = (float)rlGetTime();

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(12, 1, LIGHTGRAY);

        // Text has its Y axis down, so it is turned around X. 10 units of text are 1 unit of the world.
        const char* text = "Hello 3D";
        float x = -rlMeasureText(NULL, text, 20).X / 20;
        for (const char* letter = text; *letter; letter++)
        {
            RLMatrix place = rlMatrixCompose((RLPoint3F){ x, 3 + sinf(time * 3 + x) * 0.3f, 0 }, rlQuaternionFromAxisAngle((RLVector3F){ 1, 0, 0 }, RL_PI), (RLVector3F){ 0.1f, 0.1f, 0.1f });
            rlBeginTransform3D(&place);
            rlDrawCodepoint(NULL, (uint32_t)*letter, (RLPoint2F){ 0, 0 }, 20, rlColorFromHSV(fmodf(time * 60 + x * 30 + 720, 360), 0.8f, 0.8f));
            x += rlMeasureText(NULL, exText("%c", *letter), 20).X / 10 + 0.2f;
        }

        // And flat on the ground
        RLMatrix ground = rlMatrixCompose((RLPoint3F){ -3.4f, 0.01f, 2 }, rlQuaternionFromAxisAngle((RLVector3F){ 1, 0, 0 }, RL_PI / 2), (RLVector3F){ 0.05f, 0.05f, 0.05f });
        rlBeginTransform3D(&ground);
        rlDrawText(NULL, "on the ground", (RLPoint2F){ 0, 0 }, 20, DARKGRAY);
        rlEndTransform3D();
        rlEndCamera3D();
        rlDrawText(NULL, "Drag to turn", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
