#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "reylib_lib_utils.h"

// Sounds and music. Audio is off until rlInitAudio is called.
//
//  - Without audio everything here can still be called, it is just silent. A game does not have to check for it.
//  - Volume is 1 for unchanged and 0 for silent.
//  - Pitch is 1 for unchanged and 2 for twice as fast and an octave higher.
//  - Pan goes from -1 (left) over 0 (center) to 1 (right).
//  - To load WAV, MP3 and OGG files, see reylib_io_audio.h.
//  - Call these from one thread only. Just loading waves, sounds and music works in any thread.

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Returns false if there is no audio device that can be used
    RL_API bool rlInitAudio(void);

    // Stops everything that plays. Sounds and music stay valid and can be destroyed before or after. rlShutdown also does this.
    RL_API void rlShutdownAudio(void);
    RL_API bool rlIsAudioReady(void);

    RL_API void rlSetMasterVolume(float volume);
    RL_API float rlGetMasterVolume(void);

    // Audio in memory that can be changed. The channels of a frame are next to each other, samples go from -1 to 1.
    typedef struct RLWave
    {
        float* Samples;             // FrameCount * Channels, allocated with rlMemAlloc
        uint32_t FrameCount;
        uint32_t SampleRate;        // Frames per second, 4000 to 384000
        uint32_t Channels;          // 1 or 2
    }RLWave;

    // All of these return a wave with NULL Samples on failure. New waves are silent.
    RL_API RLWave rlNewWave(uint32_t frameCount, uint32_t sampleRate, uint32_t channels);
    RL_API RLWave rlCopyWave(RLWave wave);
    RL_API void rlDestroyWave(RLWave wave);

    // Audio that is ready to play, for effects
    typedef struct RLSound
    {
        void* Sound;
        float Length;               // In seconds
    }RLSound;

    // Copies the wave, so it can be changed or destroyed afterwards. Returns a sound with a NULL Sound on failure.
    RL_API RLSound rlLoadSoundFromWave(RLWave wave);
    RL_API void rlDestroySound(RLSound sound);

    // One playback of a sound. Voices that have ended can still be used, that does nothing. 0 is never playing.
    typedef uint32_t RLVoice;

    // The same sound can play several times at once. With more than 64 voices, the oldest one that does not loop is stopped.
    RL_API RLVoice rlPlaySound(RLSound sound);
    RL_API RLVoice rlPlaySoundWithOptions(RLSound sound, float volume, float pitch, float pan, bool loop);

    // For all voices of the sound
    RL_API void rlStopSound(RLSound sound);
    RL_API bool rlIsSoundPlaying(RLSound sound);

    RL_API void rlStopVoice(RLVoice voice);
    RL_API void rlPauseVoice(RLVoice voice);
    RL_API void rlResumeVoice(RLVoice voice);
    RL_API bool rlIsVoicePlaying(RLVoice voice);        // False while it is paused
    RL_API void rlSetVoiceVolume(RLVoice voice, float volume);
    RL_API void rlSetVoicePitch(RLVoice voice, float pitch);
    RL_API void rlSetVoicePan(RLVoice voice, float pan);

    // Where music gets its samples from while it plays, for example a file decoder or a synthesizer.
    // The functions are called from the audio thread, but never two at the same time. They must not call reylib.
    typedef struct RLAudioSource
    {
        void* UserData;
        uint32_t SampleRate;        // 4000 to 384000
        uint32_t Channels;          // 1 or 2
        uint64_t FrameCount;        // 0 if it is not known or has no end

        // Writes up to frameCount frames and returns how many. 0 is the end.
        uint32_t (*Read)(void* userData, float* samples, uint32_t frameCount);

        // Both can be NULL. Without Seek, music can not loop or start again.
        bool (*Seek)(void* userData, uint64_t frame);
        void (*Close)(void* userData);
    }RLAudioSource;

    // Audio that is read while it plays, so that long music does not need much memory. It does not need an update every frame.
    typedef struct RLMusic
    {
        void* Music;
        float Length;               // In seconds, 0 if it is not known
    }RLMusic;

    // Returns music with a NULL Music on failure, then the source is not closed. Otherwise rlDestroyMusic closes it.
    RL_API RLMusic rlLoadMusicFromSource(const RLAudioSource* source);
    RL_API void rlDestroyMusic(RLMusic music);

    // Begins at the start. Music loops, unless that is turned off.
    RL_API void rlPlayMusic(RLMusic music);
    RL_API void rlStopMusic(RLMusic music);
    RL_API void rlPauseMusic(RLMusic music);
    RL_API void rlResumeMusic(RLMusic music);
    RL_API bool rlIsMusicPlaying(RLMusic music);        // False while it is paused
    RL_API void rlSetMusicLooping(RLMusic music, bool loop);
    RL_API void rlSetMusicVolume(RLMusic music, float volume);
    RL_API void rlSetMusicPitch(RLMusic music, float pitch);
    RL_API void rlSetMusicPan(RLMusic music, float pan);

    // In seconds. Seeking only works while the music plays or is paused.
    RL_API void rlSeekMusic(RLMusic music, float time);
    RL_API float rlGetMusicTime(RLMusic music);

#if defined(__cplusplus)
}

inline RLMusic rlLoadMusicFromSource(const RLAudioSource& source) { return rlLoadMusicFromSource(&source); }
#endif
