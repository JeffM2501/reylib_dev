// tesseract.c : A cube with four dimensions

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - tesseract", RLWF_RESIZABLE))
        return 1;

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 3, 2.5f, 4 };

    while (!rlWantExit())
    {
        rlBeginFrame();

        // Each bit of the number says on which side the corner is, in one of the dimensions
        float angle = (float)rlGetTime() * 0.7f;
        RLPoint3F corners[16];
        for (int i = 0; i < 16; i++)
        {
            float x = i & 1 ? 1.0f : -1.0f, y = i & 2 ? 1.0f : -1.0f, z = i & 4 ? 1.0f : -1.0f, w = i & 8 ? 1.0f : -1.0f;
            float turnedX = x * cosf(angle) - w * sinf(angle), turnedW = x * sinf(angle) + w * cosf(angle);
            // As in 3d, what is further away in the fourth dimension looks smaller
            float scale = 2.2f / (3.5f - turnedW);
            corners[i] = (RLPoint3F){ turnedX * scale, y * scale, z * scale };
        }

        rlClearBackground(RAYWHITE);
        rlBeginCamera3D(&camera);
        for (int i = 0; i < 16; i++)
        {
            rlDrawSphere(corners[i], 0.07f, i & 8 ? RED : BLUE);
            for (int bit = 0; bit < 4; bit++)
                if (!(i >> bit & 1))
                    rlDrawLine3D(corners[i], corners[i | 1 << bit], 3, bit == 3 ? ORANGE : DARKGRAY);
        }
        rlEndCamera3D();
        rlDrawText(NULL, "It turns through the fourth dimension", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
