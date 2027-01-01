// music_effects.c : Changes music on its way to the speakers

#include "examples.h"
#include "tune.h"

// Any source can be put inside of another one that changes its samples
typedef struct Effects
{
    uint64_t Position;
    // The window writes these and the audio thread reads them
    volatile float Cutoff, Echo;
    // Only for the audio thread
    float Low;
    float Delay[TUNE_RATE / 3];
    uint32_t DelayPosition;
}Effects;

static uint32_t ReadWithEffects(void* userData, float* samples, uint32_t frameCount)
{
    Effects* effects = (Effects*)userData;
    uint32_t count = ReadTune(&effects->Position, samples, frameCount);
    float amount = 1 - expf(-2 * RL_PI * effects->Cutoff / TUNE_RATE);
    for (uint32_t i = 0; i < count; i++)
    {
        // Only follows slowly, so fast changes get lost, and those are the high tones
        effects->Low += (samples[i] - effects->Low) * amount;

        float* delayed = &effects->Delay[effects->DelayPosition];
        float mixed = effects->Low + *delayed * effects->Echo;
        *delayed = mixed;
        effects->DelayPosition = (effects->DelayPosition + 1) % (TUNE_RATE / 3);
        samples[i] = rlClamp(mixed, -1, 1);
    }
    return count;
}

static bool SeekWithEffects(void* userData, uint64_t frame)
{
    return SeekTune(&((Effects*)userData)->Position, frame);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - music effects", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();
    static Effects effects = { 0 };
    bool isMuffled = false, hasEcho = false;
    float cutoff = 500, echo = 0.5f;
    effects.Cutoff = 20000;
    RLAudioSource source = { &effects, TUNE_RATE, 1, TUNE_LENGTH * TUNE_RATE, ReadWithEffects, SeekWithEffects, NULL };
    RLMusic music = rlLoadMusicFromSource(&source);
    rlPlayMusic(music);

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Effects that are applied while the music plays", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        isMuffled = exCheckBox((RLPoint2F){ 300, 180 }, "Only low tones, as from behind a wall", isMuffled);
        cutoff = exSlider((RLRectangle2F){ 300, 210, 360, 28 }, "Up to this frequency", cutoff, 100, 5000);
        hasEcho = exCheckBox((RLPoint2F){ 300, 280 }, "Echo", hasEcho);
        echo = exSlider((RLRectangle2F){ 300, 310, 360, 28 }, "Strength", echo, 0, 0.8f);
        effects.Cutoff = isMuffled ? cutoff : 20000;
        effects.Echo = hasEcho ? echo : 0;

        rlEndFrame();
    }

    rlDestroyMusic(music);
    rlShutdown();
    return 0;
}
