// music_player.c : Music that is read while it plays

#include "examples.h"
#include "tune.h"

#define REYLIB_IO_AUDIO_IMPLEMENTATION
#include "reylib_io_audio.h"

int main(int argc, char** argv)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - music player", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();

    // Start the program with the path of a WAV, MP3 or OGG file to hear that one
    static uint64_t position = 0;
    RLMusic music = { 0 };
    if (argc > 1)
        music = rlLoadMusic(argv[1]);
    if (!music.Music)
    {
        RLAudioSource source = { &position, TUNE_RATE, 1, TUNE_LENGTH * TUNE_RATE, ReadTune, SeekTune, NULL };
        music = rlLoadMusicFromSource(&source);
    }
    rlPlayMusic(music);
    float volume = 0.8f, pitch = 1, pan = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        if (exButton((RLRectangle2F){ 330, 180, 145, 40 }, rlIsMusicPlaying(music) ? "Pause" : "Play"))
        {
            if (rlIsMusicPlaying(music))
                rlPauseMusic(music);
            else
                rlResumeMusic(music);
        }
        if (exButton((RLRectangle2F){ 485, 180, 145, 40 }, "From the start"))
            rlPlayMusic(music);

        float time = rlGetMusicTime(music), length = fmaxf(music.Length, 0.01f);
        RLRectangle2F bar = { 180, 240, 600, 24 };
        rlDrawRectangle(bar, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ bar.X, bar.Y, bar.Width * rlClamp(time / length, 0, 1), bar.Height }, MAROON);
        if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointRectangle(rlGetMousePosition(), bar))
            rlSeekMusic(music, (rlGetMousePosition().X - bar.X) / bar.Width * length);
        exDrawTextCentered(exText("%.1f of %.1f seconds", time, music.Length), 480, 275, 20, DARKGRAY);

        rlSetMusicVolume(music, volume = exSlider((RLRectangle2F){ 330, 330, 300, 28 }, "Volume", volume, 0, 1));
        rlSetMusicPitch(music, pitch = exSlider((RLRectangle2F){ 330, 365, 300, 28 }, "Pitch", pitch, 0.5f, 2));
        rlSetMusicPan(music, pan = exSlider((RLRectangle2F){ 330, 400, 300, 28 }, "Pan", pan, -1, 1));
        rlDrawText(NULL, "Click the red bar to go to another place", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyMusic(music);
    rlShutdown();
    return 0;
}
