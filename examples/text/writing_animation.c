// writing_animation.c : Text that appears letter by letter

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - writing animation", RLWF_RESIZABLE))
        return 1;

    const char* message = "This is a message from far away.\n\nIt appears one letter after another.\n\nAre you still there?";
    float shown = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        shown += (rlIsPhysicalKeyDown(RLPK_SPACE) ? 120 : 20) * rlGetFrameTime();
        if (rlIsPhysicalKeyPressed(RLPK_RETURN))
            shown = 0;

        // Characters can have several bytes, so this does not count bytes
        const char* end = message;
        for (int i = 0; i < (int)shown && *end; i++)
            rlGetNextCodepoint(&end);

        rlClearBackground(BLACK);
        rlDrawText(NULL, exText("%.*s", (int)(end - message), message), (RLPoint2F){ 200, 160 }, 20, GREEN);
        rlDrawText(NULL, "Space: faster, Enter: start again", (RLPoint2F){ 200, 480 }, 10, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
