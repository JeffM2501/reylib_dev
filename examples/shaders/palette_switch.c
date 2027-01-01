// palette_switch.c : The same picture with other colors

#include "examples.h"
#include "palette.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - palette switch", RLWF_RESIZABLE))
        return 1;

    const RLColor palettes[3][8] =
    {
        { { 20, 24, 46, 255 }, { 60, 40, 90, 255 }, { 120, 50, 110, 255 }, { 190, 70, 90, 255 }, { 230, 110, 70, 255 }, { 245, 160, 70, 255 }, { 250, 205, 110, 255 }, { 255, 245, 200, 255 } },
        { { 8, 24, 32, 255 }, { 20, 45, 45, 255 }, { 52, 84, 74, 255 }, { 52, 104, 86, 255 }, { 100, 150, 100, 255 }, { 136, 192, 112, 255 }, { 190, 220, 160, 255 }, { 224, 248, 208, 255 } },
        { { 10, 10, 30, 255 }, { 0, 50, 110, 255 }, { 0, 90, 160, 255 }, { 0, 130, 200, 255 }, { 60, 170, 220, 255 }, { 120, 200, 240, 255 }, { 190, 230, 250, 255 }, { 255, 255, 255, 255 } }
    };
    RLShader shader = rlLoadShaderFromData(&PaletteShader);
    RLImage image = exMakePicture(960, 540);
    rlConvertImage(&image, RLPF_GRAY8);
    RLTexture picture = exMakeTexture(image);
    int shown = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE) || rlIsMouseButtonPressed(RLMB_LEFT))
            shown = (shown + 1) % 3;
        RLVector4F colors[8];
        for (int i = 0; i < 8; i++)
            colors[i] = CLITERAL(RLVector4F){ palettes[shown][i].R / 255.0f, palettes[shown][i].G / 255.0f, palettes[shown][i].B / 255.0f, 1 };
        rlSetShaderValues(shader, "Colors", colors, 8);

        rlClearBackground(BLACK);
        rlBeginShader(shader);
        rlDrawTextureAtPosition(picture, (RLPoint2F){ 0, 0 }, WHITE);
        rlEndShader();
        for (int i = 0; i < 8; i++)
            rlDrawRectangle((RLRectangle2F){ 20 + i * 34.0f, 480, 34, 34 }, palettes[shown][i]);
        rlDrawText(NULL, "Space changes the colors", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(picture);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
