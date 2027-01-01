// synthesizer.c : Sound that is calculated while it plays

#include "examples.h"

typedef struct Voice
{
    // The window writes these and the audio thread reads them
    volatile float Frequency, Volume;
    volatile int Shape;
    // Only for the audio thread
    float Phase, Smooth;
}Voice;

static float GetShape(int shape, float phase)
{
    switch (shape)
    {
        case 1: return phase < 0.5f ? 0.6f : -0.6f;
        case 2: return phase * 1.4f - 0.7f;
        case 3: return fabsf(phase * 4 - 2) - 1;
        default: return sinf(phase * 2 * RL_PI);
    }
}

// Called from the audio thread whenever it needs more
static uint32_t ReadVoice(void* userData, float* samples, uint32_t frameCount)
{
    Voice* voice = (Voice*)userData;
    for (uint32_t i = 0; i < frameCount; i++)
    {
        // The phase goes on when the frequency changes, or there would be clicks
        voice->Phase = fmodf(voice->Phase + voice->Frequency / 48000, 1);
        voice->Smooth += (voice->Volume - voice->Smooth) * 0.001f;
        samples[i] = GetShape(voice->Shape, voice->Phase) * voice->Smooth;
    }
    return frameCount;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - synthesizer", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();
    const char* const names[] = { "Sine", "Square", "Saw", "Triangle" };
    static Voice voice = { 440, 0, 0, 0, 0 };
    RLAudioSource source = { &voice, 48000, 1, 0, ReadVoice, NULL, NULL };
    RLMusic music = rlLoadMusicFromSource(&source);
    rlPlayMusic(music);

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            voice.Shape = (voice.Shape + 1) % 4;
        RLPoint2F mouse = rlGetMousePosition();
        bool isDown = rlIsMouseButtonDown(RLMB_LEFT);
        if (isDown)
            voice.Frequency = 110 * powf(2, rlClamp(mouse.X / 960, 0, 1) * 4);      // Four octaves
        voice.Volume = isDown ? rlClamp(1 - mouse.Y / 540, 0, 1) * 0.4f : 0;

        rlClearBackground(RAYWHITE);
        RLPoint2F wave[481];
        for (int i = 0; i <= 480; i++)
            wave[i] = (RLPoint2F){ i * 2.0f, 290 - GetShape(voice.Shape, fmodf(i / 24000.0f * voice.Frequency, 1)) * 130 };
        rlDrawLineStrip(wave, 481, false, 3, isDown ? RED : GRAY);
        rlDrawText(NULL, "Hold the left button: sideways is the pitch, up is louder", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Space: %s, %.0f Hz", names[voice.Shape], voice.Frequency), (RLPoint2F){ 20, 50 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyMusic(music);
    rlShutdown();
    return 0;
}
