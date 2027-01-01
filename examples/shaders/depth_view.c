// depth_view.c : Shows how far away everything is

#include "examples.h"
#include "scene.h"
#include "depth.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - depth view", RLWF_RESIZABLE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&DepthShader);
    Scene scene = MakeScene();
    float range = 14;
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&scene.Camera);
        RLVector3F forward = rlVector3FNormalize(rlVector3FSubtract(scene.Camera.Target, scene.Camera.Position));
        rlSetShaderVector3F(shader, "LightPosition", scene.Camera.Position);
        rlSetShaderVector3F(shader, "LightDirection", forward);
        rlSetShaderFloat(shader, "Range", range);
        rlSetShaderInt(shader, "IsVisible", true);

        // Space shows the normal colors
        rlClearBackground(BLACK);
        rlBeginCamera3D(&scene.Camera);
        rlBeginLights(&sun, 1, (RLColor){ 90, 90, 110, 255 });
        if (!rlIsPhysicalKeyDown(RLPK_SPACE))
            rlBeginShader(shader);
        DrawScene(&scene);
        rlEndShader();
        rlEndCamera3D();
        range = exSlider((RLRectangle2F){ 20, 50, 300, 28 }, "Black after", range, 4, 40);
        rlDrawText(NULL, "White is near. Hold Space for the normal colors.", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    DestroyScene(&scene);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
