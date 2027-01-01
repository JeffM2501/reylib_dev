// There is no #pragma once here on purpose. The implementation also works if this was already included without it.

// Optional audio file loading, not part of the core library and not included by reylib.h.
//
// Include this where you need it. In exactly one C or C++ file, define the implementation first:
//
//     #define REYLIB_IO_AUDIO_IMPLEMENTATION
//     #include "reylib_io_audio.h"
//
// That file also needs dr_wav.h, dr_mp3.h and stb_vorbis.c, from the external folder, in its include path.
// Reads WAV, MP3 and OGG Vorbis. To leave formats out, define REYLIB_IO_AUDIO_NO_WAV, REYLIB_IO_AUDIO_NO_MP3
// or REYLIB_IO_AUDIO_NO_OGG before the implementation. Their library is then not needed.
//
// The format is recognized by what is in the file, not by its name. Files with 3 to 8 channels become mono.
// Only load files you trust, the decoders are not made for files that want to do harm.

#include <stddef.h>

#include "reylib_audio.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // Both return a wave with NULL Samples on failure. Destroy waves with rlDestroyWave.
    RLWave rlLoadWave(const char* filePath);
    RLWave rlLoadWaveFromMemory(const void* fileData, size_t fileSize);

    // Decodes the whole file, for effects. Returns a sound with a NULL Sound on failure. Destroy sounds with rlDestroySound.
    RLSound rlLoadSound(const char* filePath);

    // Keeps the file in memory as it is and decodes it while it plays.
    // Both return music with a NULL Music on failure. Destroy music with rlDestroyMusic.
    RLMusic rlLoadMusic(const char* filePath);
    RLMusic rlLoadMusicFromMemory(const void* fileData, size_t fileSize);    // Copies the data

#if defined(__cplusplus)
}
#endif

#if defined(REYLIB_IO_AUDIO_IMPLEMENTATION) && !defined(REYLIB_IO_AUDIO_IMPLEMENTED)
#define REYLIB_IO_AUDIO_IMPLEMENTED

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "reylib_io_open.h"
#include "reylib_memory.h"

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-value"
#if !defined(__clang__)
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
#elif defined(_MSC_VER)
#pragma warning(push, 0)
#pragma warning(disable: 4456 4457 4505 4701 4703)
#endif

// All of them are private to this file, so a program can also use its own copies

#if !defined(REYLIB_IO_AUDIO_NO_WAV)
#define DRWAV_API static
#define DRWAV_PRIVATE static
#define DR_WAV_NO_STDIO
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#endif

#if !defined(REYLIB_IO_AUDIO_NO_MP3)
#define DRMP3_API static
#define DRMP3_PRIVATE static
#define DR_MP3_NO_STDIO
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

// To find a position in an MP3 it has to be decoded from the nearest of these
#define RL_IO_AUDIO_SEEK_POINTS 256
#endif

#if !defined(REYLIB_IO_AUDIO_NO_OGG)
// stb_vorbis has no option to be private, so its functions get other names
#define stb_vorbis_get_info                     rlIoVorbis_get_info
#define stb_vorbis_get_comment                  rlIoVorbis_get_comment
#define stb_vorbis_get_error                    rlIoVorbis_get_error
#define stb_vorbis_close                        rlIoVorbis_close
#define stb_vorbis_get_sample_offset            rlIoVorbis_get_sample_offset
#define stb_vorbis_get_sample_offset64          rlIoVorbis_get_sample_offset64
#define stb_vorbis_get_playback_sample_offset   rlIoVorbis_get_playback_sample_offset
#define stb_vorbis_get_playback_sample_offset64 rlIoVorbis_get_playback_sample_offset64
#define stb_vorbis_get_file_offset              rlIoVorbis_get_file_offset
#define stb_vorbis_open_memory                  rlIoVorbis_open_memory
#define stb_vorbis_seek_frame                   rlIoVorbis_seek_frame
#define stb_vorbis_seek_frame64                 rlIoVorbis_seek_frame64
#define stb_vorbis_seek                         rlIoVorbis_seek
#define stb_vorbis_seek64                       rlIoVorbis_seek64
#define stb_vorbis_seek_start                   rlIoVorbis_seek_start
#define stb_vorbis_stream_length_in_samples     rlIoVorbis_stream_length_in_samples
#define stb_vorbis_stream_length_in_samples64   rlIoVorbis_stream_length_in_samples64
#define stb_vorbis_stream_length_in_seconds     rlIoVorbis_stream_length_in_seconds
#define stb_vorbis_get_frame_float              rlIoVorbis_get_frame_float
#define stb_vorbis_get_samples_float_interleaved rlIoVorbis_get_samples_float_interleaved
#define stb_vorbis_get_samples_float            rlIoVorbis_get_samples_float
#define mdct_init                               rlIoVorbis_mdct_init
#define mdct_clear                              rlIoVorbis_mdct_clear
#define mdct_backward                           rlIoVorbis_mdct_backward

