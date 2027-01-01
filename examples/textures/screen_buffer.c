// screen_buffer.c : Fire that is calculated pixel by pixel

#include "examples.h"

#define WIDTH 320
#define HEIGHT 180

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - screen buffer", RLWF_RESIZABLE))
        return 1;

    static unsigned char heat[HEIGHT][WIDTH];
    RLColor palette[256];
    for (int i = 0; i < 256; i++)
        palette[i] = rlColorFromHSV(i * 60.0f / 255, 1 - fmaxf(i - 200.0f, 0) / 70, fminf(i / 110.0f, 1));
    RLImage image = rlNewImage(WIDTH, HEIGHT, true, BLACK);
    RLTexture texture = rlLoadTextureFromImage(image);
    float left = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        left = fminf(left + rlGetFrameTime(), 0.1f);
        for (; left > 1 / 60.0f; left -= 1 / 60.0f)
        {
            // The lowest row has hot and cold places
            for (int x = 0; x < WIDTH; x += 8)
            {
                int value = rand() % 2 ? 255 : 30;
                for (int i = 0; i < 8; i++)
                    heat[HEIGHT - 2][x + i] = heat[HEIGHT - 1][x + i] = (unsigned char)value;
            }
            // Heat goes up, spreads to the sides and cools down
            for (int y = 0; y < HEIGHT - 2; y++)
            {
                for (int x = 0; x < WIDTH; x++)
                {
                    int sum = heat[y + 1][(x + WIDTH - 1) % WIDTH] + heat[y + 1][x] + heat[y + 1][(x + 1) % WIDTH] + heat[y + 2][x];
                    int value = (sum - rand() % 6) / 4;
                    heat[y][x] = (unsigned char)(value > 0 ? value : 0);
                }
            }
        }

        RLColor* pixels = (RLColor*)image.Pixels;
        for (int i = 0; pixels && i < WIDTH * HEIGHT; i++)
            pixels[i] = palette[heat[i / WIDTH][i % WIDTH]];
        rlUpdateTexture(texture, image);

        rlClearBackground(BLACK);
        rlDrawTexture(texture, (RLRectangle2F){ 0, 0, 960, 540 }, WHITE);
        rlDrawFPS((RLPoint2F){ 860, 20 }, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(texture);
    rlDestroyImage(image);
    rlShutdown();
    return 0;
}
