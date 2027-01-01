#include "reylib_audio.h"
#include "reylib_memory.h"
#include "reylib_log.h"

#include <math.h>

#include "SDL3/SDL.h"

#define MAX_VOICES 64
#define CHUNK_FRAMES 512

#define MIN_SAMPLE_RATE 4000
#define MAX_SAMPLE_RATE 384000

// Everything is sent to SDL in stereo
#define OUTPUT_FRAME_SIZE (2 * (int)sizeof(float))

// Something that plays. SDL's audio thread asks the stream for data, and FillStream gets it from the source.
// Values that FillStream uses are only changed while the stream is locked or not bound to the device.
typedef struct Player
{
    SDL_AudioStream* Stream;    // Created when it is first played, SDL destroys it when audio is shut down
    RLAudioSource Source;

    bool IsActive;              // Playing, paused, or at its end without anyone having noticed yet
    bool IsPaused;
    float Volume;
    float Pitch;

    bool IsLooping;
    bool HasEnded;              // The source has, the stream can still have some of it
    float Pan;
    uint64_t Position;          // Frames read from the source since its start
}Player;

typedef struct Voice
{
    Player Player;
    const RLWave* Wave;
    uint32_t Cursor;
    uint32_t Generation;        // Part of the handle, so that old handles do not control new voices
    uint64_t StartOrder;
}Voice;

typedef struct Music
{
    Player Player;
    struct Music* Next;
}Music;

static SDL_AudioDeviceID Device = 0;
static float MasterVolume = 1;
static Voice Voices[MAX_VOICES] = { 0 };
static uint64_t VoicesStarted = 0;
static Music* AllMusic = NULL;
static SDL_SpinLock AllMusicLock = 0;           // Music can be loaded in any thread

// Also gets rid of values that are not a number
static float LimitValue(float value, float smallest, float largest)
{
    if (!(value > smallest))
        return smallest;
    return value < largest ? value : largest;
}

static float LimitVolume(float volume)
{
    return LimitValue(volume, 0, 1000);
}

// SDL's own limits
static float LimitPitch(float pitch)
{
    return LimitValue(pitch, 0.01f, 100);
}

static float LimitPan(float pan)
{
    return pan != pan ? 0 : LimitValue(pan, -1, 1);
}

static bool IsFormatValid(uint32_t sampleRate, uint32_t channels)
{
    return sampleRate >= MIN_SAMPLE_RATE && sampleRate <= MAX_SAMPLE_RATE && (channels == 1 || channels == 2);
}

// Players

// Called from the audio thread, with the stream locked. NeededSize is in the format of the source.
static void SDLCALL FillStream(void* userData, SDL_AudioStream* stream, int neededSize, int totalSize)
{
    (void)totalSize;

    Player* player = (Player*)userData;
    const RLAudioSource* source = &player->Source;

    float samples[CHUNK_FRAMES * 2];
    float output[CHUNK_FRAMES * 2];

    // Turning one side down keeps the center as loud as the original
    float left = SDL_min(1 - player->Pan, 1.0f);
    float right = SDL_min(1 + player->Pan, 1.0f);

    int framesNeeded = (neededSize + OUTPUT_FRAME_SIZE - 1) / OUTPUT_FRAME_SIZE;
    bool wasRewound = false;

    while (framesNeeded > 0 && !player->HasEnded)
    {
        uint32_t wanted = (uint32_t)SDL_min(framesNeeded, CHUNK_FRAMES);
        uint32_t count = source->Read(source->UserData, samples, wanted);
        count = SDL_min(count, wanted);

        if (count == 0)
        {
            // Nothing right after rewinding means that the source is empty
            if (player->IsLooping && !wasRewound && source->Seek && source->Seek(source->UserData, 0))
            {
                wasRewound = true;
                player->Position = 0;
                continue;
            }

            player->HasEnded = true;
            SDL_FlushAudioStream(stream);
            break;
        }

        wasRewound = false;
        for (uint32_t i = 0; i < count; i++)
        {
            output[i * 2] = samples[i * source->Channels] * left;
            output[i * 2 + 1] = samples[i * source->Channels + source->Channels - 1] * right;
        }

        SDL_PutAudioStreamData(stream, output, (int)count * OUTPUT_FRAME_SIZE);
        player->Position += count;
        framesNeeded -= (int)count;
    }
}

