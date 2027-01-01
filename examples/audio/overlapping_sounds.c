// overlapping_sounds.c : The same sound many times at once, each a little different

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib audio - overlapping sounds", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();
    RLSound shot = exMakeBeep(440, 0.8f);
    RLVoice voices[32] = { 0 };
    float pitches[32] = { 0 };
    int next = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE) || rlIsMouseButtonPressed(RLMB_LEFT))
        {
            pitches[next] = exRandomFloat(0.5f, 2);
            voices[next] = rlPlaySoundWithOptions(shot, 0.6f, pitches[next], exRandomFloat(-1, 1), false);
            next = (next + 1) % 32;
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 32; i++)
        {
            bool isPlaying = rlIsVoicePlaying(voices[i]);
            float height = pitches[i] * 100;
            rlDrawRectangle((RLRectangle2F){ 40 + i * 27.5f, 400 - height, 22, height }, isPlaying ? ORANGE : LIGHTGRAY);
        }
        rlDrawText(NULL, "Press Space or click very fast. Every bar is one voice, and its height the pitch.", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        if (exButton((RLRectangle2F){ 40, 440, 160, 34 }, "Stop all"))
            rlStopSound(shot);

        rlEndFrame();
    }

    rlDestroySound(shot);
    rlShutdown();
    return 0;
}
