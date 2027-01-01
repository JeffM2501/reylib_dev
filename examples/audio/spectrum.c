// spectrum.c : Shows which tones are in the music

#include "examples.h"
#include "tune.h"

#define BARS 80
#define WINDOW 4096

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - spectrum", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();
    static uint64_t position = 0;
    RLAudioSource source = { &position, TUNE_RATE, 1, TUNE_LENGTH * TUNE_RATE, ReadTune, SeekTune, NULL };
    RLMusic music = rlLoadMusicFromSource(&source);
    rlPlayMusic(music);
    float bars[BARS] = { 0 }, peaks[BARS] = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        // The samples around what is heard now, with soft ends. Every fourth is enough for these tones.
        static float samples[WINDOW / 4];
        uint64_t now = (uint64_t)(rlGetMusicTime(music) * TUNE_RATE);
        for (int i = 0; i < WINDOW / 4; i++)
            samples[i] = GetTuneSample(now + i * 4) * (0.5f - 0.5f * cosf(i * 2 * RL_PI / (WINDOW / 4)));

        rlClearBackground((RLColor){ 20, 20, 30, 255 });
        for (int i = 0; i < BARS; i++)
        {
            // Compares them with a wave of each frequency. The bars go from 50 to 3000 Hz.
            float frequency = 50 * powf(60, (float)i / BARS), turn = frequency * 4 * 2 * RL_PI / TUNE_RATE;
            float real = 0, other = 0;
            for (int j = 0; j < WINDOW / 4; j++)
            {
                real += samples[j] * cosf(j * turn);
                other += samples[j] * sinf(j * turn);
            }
            float value = rlClamp(1 + log10f(sqrtf(real * real + other * other) / (WINDOW / 16) + 0.001f) / 2.2f, 0, 1);
            bars[i] = fmaxf(value, bars[i] - rlGetFrameTime() * 1.5f);
            peaks[i] = fmaxf(bars[i], peaks[i] - rlGetFrameTime() * 0.3f);

            float x = 20 + i * 11.5f;
            rlDrawRectangle((RLRectangle2F){ x, 500 - bars[i] * 400, 9, bars[i] * 400 }, rlColorFromHSV(200 - bars[i] * 200, 0.8f, 1));
            rlDrawRectangle((RLRectangle2F){ x, 496 - peaks[i] * 400, 9, 3 }, WHITE);
        }
        rlDrawText(NULL, "Low tones are on the left, and high ones on the right", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlDestroyMusic(music);
    rlShutdown();
    return 0;
}
