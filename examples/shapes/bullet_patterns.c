// bullet_patterns.c : Bullets in turning rows, thousands of them

#include "examples.h"

#define MAX_BULLETS 50000

typedef struct Bullet
{
    RLPoint2F Position;
    RLVector2F Speed;
    RLColor Color;
}Bullet;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - bullet patterns", RLWF_RESIZABLE))
        return 1;

    static Bullet bullets[MAX_BULLETS];
    int count = 0;
    float rows = 6, turn = 11, angle = 0, wait = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // One shot of all rows, 50 times in a second
        wait += fminf(rlGetFrameTime(), 0.1f);
        for (; wait > 0.02f; wait -= 0.02f)
        {
            angle += turn * RL_DEG2RAD;
            for (int i = 0; i < (int)rows && count < MAX_BULLETS; i++)
            {
                RLVector2F way = rlVector2FRotate((RLPoint2F){ 1, 0 }, angle + i * 2 * RL_PI / (int)rows);
                Bullet bullet = { rlVector2FAdd((RLPoint2F){ 480, 270 }, rlVector2FScale(way, 20)), rlVector2FScale(way, 160), i % 2 ? RED : BLUE };
                bullets[count++] = bullet;
            }
        }

        // The last one takes the place of one that is gone
        for (int i = 0; i < count; i++)
        {
            bullets[i].Position = rlVector2FAdd(bullets[i].Position, rlVector2FScale(bullets[i].Speed, rlGetFrameTime()));
            if (!rlCheckCollisionPointRectangle(bullets[i].Position, (RLRectangle2F){ -10, -10, rlGetWindowSize().X + 20, rlGetWindowSize().Y + 20 }))
                bullets[i--] = bullets[--count];
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < count; i++)
        {
            rlDrawCircle(bullets[i].Position, 6, bullets[i].Color);
            rlDrawCircle(bullets[i].Position, 3, WHITE);
        }
        rlDrawPolygon((RLPoint2F){ 480, 270 }, 8, 18, angle * RL_RAD2DEG, DARKGRAY);

        rows = exSlider((RLRectangle2F){ 20, 50, 200, 24 }, "Rows", rows, 1, 30);
        turn = exSlider((RLRectangle2F){ 20, 80, 200, 24 }, "Turn", turn, 0, 60);
        rlDrawText(NULL, exText("%d bullets", count), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawFPS((RLPoint2F){ 860, 20 }, LIME);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
