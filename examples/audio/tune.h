// A little tune that is calculated, so that the examples do not need a music file
#pragma once

#include "examples.h"

#define TUNE_RATE 48000
#define TUNE_LENGTH 16              // In seconds, then it begins again

// One sample of it, from -1 to 1
static inline float GetTuneSample(uint64_t frame)
{
    // Four chords, and the steps that the high voice takes through them
    static const float chords[4][4] = { { 220.0f, 261.6f, 329.6f, 440.0f }, { 174.6f, 220.0f, 261.6f, 349.2f }, { 130.8f, 196.0f, 261.6f, 329.6f }, { 196.0f, 246.9f, 293.7f, 392.0f } };
    static const int steps[16] = { 0, 2, 3, 1, 2, 0, 3, 2, 1, 3, 2, 0, 3, 1, 2, 3 };

    double time = (double)(frame % (TUNE_LENGTH * TUNE_RATE)) / TUNE_RATE;
    const float* chord = chords[(int)(time / 4)];
    int step = (int)(time * 4);
    float noteTime = (float)(time * 4 - step) / 4, beatTime = (float)fmod(time, 1);

    float high = chord[steps[step % 16]] * 2, low = chord[0] / 2;
    float attack = fminf(noteTime * 200, 1), turn = (float)(2 * RL_PI);
    float voice = (sinf(noteTime * high * turn) + 0.4f * sinf(noteTime * high * 2 * turn)) * expf(-noteTime * 9) * attack;
    float bass = sinf(beatTime * low * turn) * expf(-beatTime * 2) * fminf(beatTime * 200, 1);
    float drum = sinf(30 * (1 - expf(-beatTime * 25))) * expf(-beatTime * 12) * fminf(beatTime * 400, 1);
    return voice * 0.22f + bass * 0.3f + drum * 0.35f;
}

// For rlLoadMusicFromSource. UserData is a uint64_t with the position.
static inline uint32_t ReadTune(void* userData, float* samples, uint32_t frameCount)
{
    uint64_t* position = (uint64_t*)userData;
    uint32_t count = 0;
    while (count < frameCount && *position < TUNE_LENGTH * TUNE_RATE)
        samples[count++] = GetTuneSample((*position)++);
    return count;
}

static inline bool SeekTune(void* userData, uint64_t frame)
{
    *(uint64_t*)userData = frame;
    return true;
}
