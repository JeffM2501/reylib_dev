// fog_of_war.c : A map that is only visible where the player has been

#include "examples.h"

#define WIDTH 24
#define HEIGHT 14
#define TILE 40

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - fog of war", RLWF_NONE))
        return 1;

    bool wasSeen[HEIGHT][WIDTH] = { 0 };
    int ground[HEIGHT][WIDTH];
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            ground[y][x] = exRandom(0, 3);
    RLPoint2F player = (RLPoint2F){ 200, 200 };

    // One pixel for each tile. Drawn larger it becomes smooth on its own.
    RLImage fog = rlNewImage(WIDTH, HEIGHT, true, BLACK);
    RLTexture fogTexture = rlLoadTextureFromImage(fog);

    while (!rlWantExit())
    {
        rlBeginFrame();

        float distance = 200 * rlGetFrameTime();
        player.X += (rlIsPhysicalKeyDown(RLPK_RIGHT) - rlIsPhysicalKeyDown(RLPK_LEFT)) * distance;
        player.Y += (rlIsPhysicalKeyDown(RLPK_DOWN) - rlIsPhysicalKeyDown(RLPK_UP)) * distance;
        player = rlVector2FClamp(player, (RLPoint2F){ 15, 15 }, (RLPoint2F){ 945, 525 });

        for (uint32_t y = 0; y < HEIGHT; y++)
        {
            for (uint32_t x = 0; x < WIDTH; x++)
            {
                float away = rlVector2FDistance(player, (RLPoint2F){ x * TILE + TILE / 2.0f, y * TILE + TILE / 2.0f }) / TILE;
                wasSeen[y][x] = wasSeen[y][x] || away < 3;
                rlSetImagePixel(fog, x, y, rlColorAlpha(BLACK, away < 3 ? 0.0f : wasSeen[y][x] ? 0.6f : 1.0f));
            }
        }
        rlUpdateTexture(fogTexture, fog);

        rlClearBackground(BLACK);
        for (int y = 0; y < HEIGHT; y++)
        {
            for (int x = 0; x < WIDTH; x++)
            {
                RLRectangle2F tile = { x * (float)TILE, y * (float)TILE, TILE, TILE };
                rlDrawRectangle(tile, ground[y][x] == 0 ? BLUE : rlColorBrightness(LIME, ground[y][x] * 0.08f));
                if (ground[y][x] == 3)
                    rlDrawCircle((RLPoint2F){ tile.X + 20, tile.Y + 20 }, 10, DARKGREEN);
            }
        }
        rlDrawRectangleRounded((RLRectangle2F){ player.X - 15, player.Y - 15, 30, 30 }, 6, RED);
        rlDrawTexture(fogTexture, (RLRectangle2F){ 0, 0, WIDTH * TILE, HEIGHT * TILE }, WHITE);
        rlDrawText(NULL, "Explore with the arrow keys", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(fogTexture);
    rlDestroyImage(fog);
    rlShutdown();
    return 0;
}
