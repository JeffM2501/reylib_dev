// wave_editor.c : Changes a recording before it becomes a sound

#include "examples.h"

static RLSound Apply(RLWave original, float start, float end, float volume, bool isReversed)
{
    uint32_t first = (uint32_t)(start * original.FrameCount), last = (uint32_t)(end * original.FrameCount);
    RLWave part = rlNewWave(last > first ? last - first : 1, original.SampleRate, 1);
    for (uint32_t i = 0; part.Samples && first + i < last; i++)
        part.Samples[i] = rlClamp(original.Samples[isReversed ? last - 1 - i : first + i] * volume, -1, 1);
    RLSound sound = rlLoadSoundFromWave(part);
    rlDestroyWave(part);
    return sound;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - wave editor", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();

    // Three tones one after another. rlLoadWave in reylib_io_audio.h reads files.
    RLWave wave = rlNewWave(72000, 48000, 1);
    for (int i = 0; i < 3; i++)
    {
        RLWave tone = exMakeTone(330.0f + i * 110, 0.5f);
        if (wave.Samples && tone.Samples)
            memcpy(wave.Samples + i * 24000, tone.Samples, tone.FrameCount * sizeof(float));
        rlDestroyWave(tone);
    }
    float start = 0, end = 1, volume = 1;
    bool isReversed = false;
    RLSound sound = { 0 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawRectangle((RLRectangle2F){ 30 + 900 * start, 70, 900 * (end - start), 240 }, rlColorAlpha(SKYBLUE, 0.3f));
        for (int i = 0; wave.Samples && i < 900; i++)
        {
            // The highest and the lowest sample of each column
            float low = 0, high = 0;
            for (uint32_t j = 0; j < 80; j++)
            {
                low = fminf(low, wave.Samples[i * 80 + j]);
                high = fmaxf(high, wave.Samples[i * 80 + j]);
            }
            bool isUsed = i >= start * 900 && i < end * 900;
            rlDrawRectangle((RLRectangle2F){ 30.0f + i, 190 - high * volume * 250, 1, (high - low) * volume * 250 + 1 }, isUsed ? DARKBLUE : LIGHTGRAY);
        }

        start = fminf(exSlider((RLRectangle2F){ 30, 340, 300, 28 }, "Start", start, 0, 1), end);
        end = fmaxf(exSlider((RLRectangle2F){ 30, 375, 300, 28 }, "End", end, 0, 1), start);
        volume = exSlider((RLRectangle2F){ 30, 410, 300, 28 }, "Volume", volume, 0, 2);
        isReversed = exCheckBox((RLPoint2F){ 30, 450 }, "Backwards", isReversed);
        if (exButton((RLRectangle2F){ 360, 340, 160, 40 }, "Play") || rlIsPhysicalKeyPressed(RLPK_SPACE))
        {
            rlDestroySound(sound);
            sound = Apply(wave, start, end, volume, isReversed);
            rlPlaySound(sound);
        }
        rlDrawText(NULL, "Cut out a part of the wave, and press Space to hear it", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroySound(sound);
    rlDestroyWave(wave);
    rlShutdown();
    return 0;
}
