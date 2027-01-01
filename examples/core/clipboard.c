// clipboard.c : Copies and pastes text

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - clipboard", RLWF_RESIZABLE))
        return 1;

    char text[128] = "Hello clipboard";
    char pasted[128] = "";
    rlStartTextInput();

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlEditText(text, sizeof(text));

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Type something:", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawRectangle((RLRectangle2F){ 20, 50, 920, 40 }, WHITE);
        rlDrawRectangleOutline((RLRectangle2F){ 20, 50, 920, 40 }, 2, GRAY);
        rlDrawText(NULL, text, (RLPoint2F){ 30, 60 }, 20, BLACK);

        if (exButton((RLRectangle2F){ 20, 110, 140, 30 }, "Copy to clipboard"))
            rlSetClipboardText(text);
        if (exButton((RLRectangle2F){ 180, 110, 140, 30 }, "Show clipboard"))
            snprintf(pasted, sizeof(pasted), "%s", rlGetClipboardText());

        rlDrawText(NULL, "The clipboard has:", (RLPoint2F){ 20, 180 }, 20, DARKGRAY);
        rlDrawText(NULL, pasted, (RLPoint2F){ 30, 215 }, 20, MAROON);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