static void StopPlayer(Player* player)
{
    if (player->Stream)
    {
        SDL_UnbindAudioStream(player->Stream);
        SDL_ClearAudioStream(player->Stream);
    }

    player->IsActive = false;
    player->IsPaused = false;
}

static void DestroyPlayerStream(Player* player)
{
    StopPlayer(player);
    SDL_DestroyAudioStream(player->Stream);
    player->Stream = NULL;
}

// The source has to be at its start
static bool StartPlayer(Player* player)
{
    if (!Device)
        return false;

    const SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, (int)player->Source.SampleRate };

    if (!player->Stream)
    {
        // The device sets the output format when the stream is bound to it
        player->Stream = SDL_CreateAudioStream(&spec, &spec);
        if (!player->Stream)
            return false;
        SDL_SetAudioStreamGetCallback(player->Stream, FillStream, player);
    }

    player->HasEnded = false;
    player->IsPaused = false;
    player->Position = 0;

    player->IsActive = SDL_SetAudioStreamFormat(player->Stream, &spec, NULL)
        && SDL_SetAudioStreamGain(player->Stream, player->Volume)
        && SDL_SetAudioStreamFrequencyRatio(player->Stream, player->Pitch)
        && SDL_BindAudioStream(Device, player->Stream);

    if (!player->IsActive)
        RL_LOG_WARNING("AUDIO: Could not play audio: %s", SDL_GetError());

    return player->IsActive;
}

// Also stops the player if it has come to its end
static bool IsPlayerActive(Player* player)
{
    if (!player->IsActive)
        return false;

    SDL_LockAudioStream(player->Stream);
    bool isFinished = player->HasEnded && SDL_GetAudioStreamAvailable(player->Stream) <= 0;
    SDL_UnlockAudioStream(player->Stream);

    if (isFinished)
        StopPlayer(player);

    return !isFinished;
}

static bool IsPlayerPlaying(Player* player)
{
    return IsPlayerActive(player) && !player->IsPaused;
}

static void PausePlayer(Player* player)
{
    if (!IsPlayerPlaying(player))
        return;

    SDL_UnbindAudioStream(player->Stream);
    player->IsPaused = true;
}

static void ResumePlayer(Player* player)
{
    if (!player->IsActive || !player->IsPaused)
        return;

    if (SDL_BindAudioStream(Device, player->Stream))
        player->IsPaused = false;
}

static void SetPlayerVolume(Player* player, float volume)
{
    player->Volume = LimitVolume(volume);
    if (player->Stream)
        SDL_SetAudioStreamGain(player->Stream, player->Volume);
}

static void SetPlayerPitch(Player* player, float pitch)
{
    player->Pitch = LimitPitch(pitch);
    if (player->Stream)
        SDL_SetAudioStreamFrequencyRatio(player->Stream, player->Pitch);
}

static void SetPlayerPan(Player* player, float pan)
{
    SDL_LockAudioStream(player->Stream);
    player->Pan = LimitPan(pan);
    SDL_UnlockAudioStream(player->Stream);
}

// Device

static void LogDevice(void)
{
    RL_LOG_INFO("AUDIO: Device initialized successfully");
    RL_LOG_INFO("    > Backend:       SDL | %s", SDL_GetCurrentAudioDriver());

    const char* name = SDL_GetAudioDeviceName(Device);
    if (name)
        RL_LOG_INFO("    > Device:        %s", name);

    SDL_AudioSpec spec;
    int frames = 0;
    if (SDL_GetAudioDeviceFormat(Device, &spec, &frames))
    {
        RL_LOG_INFO("    > Format:        %s", SDL_GetAudioFormatName(spec.format));
        RL_LOG_INFO("    > Channels:      %d", spec.channels);
        RL_LOG_INFO("    > Sample rate:   %d", spec.freq);
        RL_LOG_INFO("    > Periods size:  %d", frames);
    }
}

