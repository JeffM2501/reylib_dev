// sound_effects.c : Plays sounds with the keyboard

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - sound effects", RLWF_RESIZABLE))
        return 1;

    if (!rlInitAudio())
        printf("There is no audio device, so it is silent\n");

    // For a file, use rlLoadSound from reylib_io_audio.h
    RLSound beep = exMakeBeep(660, 0.3f);
    RLWave wave = rlNewWave(24000, 48000, 1);
    for (uint32_t i = 0; wave.Samples && i < wave.FrameCount; i++)
    {
        float time = (float)i / wave.SampleRate;
        wave.Samples[i] = sinf(2 * RL_PI * (200 * time + 900 * time * time)) * (1 - time * 2) * 0.3f;
    }
    RLSound jump = rlLoadSoundFromWave(wave);
    rlDestroyWave(wave);

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            rlPlaySound(beep);
        if (rlIsPhysicalKeyPressed(RLPK_RETURN))
            rlPlaySound(jump);

        rlClearBackground(RAYWHITE);
        exDrawTextCentered("Space: beep", 480, 220, 30, rlIsSoundPlaying(beep) ? RED : DARKGRAY);
        exDrawTextCentered("Enter: jump", 480, 280, 30, rlIsSoundPlaying(jump) ? RED : DARKGRAY);

        rlEndFrame();
    }

    rlDestroySound(beep);
    rlDestroySound(jump);
    rlShutdown();
    return 0;
}
