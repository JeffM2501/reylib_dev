// directional_billboard.c : A flat picture for each side of a character, as in old games

#include "examples.h"
#include "walker.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - directional billboard", RLWF_RESIZABLE))
        return 1;

    // Takes a picture of a real 3d character from 8 sides
    RLModel walker = MakeWalker();
    RLPose pose = rlNewPose(&walker);
    rlAnimatePose(&pose, rlFindAnimation(&walker, "Walk"), 0.25f, true);
    RLRenderTarget pictures[8];
    for (int i = 0; i < 8; i++)
        pictures[i] = rlCreateRenderTarget(64, 64);
    bool isReady = false;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 3, 9 };
    camera.Target = (RLPoint3F){ 0, 1, 0 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);

    while (!rlWantExit())
    {
        rlBeginFrame();

        for (int i = 0; !isReady && i < 8; i++)
        {
            float angle = i * RL_PI / 4;
            RLCamera3D view = { 0 };
            view.Position = (RLPoint3F){ sinf(angle) * 5, 1.1f, cosf(angle) * 5 };
            view.Target = (RLPoint3F){ 0, 1.1f, 0 };
            view.Projection = RLCP_ORTHOGRAPHIC;
            view.FieldOfView = 2.4f;
            rlBeginRenderTarget(pictures[i]);
            rlClearBackground(BLANK);
            rlBeginCamera3D(&view);
            rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
            rlDrawModelPose(&walker, &pose, NULL, WHITE);
            rlEndCamera3D();
            rlEndRenderTarget();
            pictures[i].Texture.Filter = RLTF_NEAREST;
        }
        isReady = true;
        exOrbitCamera(&camera);

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(12, 1, LIGHTGRAY);
        int shown = 0;
        for (int i = 0; i < 5; i++)
        {
            // The picture depends on where the camera is, as the character sees it
            RLPoint3F place = (RLPoint3F){ (i - 2) * 2.0f, 0, 0 };
            float heading = i * 0.7f;
            float angle = atan2f(camera.Position.X - place.X, camera.Position.Z - place.Z) - heading;
            shown = ((int)floorf(angle / (RL_PI / 4) + 0.5f) % 8 + 8) % 8;
            rlDrawBillboardRotated(pictures[shown].Texture, pictures[shown].Texture.Bounds, place, (RLVector2F){ 2.4f, 2.4f }, (RLVector3F){ 0, 1, 0 }, (RLVector2F){ 0.5f, 0.96f }, 0, WHITE);
            rlDrawLine3D((RLPoint3F){ place.X, 0.02f, 0 }, (RLPoint3F){ place.X + sinf(heading), 0.02f, cosf(heading) }, 3, RED);
        }
        rlEndCamera3D();

        for (int i = 0; i < 8; i++)
            rlDrawTexture(pictures[i].Texture, (RLRectangle2F){ 20 + i * 70.0f, 460, 64, 64 }, WHITE);
        rlDrawText(NULL, "Red lines show where they look. These are all pictures there are:", (RLPoint2F){ 20, 430 }, 20, DARKGRAY);

        rlEndFrame();
    }

    for (int i = 0; i < 8; i++)
        rlDestroyRenderTarget(pictures[i]);
    rlDestroyPose(pose);
    rlDestroyModel(&walker);
    rlShutdown();
    return 0;
}
