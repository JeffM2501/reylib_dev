// positional_sound.c : A sound that comes from a place in the 3d world

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - positional sound", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();

    // It has to end where it begins, as it plays again and again
    RLWave wave = rlNewWave(48000, 48000, 1);
    for (uint32_t i = 0; wave.Samples && i < wave.FrameCount; i++)
    {
        float time = (float)i / wave.SampleRate;
        wave.Samples[i] = sinf(time * 220 * 2 * RL_PI) * (0.25f + 0.15f * sinf(time * 8 * 2 * RL_PI));
    }
    RLSound hum = rlLoadSoundFromWave(wave);
    rlDestroyWave(wave);
    RLVoice voice = rlPlaySoundWithOptions(hum, 0, 1, 0, true);

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 2, 8 };
    camera.Target = (RLPoint3F){ 0, 1.5f, 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        float speed = 6 * rlGetFrameTime();
        rlMoveCamera3D(&camera, (RLVector3F){ (rlIsPhysicalKeyDown(RLPK_D) - rlIsPhysicalKeyDown(RLPK_A)) * speed, 0, (rlIsPhysicalKeyDown(RLPK_W) - rlIsPhysicalKeyDown(RLPK_S)) * speed }, true);
        rlTurnCamera3D(&camera, (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * 90 * rlGetFrameTime(), 0);

        float time = (float)rlGetTime();
        RLPoint3F drone = (RLPoint3F){ cosf(time) * 5, 1.5f, sinf(time) * 5 };

        // Further away it is quieter, and the side is that from the view of the camera
        RLVector3F way = rlVector3FSubtract(drone, camera.Position), forward = rlVector3FSubtract(camera.Target, camera.Position);
        RLVector3F right = rlVector3FNormalize(rlVector3FCross(forward, (RLVector3F){ 0, 1, 0 }));
        float distance = rlVector3FLength(way), volume = rlClamp(1 / (1 + distance * distance * 0.04f), 0, 1);
        float pan = rlVector3FDot(rlVector3FNormalize(way), right) * 0.9f;
        rlSetVoiceVolume(voice, volume);
        rlSetVoicePan(voice, pan);

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlDrawPlane((RLPoint3F){ 0, 0, 0 }, (RLVector2F){ 60, 60 }, LIME);
        rlDrawCylinder((RLPoint3F){ 0, 0, 0 }, (RLPoint3F){ 0, 3, 0 }, 0.5f, 0.3f, BROWN);
        rlDrawSphere(drone, 0.5f, RED);
        rlDrawCircleOutline3D(drone, 0.8f + fmodf(time * 2, 1), (RLVector3F){ 0, 1, 0 }, 2, MAROON);
        rlEndCamera3D();

        rlDrawText(NULL, "WASD and the arrow keys: move and turn", (RLPoint2F){ 20, 20 }, 20, DARKBLUE);
        rlDrawText(NULL, exText("Volume: %.2f", volume), (RLPoint2F){ 20, 50 }, 20, DARKBLUE);
        rlDrawRectangle((RLRectangle2F){ 20, 80, 200, 12 }, WHITE);
        rlDrawRectangle((RLRectangle2F){ 115 + pan * 95, 78, 10, 16 }, RED);

        rlEndFrame();
    }

    rlDestroySound(hum);
    rlShutdown();
    return 0;
}
