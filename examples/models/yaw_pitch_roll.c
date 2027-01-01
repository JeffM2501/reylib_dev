// yaw_pitch_roll.c : A plane that turns around its three axes

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - yaw pitch roll", RLWF_RESIZABLE))
        return 1;

    RLMesh body = exMakeMesh(rlNewMeshDataSphere(1, 16, 32));
    RLMesh box = exMakeMesh(rlNewMeshDataCube((RLVector3F){ 1, 1, 1 }));
    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 3, -9 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.3f, -1, 0.6f }, WHITE);
    float yaw = 0, pitch = 0, roll = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // Goes back to level on its own
        float speed = 90 * rlGetFrameTime(), back = 1 - expf(-1.5f * rlGetFrameTime());
        int turnYaw = rlIsPhysicalKeyDown(RLPK_A) - rlIsPhysicalKeyDown(RLPK_S);
        int turnPitch = rlIsPhysicalKeyDown(RLPK_DOWN) - rlIsPhysicalKeyDown(RLPK_UP);
        int turnRoll = rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT);
        yaw += turnYaw ? turnYaw * speed : -yaw * back;
        pitch += turnPitch ? -turnPitch * speed : -pitch * back;
        roll += turnRoll ? turnRoll * speed : -roll * back;

        // Roll comes first, and then the other two turn the result
        RLMatrix plane = rlMatrixRotateZYX((RLVector3F){ 0, 0, roll * RL_DEG2RAD }), next = rlMatrixRotateX(pitch * RL_DEG2RAD);
        plane = rlMatrixMultiply(&next, &plane);
        next = rlMatrixRotateY(yaw * RL_DEG2RAD);
        plane = rlMatrixMultiply(&next, &plane);

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlDrawGrid(40, 2, rlColorAlpha(WHITE, 0.4f));
        rlBeginLights(&sun, 1, (RLColor){ 120, 120, 130, 255 });
        rlBeginTransform3D(&plane);
        RLMaterial material = RLMaterialDefault;
        material.Shininess = 0.5f;
        // Body, window, wings, and the tail at the back
        const RLPoint3F places[5] = { { 0, 0, 0 }, { 0, 0.35f, 0.9f }, { 0, 0, 0.2f }, { 0, 0.1f, -2 }, { 0, 0.5f, -2 } };
        const RLVector3F sizes[5] = { { 0.5f, 0.5f, 2.4f }, { 0.3f, 0.35f, 0.6f }, { 6, 0.1f, 1 }, { 2, 0.08f, 0.6f }, { 0.1f, 1, 0.6f } };
        const RLColor colors[5] = { RED, DARKBLUE, WHITE, WHITE, RED };
        for (int i = 0; i < 5; i++)
        {
            RLMatrix part = rlMatrixCompose(places[i], RLQuaternionIdentity, sizes[i]);
            material.Color = colors[i];
            rlDrawMesh(i < 2 ? &body : &box, &material, &part);
        }
        RLMatrix propeller = rlMatrixCompose((RLPoint3F){ 0, 0, 2.45f }, rlQuaternionFromAxisAngle((RLVector3F){ 0, 0, 1 }, (float)rlGetTime() * 20), (RLVector3F){ 1.6f, 0.12f, 0.05f });
        material.Color = DARKGRAY;
        rlDrawMesh(&box, &material, &propeller);
        rlEndCamera3D();

        rlDrawText(NULL, exText("Up, down: pitch %.0f\nLeft, right: roll %.0f\nA, S: yaw %.0f", pitch, roll, yaw), (RLPoint2F){ 20, 20 }, 20, DARKBLUE);

        rlEndFrame();
    }

    rlDestroyMesh(body);
    rlDestroyMesh(box);
    rlShutdown();
    return 0;
}