#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_INTEGER_CONVERSION
#include "stb_vorbis.c"

// Short names that would get in the way of the program
#undef L
#undef C
#undef R
#endif

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

#define RL_IO_AUDIO_MAX_CHANNELS 8
#define RL_IO_AUDIO_CHUNK_FRAMES 1024

typedef enum rlIoAudioFormat
{
    RL_IO_AUDIO_NONE = 0,
    RL_IO_AUDIO_WAV,
    RL_IO_AUDIO_MP3,
    RL_IO_AUDIO_OGG
}rlIoAudioFormat;

typedef struct rlIoAudioDecoder
{
    rlIoAudioFormat Format;
    uint32_t SampleRate;
    uint32_t FileChannels;
    uint32_t Channels;          // What is returned, 1 or 2
    uint64_t FrameCount;

    void* OwnedData;            // The file, only for music
#if !defined(REYLIB_IO_AUDIO_NO_WAV)
    drwav Wav;
#endif
#if !defined(REYLIB_IO_AUDIO_NO_MP3)
    drmp3 Mp3;
    drmp3_seek_point* SeekPoints;
#endif
#if !defined(REYLIB_IO_AUDIO_NO_OGG)
    stb_vorbis* Ogg;
#endif
}rlIoAudioDecoder;

static void rlIoAudioCloseDecoder(rlIoAudioDecoder* decoder)
{
#if !defined(REYLIB_IO_AUDIO_NO_WAV)
    if (decoder->Format == RL_IO_AUDIO_WAV)
        drwav_uninit(&decoder->Wav);
#endif
#if !defined(REYLIB_IO_AUDIO_NO_MP3)
    if (decoder->Format == RL_IO_AUDIO_MP3)
        drmp3_uninit(&decoder->Mp3);
    free(decoder->SeekPoints);
    decoder->SeekPoints = NULL;
#endif
#if !defined(REYLIB_IO_AUDIO_NO_OGG)
    if (decoder->Format == RL_IO_AUDIO_OGG)
        stb_vorbis_close(decoder->Ogg);
#endif
    decoder->Format = RL_IO_AUDIO_NONE;
}

// The data has to stay where it is until the decoder is closed. The decoder must not be moved.
static bool rlIoAudioOpenDecoder(rlIoAudioDecoder* decoder, const void* data, size_t size)
{
    memset(decoder, 0, sizeof(rlIoAudioDecoder));
    if (!data || size < 4 || size > INT_MAX)
        return false;

#if !defined(REYLIB_IO_AUDIO_NO_WAV)
    if (drwav_init_memory(&decoder->Wav, data, size, NULL))
    {
        decoder->Format = RL_IO_AUDIO_WAV;
        decoder->SampleRate = decoder->Wav.sampleRate;
        decoder->FileChannels = decoder->Wav.channels;
        decoder->FrameCount = decoder->Wav.totalPCMFrameCount;
    }
#endif

#if !defined(REYLIB_IO_AUDIO_NO_OGG)
    if (decoder->Format == RL_IO_AUDIO_NONE && memcmp(data, "OggS", 4) == 0)
    {
        int error = 0;
        decoder->Ogg = stb_vorbis_open_memory((const unsigned char*)data, (int)size, &error, NULL);
        if (!decoder->Ogg)
            return false;

        stb_vorbis_info info = stb_vorbis_get_info(decoder->Ogg);
        decoder->Format = RL_IO_AUDIO_OGG;
        decoder->SampleRate = info.sample_rate;
        decoder->FileChannels = (uint32_t)info.channels;
        decoder->FrameCount = stb_vorbis_stream_length_in_samples(decoder->Ogg);
    }
#endif

#if !defined(REYLIB_IO_AUDIO_NO_MP3)
    // Last, because MP3 files have no clear mark at their start
    if (decoder->Format == RL_IO_AUDIO_NONE && drmp3_init_memory(&decoder->Mp3, data, size, NULL))
    {
        decoder->Format = RL_IO_AUDIO_MP3;
        decoder->SampleRate = decoder->Mp3.sampleRate;
        decoder->FileChannels = decoder->Mp3.channels;
        decoder->FrameCount = drmp3_get_pcm_frame_count(&decoder->Mp3);
    }
#endif

    if (decoder->FileChannels == 0 || decoder->FileChannels > RL_IO_AUDIO_MAX_CHANNELS)
    {
        rlIoAudioCloseDecoder(decoder);
        return false;
    }

    decoder->Channels = decoder->FileChannels <= 2 ? decoder->FileChannels : 1;
    return true;
}

