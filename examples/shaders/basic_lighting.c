// basic_lighting.c : Lamps that can be turned on and off. Light needs no shader of its own.

#include "examples.h"
#include "scene.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - basic lighting", RLWF_RESIZABLE))
        return 1;

    Scene scene = MakeScene();
    RLLight lamps[4] =
    {
        rlMakePointLight((RLPoint3F){ -4, 2, -4 }, 12, GOLD), rlMakePointLight((RLPoint3F){ 4, 2, 4 }, 12, RED), rlMakePointLight((RLPoint3F){ -4, 2, 4 }, 12, GREEN), rlMakePointLight((RLPoint3F){ 4, 2, -4 }, 12, BLUE)
    };

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&scene.Camera);
        const RLKeyboardPhysicalKey keys[4] = { RLPK_Y, RLPK_R, RLPK_G, RLPK_B };
        for (int i = 0; i < 4; i++)
            if (rlIsPhysicalKeyPressed(keys[i]))
                lamps[i].Brightness = 1 - lamps[i].Brightness;

        rlClearBackground((RLColor){ 20, 20, 30, 255 });
        rlBeginCamera3D(&scene.Camera);
        rlBeginLights(lamps, 4, (RLColor){ 30, 30, 40, 255 });
        DrawScene(&scene);
        rlEndLights();
        for (int i = 0; i < 4; i++)
        {
            if (lamps[i].Brightness > 0)
                rlDrawSphere(lamps[i].Position, 0.15f, lamps[i].Color);
            else
                rlDrawSphereOutline(lamps[i].Position, 0.15f, 6, 8, 1, lamps[i].Color);
        }
        rlEndCamera3D();
        rlDrawText(NULL, "Y, R, G and B turn the lamps on and off", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    DestroyScene(&scene);
    rlShutdown();
    return 0;
}
