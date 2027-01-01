// random_values.c : A random number every two seconds

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - random values", RLWF_RESIZABLE))
        return 1;

    int value = exRandom(-8, 5);
    float time = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        time += rlGetFrameTime();
        if (time > 2)
        {
            value = exRandom(-8, 5);
            time -= 2;
        }

        rlClearBackground(RAYWHITE);
        exDrawTextCentered("A new number from -8 to 5 every two seconds:", 480, 180, 20, MAROON);
        exDrawTextCentered(exText("%d", value), 480, 230, 80, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ 380, 340, 100 * time, 6 }, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
