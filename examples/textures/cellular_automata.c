// cellular_automata.c : Each row of pixels is made from the one above it

#include "examples.h"

#define WIDTH 481
#define HEIGHT 240

static void Generate(RLImage image, int rule)
{
    for (uint32_t x = 0; x < WIDTH; x++)
        rlSetImagePixel(image, x, 0, x == WIDTH / 2 ? BLACK : RAYWHITE);
    for (uint32_t y = 1; y < HEIGHT; y++)
    {
        for (uint32_t x = 0; x < WIDTH; x++)
        {
            // Three neighbors are a number from 0 to 7, and that bit of the rule is the result
            int neighbors = 0;
            for (uint32_t i = 0; i < 3; i++)
                neighbors = neighbors * 2 + (rlGetImagePixel(image, (x + i + WIDTH - 1) % WIDTH, y - 1).R == 0);
            rlSetImagePixel(image, x, y, rule >> neighbors & 1 ? BLACK : RAYWHITE);
        }
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - cellular automata", RLWF_RESIZABLE))
        return 1;

    RLImage image = rlNewImage(WIDTH, HEIGHT, false, RAYWHITE);
    int rule = 30;
    Generate(image, rule);
    RLTexture texture = rlLoadTextureFromImage(image);
    texture.Filter = RLTF_NEAREST;

    while (!rlWantExit())
    {
        rlBeginFrame();

        int wanted = (rule + rlIsPhysicalKeyPressed(RLPK_RIGHT) + 255 * rlIsPhysicalKeyPressed(RLPK_LEFT)) % 256;

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < 8; i++)
        {
            // Click the lower boxes to change the rule
            RLRectangle2F box = { 430 + (7 - i) * 62.0f, 38, 14, 14 };
            for (int j = 0; j < 3; j++)
            {
                RLRectangle2F upper = { box.X - 14 + j * 14, 22, 14, 14 };
                rlDrawRectangle(upper, i >> (2 - j) & 1 ? BLACK : WHITE);
                rlDrawRectangleOutline(upper, 1, GRAY);
            }
            rlDrawRectangle(box, rule >> i & 1 ? BLACK : WHITE);
            rlDrawRectangleOutline(box, 1, RED);
            if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointRectangle(rlGetMousePosition(), box))
                wanted ^= 1 << i;
        }
        if (wanted != rule)
        {
            rule = wanted;
            Generate(image, rule);
            rlUpdateTexture(texture, image);
        }

        rlDrawTexture(texture, (RLRectangle2F){ 0, 60, 962, 480 }, WHITE);
        rlDrawText(NULL, exText("Rule %d: left and right", rule), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlDestroyImage(image);
    rlShutdown();
    return 0;
}
