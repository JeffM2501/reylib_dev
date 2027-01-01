// input_recording.c : Records the keys of every step, and plays them again

#include "examples.h"

#define MAX_STEPS 3600
#define STEP (1.0f / 60)

static RLPoint2F MovePlayer(RLPoint2F player, unsigned char keys)
{
    const float distance = 300 * STEP;
    player.X += ((keys & 1) != 0) * distance - ((keys & 2) != 0) * distance;
    player.Y += ((keys & 4) != 0) * distance - ((keys & 8) != 0) * distance;
    return rlVector2FClamp(player, (RLPoint2F){ 20, 120 }, (RLPoint2F){ 940, 520 });
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - input recording", RLWF_RESIZABLE))
        return 1;

    static unsigned char recorded[MAX_STEPS];
    int count = 0, step = 0;
    bool isPlaying = false;
    const RLPoint2F start = { 480, 300 };
    RLPoint2F player = start;
    float left = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
        {
            // The game has steps of the same length, so the same keys always have the same result
            isPlaying = !isPlaying;
            player = start;
            step = 0;
            left = 0;
            if (!isPlaying)
                count = 0;
        }

        left = fminf(left + rlGetFrameTime(), 0.25f);
        for (; left >= STEP; left -= STEP)
        {
            unsigned char keys = 0;
            if (isPlaying)
            {
                if (step < count)
                    keys = recorded[step++];
            }
            else
            {
                keys = (unsigned char)(rlIsPhysicalKeyDown(RLPK_RIGHT) | rlIsPhysicalKeyDown(RLPK_LEFT) << 1 | rlIsPhysicalKeyDown(RLPK_DOWN) << 2 | rlIsPhysicalKeyDown(RLPK_UP) << 3);
                if (count == MAX_STEPS)
                    keys = 0;
                else
                    recorded[count++] = keys;
            }
            player = MovePlayer(player, keys);
        }

        rlClearBackground(RAYWHITE);
        rlDrawRectangleRounded((RLRectangle2F){ player.X - 20, player.Y - 20, 40, 40 }, 8, isPlaying ? LIME : RED);
        rlDrawText(NULL, isPlaying ? "Playing" : "Recording: move with the arrow keys", (RLPoint2F){ 20, 20 }, 20, isPlaying ? LIME : RED);
        rlDrawText(NULL, isPlaying ? "Space records again" : "Space plays it", (RLPoint2F){ 20, 50 }, 10, GRAY);
        rlDrawRectangle((RLRectangle2F){ 20, 75, 920, 10 }, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ 20, 75, 920.0f * count / MAX_STEPS, 10 }, GRAY);
        rlDrawRectangle((RLRectangle2F){ 20, 75, 920.0f * step / MAX_STEPS, 10 }, LIME);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