// Returns the number of frames, with the channels of the file
static uint32_t rlIoAudioDecode(rlIoAudioDecoder* decoder, float* samples, uint32_t frameCount)
{
    switch (decoder->Format)
    {
#if !defined(REYLIB_IO_AUDIO_NO_WAV)
    case RL_IO_AUDIO_WAV:
        return (uint32_t)drwav_read_pcm_frames_f32(&decoder->Wav, frameCount, samples);
#endif
#if !defined(REYLIB_IO_AUDIO_NO_MP3)
    case RL_IO_AUDIO_MP3:
        return (uint32_t)drmp3_read_pcm_frames_f32(&decoder->Mp3, frameCount, samples);
#endif
#if !defined(REYLIB_IO_AUDIO_NO_OGG)
    case RL_IO_AUDIO_OGG:
        return (uint32_t)stb_vorbis_get_samples_float_interleaved(decoder->Ogg, (int)decoder->FileChannels, samples, (int)(frameCount * decoder->FileChannels));
#endif
    default:
        return 0;
    }
}

static uint32_t rlIoAudioRead(void* userData, float* samples, uint32_t frameCount)
{
    rlIoAudioDecoder* decoder = (rlIoAudioDecoder*)userData;
    if (decoder->FileChannels == decoder->Channels)
        return rlIoAudioDecode(decoder, samples, frameCount);

    float decoded[RL_IO_AUDIO_CHUNK_FRAMES * RL_IO_AUDIO_MAX_CHANNELS];
    if (frameCount > RL_IO_AUDIO_CHUNK_FRAMES)
        frameCount = RL_IO_AUDIO_CHUNK_FRAMES;

    uint32_t count = rlIoAudioDecode(decoder, decoded, frameCount);
    for (uint32_t i = 0; i < count; i++)
    {
        float sum = 0;
        for (uint32_t channel = 0; channel < decoder->FileChannels; channel++)
            sum += decoded[i * decoder->FileChannels + channel];
        samples[i] = sum / (float)decoder->FileChannels;
    }

    return count;
}

static bool rlIoAudioSeek(void* userData, uint64_t frame)
{
    rlIoAudioDecoder* decoder = (rlIoAudioDecoder*)userData;
    switch (decoder->Format)
    {
#if !defined(REYLIB_IO_AUDIO_NO_WAV)
    case RL_IO_AUDIO_WAV:
        return drwav_seek_to_pcm_frame(&decoder->Wav, frame) != 0;
#endif
#if !defined(REYLIB_IO_AUDIO_NO_MP3)
    case RL_IO_AUDIO_MP3:
        return drmp3_seek_to_pcm_frame(&decoder->Mp3, frame) != 0;
#endif
#if !defined(REYLIB_IO_AUDIO_NO_OGG)
    case RL_IO_AUDIO_OGG:
        if (frame == 0)
            return stb_vorbis_seek_start(decoder->Ogg) != 0;
        return stb_vorbis_seek(decoder->Ogg, (unsigned int)frame) != 0;
#endif
    default:
        return false;
    }
}

static void rlIoAudioClose(void* userData)
{
    rlIoAudioDecoder* decoder = (rlIoAudioDecoder*)userData;
    rlIoAudioCloseDecoder(decoder);
    free(decoder->OwnedData);
    free(decoder);
}

// Free the result with free. Returns NULL on failure.
static void* rlIoAudioReadFile(const char* filePath, size_t* size)
{
    FILE* file = rlIoOpenFile(filePath);
    if (!file)
        return NULL;

    void* data = NULL;
    long length = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    if (length > 0 && fseek(file, 0, SEEK_SET) == 0)
        data = malloc((size_t)length);

    if (data && fread(data, 1, (size_t)length, file) != (size_t)length)
    {
        free(data);
        data = NULL;
    }

    fclose(file);
    *size = data ? (size_t)length : 0;
    return data;
}

