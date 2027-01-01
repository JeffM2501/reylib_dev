// clock_of_clocks.c : 144 small clocks that show the time together

#include "examples.h"
#include <time.h>

// Where the two hands of a clock point, for the corners and lines that digits are made of
static RLVector2F GetHands(char part)
{
    switch (part)
    {
        case 'r': return (RLVector2F){ 0, 90 };         // The corner goes right and down
        case 'l': return (RLVector2F){ 180, 90 };
        case 'L': return (RLVector2F){ 0, 270 };
        case 'J': return (RLVector2F){ 180, 270 };
        case '-': return (RLVector2F){ 0, 180 };
        case '|': return (RLVector2F){ 90, 270 };
        default: return (RLVector2F){ 135, 135 };       // Nothing
    }
}

// 4 x 6 clocks for each digit
static const char* const Digits[10] =
{
    "r--l|rl||||||||||LJ|L--J", "r-l Ll|  ||  || rJLlL--J", "r--lL-l|r-J||r-J|L-lL--J", "r--lL-l|r-J|L-l|r-J|L--J", "rlrl|||||LJ|L-l|  ||  LJ",
    "r--l|r-J|L-lL-l|r-J|L--J", "r--l|r-J|L-l|rl||LJ|L--J", "r--lL-l|  ||  ||  ||  LJ", "r--l|rl||LJ||rl||LJ|L--J", "r--l|rl||LJ|L-l|r-J|L--J"
};

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - clock of clocks", RLWF_RESIZABLE))
        return 1;

    static RLVector2F hands[6][24];

    while (!rlWantExit())
    {
        rlBeginFrame();

        time_t now = time(NULL);
        struct tm parts = *localtime(&now);
        const int digits[6] = { parts.tm_hour / 10, parts.tm_hour % 10, parts.tm_min / 10, parts.tm_min % 10, parts.tm_sec / 10 % 6, parts.tm_sec % 10 };
        float amount = 1 - powf(0.005f, rlGetFrameTime());

        rlClearBackground((RLColor){ 30, 32, 40, 255 });
        for (int i = 0; i < 6; i++)
        {
            for (int j = 0; j < 24; j++)
            {
                RLVector2F wanted = GetHands(Digits[digits[i]][j]);
                hands[i][j] = rlVector2FLerp(hands[i][j], wanted, amount);

                RLPoint2F center = (RLPoint2F){ 36 + i * 148.0f + i / 2 * 14.0f + j % 4 * 35.0f, 170 + j / 4 * 35.0f };
                rlDrawCircle(center, 16, (RLColor){ 45, 48, 58, 255 });
                rlDrawLine(center, rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ 16, 0 }, hands[i][j].X * RL_DEG2RAD)), 4, RAYWHITE);
                rlDrawLine(center, rlVector2FAdd(center, rlVector2FRotate((RLPoint2F){ 16, 0 }, hands[i][j].Y * RL_DEG2RAD)), 4, RAYWHITE);
                rlDrawCircle(center, 2, RAYWHITE);
            }
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