bool rlInitAudio(void)
{
    if (Device)
        return true;

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        RL_LOG_WARNING("AUDIO: Could not start audio: %s", SDL_GetError());
        return false;
    }

    Device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!Device)
    {
        RL_LOG_WARNING("AUDIO: Could not open an audio device: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    SDL_SetAudioDeviceGain(Device, MasterVolume);
    LogDevice();
    return true;
}

void rlShutdownAudio(void)
{
    if (!Device)
        return;

    for (int i = 0; i < MAX_VOICES; i++)
        DestroyPlayerStream(&Voices[i].Player);

    // Loading only adds music in front of the first one
    SDL_LockSpinlock(&AllMusicLock);
    Music* first = AllMusic;
    SDL_UnlockSpinlock(&AllMusicLock);
    for (Music* music = first; music; music = music->Next)
        DestroyPlayerStream(&music->Player);

    SDL_CloseAudioDevice(Device);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    Device = 0;
    RL_LOG_INFO("AUDIO: Device closed successfully");
}

bool rlIsAudioReady(void)
{
    return Device != 0;
}

void rlSetMasterVolume(float volume)
{
    MasterVolume = LimitVolume(volume);
    if (Device)
        SDL_SetAudioDeviceGain(Device, MasterVolume);
}

float rlGetMasterVolume(void)
{
    return MasterVolume;
}

// Waves

RLWave rlNewWave(uint32_t frameCount, uint32_t sampleRate, uint32_t channels)
{
    RLWave wave = { 0 };
    if (frameCount == 0 || !IsFormatValid(sampleRate, channels))
        return wave;

    uint64_t size = (uint64_t)frameCount * channels * sizeof(float);
    if (size > SIZE_MAX)
        return wave;

    wave.Samples = (float*)rlMemAlloc((size_t)size);
    if (!wave.Samples)
        return wave;

    SDL_memset(wave.Samples, 0, (size_t)size);
    wave.FrameCount = frameCount;
    wave.SampleRate = sampleRate;
    wave.Channels = channels;
    return wave;
}

RLWave rlCopyWave(RLWave wave)
{
    RLWave copy = { 0 };
    if (!wave.Samples)
        return copy;

    copy = rlNewWave(wave.FrameCount, wave.SampleRate, wave.Channels);
    if (copy.Samples)
        SDL_memcpy(copy.Samples, wave.Samples, (size_t)wave.FrameCount * wave.Channels * sizeof(float));
    return copy;
}

void rlDestroyWave(RLWave wave)
{
    rlMemFree(wave.Samples);
}

// Sounds

static uint32_t ReadVoice(void* userData, float* samples, uint32_t frameCount)
{
    Voice* voice = (Voice*)userData;
    const RLWave* wave = voice->Wave;

    uint32_t count = SDL_min(frameCount, wave->FrameCount - voice->Cursor);
    SDL_memcpy(samples, wave->Samples + (size_t)voice->Cursor * wave->Channels, (size_t)count * wave->Channels * sizeof(float));
    voice->Cursor += count;
    return count;
}

static bool SeekVoice(void* userData, uint64_t frame)
{
    Voice* voice = (Voice*)userData;
    voice->Cursor = (uint32_t)SDL_min(frame, voice->Wave->FrameCount);
    return true;
}

RLSound rlLoadSoundFromWave(RLWave wave)
{
    RLSound sound = { 0 };

    RLWave* copy = (RLWave*)rlMemAlloc(sizeof(RLWave));
    if (!copy)
        return sound;

    *copy = rlCopyWave(wave);
    if (!copy->Samples)
    {
        rlMemFree(copy);
        return sound;
    }

    sound.Sound = copy;
    sound.Length = (float)((double)wave.FrameCount / wave.SampleRate);
    return sound;
}

void rlDestroySound(RLSound sound)
{
    if (!sound.Sound)
        return;

    rlStopSound(sound);
    rlDestroyWave(*(RLWave*)sound.Sound);
    rlMemFree(sound.Sound);
}

// A handle is the generation of the voice and its number, counted from 1
static RLVoice GetVoiceHandle(const Voice* voice)
{
    return (voice->Generation << 8) | (uint32_t)(voice - Voices + 1);
}

// Returns NULL if the voice has ended
static Player* FindPlayer(RLVoice handle)
{
    uint32_t number = handle & 0xff;
    if (number == 0 || number > MAX_VOICES)
        return NULL;

    Voice* voice = &Voices[number - 1];
    return GetVoiceHandle(voice) == handle && IsPlayerActive(&voice->Player) ? &voice->Player : NULL;
}

static Voice* GetFreeVoice(void)
{
    Voice* oldest = NULL;
    for (int i = 0; i < MAX_VOICES; i++)
    {
        Voice* voice = &Voices[i];
        if (!IsPlayerActive(&voice->Player))
            return voice;

        if (!voice->Player.IsLooping && (!oldest || voice->StartOrder < oldest->StartOrder))
            oldest = voice;
    }

    if (oldest)
        StopPlayer(&oldest->Player);
    return oldest;
}

RLVoice rlPlaySound(RLSound sound)
{
    return rlPlaySoundWithOptions(sound, 1, 1, 0, false);
}

RLVoice rlPlaySoundWithOptions(RLSound sound, float volume, float pitch, float pan, bool loop)
{
    if (!sound.Sound || !Device)
        return 0;

    Voice* voice = GetFreeVoice();
    if (!voice)
        return 0;

    const RLWave* wave = (const RLWave*)sound.Sound;
    voice->Wave = wave;
    voice->Cursor = 0;
    voice->Generation++;
    voice->StartOrder = VoicesStarted++;

    Player* player = &voice->Player;
    player->Source = (RLAudioSource){ voice, wave->SampleRate, wave->Channels, wave->FrameCount, ReadVoice, SeekVoice, NULL };
    player->Volume = LimitVolume(volume);
    player->Pitch = LimitPitch(pitch);
    player->Pan = LimitPan(pan);
    player->IsLooping = loop;

    return StartPlayer(player) ? GetVoiceHandle(voice) : 0;
}

void rlStopSound(RLSound sound)
{
    for (int i = 0; i < MAX_VOICES; i++)
    {
        if (Voices[i].Player.IsActive && Voices[i].Wave == sound.Sound)
            StopPlayer(&Voices[i].Player);
    }
}

bool rlIsSoundPlaying(RLSound sound)
{
    for (int i = 0; i < MAX_VOICES; i++)
    {
        if (Voices[i].Wave == sound.Sound && IsPlayerPlaying(&Voices[i].Player))
            return true;
    }

    return false;
}

void rlStopVoice(RLVoice voice)
{
    Player* player = FindPlayer(voice);
    if (player)
        StopPlayer(player);
}

void rlPauseVoice(RLVoice voice)
{
    Player* player = FindPlayer(voice);
    if (player)
        PausePlayer(player);
}

void rlResumeVoice(RLVoice voice)
{
    Player* player = FindPlayer(voice);
    if (player)
        ResumePlayer(player);
}

bool rlIsVoicePlaying(RLVoice voice)
{
    const Player* player = FindPlayer(voice);
    return player && !player->IsPaused;
}

void rlSetVoiceVolume(RLVoice voice, float volume)
{
    Player* player = FindPlayer(voice);
    if (player)
        SetPlayerVolume(player, volume);
}

void rlSetVoicePitch(RLVoice voice, float pitch)
{
    Player* player = FindPlayer(voice);
    if (player)
        SetPlayerPitch(player, pitch);
}

void rlSetVoicePan(RLVoice voice, float pan)
{
    Player* player = FindPlayer(voice);
    if (player)
        SetPlayerPan(player, pan);
}

// Music

RLMusic rlLoadMusicFromSource(const RLAudioSource* source)
{
    RLMusic result = { 0 };
    if (!source || !source->Read || !IsFormatValid(source->SampleRate, source->Channels))
        return result;

    Music* music = (Music*)rlMemAlloc(sizeof(Music));
    if (!music)
        return result;

    *music = (Music){ 0 };
    music->Player.Source = *source;
    music->Player.Volume = 1;
    music->Player.Pitch = 1;
    music->Player.IsLooping = true;

    SDL_LockSpinlock(&AllMusicLock);
    music->Next = AllMusic;
    AllMusic = music;
    SDL_UnlockSpinlock(&AllMusicLock);

    result.Music = music;
    result.Length = (float)((double)source->FrameCount / source->SampleRate);
    return result;
}

void rlDestroyMusic(RLMusic music)
{
    Music* data = (Music*)music.Music;
    if (!data)
        return;

    DestroyPlayerStream(&data->Player);
    if (data->Player.Source.Close)
        data->Player.Source.Close(data->Player.Source.UserData);

    SDL_LockSpinlock(&AllMusicLock);
    Music** link = &AllMusic;
    while (*link && *link != data)
        link = &(*link)->Next;
    if (*link)
        *link = data->Next;
    SDL_UnlockSpinlock(&AllMusicLock);

    rlMemFree(data);
}

void rlPlayMusic(RLMusic music)
{
    Music* data = (Music*)music.Music;
    if (!data || !Device)
        return;

    StopPlayer(&data->Player);

    const RLAudioSource* source = &data->Player.Source;
    if (source->Seek)
        source->Seek(source->UserData, 0);

    StartPlayer(&data->Player);
}

void rlStopMusic(RLMusic music)
{
    if (music.Music)
        StopPlayer(&((Music*)music.Music)->Player);
}

void rlPauseMusic(RLMusic music)
{
    if (music.Music)
        PausePlayer(&((Music*)music.Music)->Player);
}

void rlResumeMusic(RLMusic music)
{
    if (music.Music)
        ResumePlayer(&((Music*)music.Music)->Player);
}

bool rlIsMusicPlaying(RLMusic music)
{
    return music.Music && IsPlayerPlaying(&((Music*)music.Music)->Player);
}

void rlSetMusicLooping(RLMusic music, bool loop)
{
    if (!music.Music)
        return;

    Player* player = &((Music*)music.Music)->Player;
    SDL_LockAudioStream(player->Stream);
    player->IsLooping = loop;
    SDL_UnlockAudioStream(player->Stream);
}

void rlSetMusicVolume(RLMusic music, float volume)
{
    if (music.Music)
        SetPlayerVolume(&((Music*)music.Music)->Player, volume);
}

void rlSetMusicPitch(RLMusic music, float pitch)
{
    if (music.Music)
        SetPlayerPitch(&((Music*)music.Music)->Player, pitch);
}

void rlSetMusicPan(RLMusic music, float pan)
{
    if (music.Music)
        SetPlayerPan(&((Music*)music.Music)->Player, pan);
}

void rlSeekMusic(RLMusic music, float time)
{
    Music* data = (Music*)music.Music;
    if (!data || !IsPlayerActive(&data->Player))
        return;

    Player* player = &data->Player;
    const RLAudioSource* source = &player->Source;
    if (!source->Seek)
        return;

    // Larger times than this can not be converted
    uint64_t frame = (uint64_t)((double)LimitValue(time, 0, 1e9f) * source->SampleRate);
    if (source->FrameCount > 0)
        frame = SDL_min(frame, source->FrameCount);

    SDL_LockAudioStream(player->Stream);
    if (source->Seek(source->UserData, frame))
    {
        SDL_ClearAudioStream(player->Stream);
        player->Position = frame;
        player->HasEnded = false;
    }
    SDL_UnlockAudioStream(player->Stream);
}

float rlGetMusicTime(RLMusic music)
{
    Music* data = (Music*)music.Music;
    if (!data || !IsPlayerActive(&data->Player))
        return 0;

    Player* player = &data->Player;
    SDL_LockAudioStream(player->Stream);

    // Without what waits in the stream. Just after a loop that is still the end of the last round.
    int64_t frame = (int64_t)player->Position - SDL_GetAudioStreamQueued(player->Stream) / OUTPUT_FRAME_SIZE;
    if (frame < 0)
        frame = SDL_max(frame + (int64_t)player->Source.FrameCount, 0);

    SDL_UnlockAudioStream(player->Stream);
    return (float)((double)frame / player->Source.SampleRate);
}
