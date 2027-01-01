// input_box.c : A text field with a cursor

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - input box", RLWF_RESIZABLE))
        return 1;

    char name[32] = "";
    const RLRectangle2F box = { 280, 220, 400, 50 };
    float blink = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        bool isHovered = rlCheckCollisionPointRectangle(rlGetMousePosition(), box);
        rlSetMouseCursor(isHovered ? RLMC_TEXT : RLMC_DEFAULT);

        // A click into the box starts typing, one next to it ends it
        if (rlIsMouseButtonPressed(RLMB_LEFT))
        {
            if (isHovered)
                rlStartTextInput();
            else
                rlStopTextInput();
        }
        if (rlIsTextInputActive())
        {
            blink += rlGetFrameTime();
            if (rlEditText(name, sizeof(name)))
                blink = 0;
            rlSetTextInputArea(box, rlMeasureText(NULL, name, 20).X + 12);
        }

        rlClearBackground(RAYWHITE);
        exDrawTextCentered("Click the box and type your name", 480, 160, 20, DARKGRAY);
        rlDrawRectangle(box, WHITE);
        rlDrawRectangleOutline(box, 2, rlIsTextInputActive() ? RED : GRAY);
        rlDrawText(NULL, name, (RLPoint2F){ box.X + 12, box.Y + 15 }, 20, MAROON);
        if (rlIsTextInputActive() && fmodf(blink, 1) < 0.5f)
            rlDrawRectangle((RLRectangle2F){ box.X + 14 + rlMeasureText(NULL, name, 20).X, box.Y + 12, 2, 26 }, MAROON);
        exDrawTextCentered(exText("%d of %d bytes", (int)strlen(name), (int)sizeof(name) - 1), 480, 290, 20, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