// Takes over the data, which has to come from malloc
static RLMusic rlIoAudioOpenMusic(void* data, size_t size)
{
    RLMusic music = { 0 };

    rlIoAudioDecoder* decoder = (rlIoAudioDecoder*)malloc(sizeof(rlIoAudioDecoder));
    if (!decoder || !rlIoAudioOpenDecoder(decoder, data, size))
    {
        free(decoder);
        free(data);
        return music;
    }

    decoder->OwnedData = data;

#if !defined(REYLIB_IO_AUDIO_NO_MP3)
    if (decoder->Format == RL_IO_AUDIO_MP3)
    {
        // Seeking also works without them, only slower
        drmp3_uint32 pointCount = RL_IO_AUDIO_SEEK_POINTS;
        decoder->SeekPoints = (drmp3_seek_point*)malloc(sizeof(drmp3_seek_point) * pointCount);
        if (decoder->SeekPoints && drmp3_calculate_seek_points(&decoder->Mp3, &pointCount, decoder->SeekPoints))
            drmp3_bind_seek_table(&decoder->Mp3, pointCount, decoder->SeekPoints);
    }
#endif

    RLAudioSource source = { 0 };
    source.UserData = decoder;
    source.SampleRate = decoder->SampleRate;
    source.Channels = decoder->Channels;
    source.FrameCount = decoder->FrameCount;
    source.Read = rlIoAudioRead;
    source.Seek = rlIoAudioSeek;
    source.Close = rlIoAudioClose;

    music = rlLoadMusicFromSource(&source);
    if (!music.Music)
        rlIoAudioClose(decoder);
    return music;
}

#if defined(__cplusplus)
extern "C" {
#endif

RLWave rlLoadWaveFromMemory(const void* fileData, size_t fileSize)
{
    RLWave wave = { 0 };

    // Too large for the stack
    rlIoAudioDecoder* decoder = (rlIoAudioDecoder*)malloc(sizeof(rlIoAudioDecoder));
    if (!decoder || !rlIoAudioOpenDecoder(decoder, fileData, fileSize))
    {
        free(decoder);
        return wave;
    }

    // Grows while reading, because the length in the file can be missing or wrong
    float* samples = NULL;
    size_t capacity = 0;
    size_t frameCount = 0;
    bool isComplete = false;

    while (!isComplete)
    {
        if (frameCount + RL_IO_AUDIO_CHUNK_FRAMES > capacity)
        {
            size_t newCapacity = capacity * 2 + RL_IO_AUDIO_CHUNK_FRAMES * 16;
            float* newSamples = NULL;
            if (newCapacity <= UINT32_MAX && newCapacity <= SIZE_MAX / sizeof(float) / decoder->Channels)
                newSamples = (float*)rlMemRealloc(samples, newCapacity * decoder->Channels * sizeof(float));
            if (!newSamples)
                break;

            samples = newSamples;
            capacity = newCapacity;
        }

        uint32_t count = rlIoAudioRead(decoder, samples + frameCount * decoder->Channels, RL_IO_AUDIO_CHUNK_FRAMES);
        frameCount += count;
        isComplete = count == 0;
    }

    if (isComplete && frameCount > 0)
    {
        // Gives back what is not used. If that fails, the larger one is still there.
        float* smaller = (float*)rlMemRealloc(samples, frameCount * decoder->Channels * sizeof(float));

        wave.Samples = smaller ? smaller : samples;
        wave.FrameCount = (uint32_t)frameCount;
        wave.SampleRate = decoder->SampleRate;
        wave.Channels = decoder->Channels;
    }
    else
        rlMemFree(samples);

    rlIoAudioCloseDecoder(decoder);
    free(decoder);
    return wave;
}

RLWave rlLoadWave(const char* filePath)
{
    size_t size = 0;
    void* data = rlIoAudioReadFile(filePath, &size);
    RLWave wave = rlLoadWaveFromMemory(data, size);
    free(data);
    return wave;
}

RLSound rlLoadSound(const char* filePath)
{
    RLWave wave = rlLoadWave(filePath);
    RLSound sound = rlLoadSoundFromWave(wave);
    rlDestroyWave(wave);
    return sound;
}

RLMusic rlLoadMusic(const char* filePath)
{
    size_t size = 0;
    void* data = rlIoAudioReadFile(filePath, &size);
    return rlIoAudioOpenMusic(data, size);
}

RLMusic rlLoadMusicFromMemory(const void* fileData, size_t fileSize)
{
    void* copy = fileData && fileSize > 0 ? malloc(fileSize) : NULL;
    if (copy)
        memcpy(copy, fileData, fileSize);
    return rlIoAudioOpenMusic(copy, copy ? fileSize : 0);
}

#if defined(__cplusplus)
}
#endif

#endif
