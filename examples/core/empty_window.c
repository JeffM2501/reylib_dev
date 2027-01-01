// empty_window.c : The smallest program with a window

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - empty window", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        exDrawTextCentered("Your first window!", 480, 260, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
