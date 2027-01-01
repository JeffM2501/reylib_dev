// image_processing.c : What can be done to an image

#include "examples.h"

static const char* const Names[] = { "Original", "Gray", "Tint", "Invert", "Contrast", "Brighter", "Blur", "Few colors", "Flip sideways", "Flip upside down", "Turn right" };
#define COUNT ((int)(sizeof(Names) / sizeof(Names[0])))

static void Process(RLImage* image, int kind)
{
    switch (kind)
    {
        case 1: rlConvertImage(image, RLPF_GRAY8); break;
        case 2: rlTintImage(*image, GREEN); break;
        case 3: rlInvertImage(*image); break;
        case 4: rlContrastImage(*image, 0.5f); break;
        case 5: rlBrightenImage(*image, 0.4f); break;
        case 6: rlBlurImage(*image, 8); break;
        case 7: rlDitherImage(*image, 1, 1, 1, 8); break;
        case 8: rlFlipImageHorizontal(*image); break;
        case 9: rlFlipImageVertical(*image); break;
        case 10: rlRotateImageRight(image); break;
        default: break;
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - image processing", RLWF_RESIZABLE))
        return 1;

    const RLImage original = exMakePicture(540, 420);
    RLTexture texture = rlLoadTextureFromImage(original);
    int selected = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        int wanted = selected + rlIsPhysicalKeyPressed(RLPK_DOWN) - rlIsPhysicalKeyPressed(RLPK_UP);
        wanted = (wanted + COUNT) % COUNT;
        for (int i = 0; i < COUNT; i++)
        {
            RLRectangle2F button = { 40, 60 + i * 40.0f, 200, 32 };
            if (exButton(button, Names[i]))
                wanted = i;
            if (i == selected)
                rlDrawRectangleRoundedOutline(button, 5, 3, BLUE);
        }

        if (wanted != selected)
        {
            selected = wanted;
            RLImage changed = rlCopyImage(original);
            Process(&changed, selected);
            rlDestroyTexture(texture);
            texture = exMakeTexture(changed);
        }

        rlDrawTextureAtPosition(texture, (RLPoint2F){ 620 - texture.Bounds.Width / 2, 285 - texture.Bounds.Height / 2 }, WHITE);
        rlDrawText(NULL, "Image processing", (RLPoint2F){ 40, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlDestroyImage(original);
    rlShutdown();
    return 0;
}
