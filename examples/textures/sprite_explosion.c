// sprite_explosion.c : An explosion in 25 pictures, where the mouse clicks

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - sprite explosion", RLWF_RESIZABLE))
        return 1;

    rlInitAudio();

    // Noise that fades out
    RLWave wave = rlNewWave(36000, 48000, 1);
    float last = 0;
    for (uint32_t i = 0; wave.Samples && i < wave.FrameCount; i++)
    {
        float fade = 1 - (float)i / wave.FrameCount;
        last += (exRandomFloat(-1, 1) - last) * 0.12f;
        wave.Samples[i] = last * fade * fade;
    }
    RLSound boom = rlLoadSoundFromWave(wave);
    rlDestroyWave(wave);

    // 5 x 5 pictures
    RLImage image = rlNewImage(640, 640, true, BLANK);
    rlBeginImage(image);
    for (int i = 0; i < 25; i++)
    {
        float age = i / 24.0f;
        RLPoint2F center = (RLPoint2F){ i % 5 * 128.0f + 64, i / 5 * 128.0f + 64 };
        rlBeginScissor((RLRectangle2F){ center.X - 64, center.Y - 64, 128, 128 });
        srand(7);
        for (int j = 0; j < 40; j++)
        {
            RLVector2F way = rlVector2FRotate((RLPoint2F){ exRandomFloat(5, 46) * sqrtf(age), 0 }, exRandomFloat(0, 2 * RL_PI));
            RLColor color = rlColorLerp(rlColorLerp(WHITE, GOLD, fminf(age * 4, 1)), rlColorLerp(RED, DARKGRAY, age), age);
            rlDrawCircle(rlVector2FAdd(center, way), exRandomFloat(6, 18) * (0.4f + sinf(age * RL_PI)), rlColorAlpha(color, 0.6f * (1 - age)));
        }
    }
    rlEndScissor();
    rlEndImage();
    RLTexture sheet = exMakeTexture(image);
    RLPoint2F place = (RLPoint2F){ 480, 270 };
    float frame = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsMouseButtonPressed(RLMB_LEFT))
        {
            place = rlGetMousePosition();
            frame = 0;
            rlPlaySoundWithOptions(boom, 1, exRandomFloat(0.8f, 1.2f), 0, false);
        }

        rlClearBackground((RLColor){ 30, 30, 45, 255 });
        if (frame < 25)
            rlDrawTextureRect(sheet, (RLRectangle2F){ (int)frame % 5 * 128.0f, (int)frame / 5 * 128.0f, 128, 128 }, (RLRectangle2F){ place.X - 128, place.Y - 128, 256, 256 }, WHITE);
        frame += 30 * rlGetFrameTime();
        rlDrawText(NULL, "Click anywhere", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(sheet);
    rlDestroySound(boom);
    rlShutdown();
    return 0;
}
