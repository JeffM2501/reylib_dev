// shadow_map.c : Shadows of a sun

#include "examples.h"
#include "scene.h"
#include "depth.h"
#include "shadow.h"

#define SHADOW_SIZE 2048

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - shadow map", RLWF_RESIZABLE))
        return 1;

    RLShader depth = rlLoadShaderFromData(&DepthShader), shadow = rlLoadShaderFromData(&ShadowShader);
    Scene scene = MakeScene();
    RLRenderTarget depths = rlCreateRenderTarget(SHADOW_SIZE, SHADOW_SIZE);
    depths.Texture.Filter = RLTF_NEAREST;
    const float viewSize = 18, range = 40;
    float turn = 0.6f, height = 0.9f;

    while (!rlWantExit())
    {
        rlBeginFrame();

        exOrbitCamera(&scene.Camera);
        turn += (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * rlGetFrameTime();
        height = rlClamp(height + (rlIsPhysicalKeyDown(RLPK_UP) - rlIsPhysicalKeyDown(RLPK_DOWN)) * rlGetFrameTime(), 0.3f, 1.4f);

        // The sun gets its own camera, without perspective
        RLVector3F toSun = (RLVector3F){ cosf(height) * sinf(turn), sinf(height), cosf(height) * cosf(turn) };
        RLCamera3D view = { 0 };
        view.Position = rlVector3FScale(toSun, 20);
        view.Projection = RLCP_ORTHOGRAPHIC;
        view.FieldOfView = viewSize;
        RLVector3F forward = rlVector3FNegate(toSun), right = rlVector3FNormalize(rlVector3FCross(forward, (RLVector3F){ 0, 1, 0 }));
        const RLShader both[2] = { depth, shadow };
        for (int i = 0; i < 2; i++)
        {
            rlSetShaderVector3F(both[i], "LightPosition", view.Position);
            rlSetShaderVector3F(both[i], "LightDirection", forward);
            rlSetShaderFloat(both[i], "Range", range);
        }
        rlSetShaderVector3F(shadow, "LightRight", right);
        rlSetShaderVector3F(shadow, "LightUp", rlVector3FCross(right, forward));
        rlSetShaderFloat(shadow, "ViewSize", viewSize);
        rlSetShaderFloat(shadow, "PictureSize", SHADOW_SIZE);
        rlSetShaderTexture(shadow, "Depths", depths.Texture);

        // First how far everything is away from the sun
        rlBeginRenderTarget(depths);
        rlClearBackground(WHITE);
        rlBeginCamera3D(&view);
        rlBeginShader(depth);
        DrawScene(&scene);
        rlEndShader();
        rlEndCamera3D();
        rlEndRenderTarget();

        // Then the scene. What is further away than in that picture is in the shadow.
        const RLLight sun = rlMakeDirectionalLight(forward, (RLColor){ 255, 245, 225, 255 });
        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&scene.Camera);
        rlBeginLights(&sun, 1, (RLColor){ 70, 80, 110, 255 });
        rlBeginShader(shadow);
        DrawScene(&scene);
        rlEndShader();
        rlEndCamera3D();
        rlDrawText(NULL, "The arrow keys move the sun", (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(depths);
    DestroyScene(&scene);
    rlDestroyShader(depth);
    rlDestroyShader(shadow);
    rlShutdown();
    return 0;
}
