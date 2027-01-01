// word_alignment.c : Text on every side of a box

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - word alignment", RLWF_RESIZABLE))
        return 1;

    const char* const horizontal[] = { "left", "center", "right" };
    const char* const vertical[] = { "top", "middle", "bottom" };
    const RLRectangle2F box = { 180, 130, 600, 300 };
    int x = 1, y = 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        x = (int)rlClamp((float)x + rlIsPhysicalKeyPressed(RLPK_RIGHT) - rlIsPhysicalKeyPressed(RLPK_LEFT), 0, 2);
        y = (int)rlClamp((float)y + rlIsPhysicalKeyPressed(RLPK_DOWN) - rlIsPhysicalKeyPressed(RLPK_UP), 0, 2);

        // The room that is left is before, around or behind the text
        const char* text = (int)rlGetTime() % 2 ? "Alignment" : "Text";
        RLVector2F size = rlMeasureText(NULL, text, 60);
        RLPoint2F place = (RLPoint2F){ floorf(box.X + (box.Width - size.X) * x / 2), floorf(box.Y + (box.Height - size.Y) * y / 2) };

        rlClearBackground(RAYWHITE);
        rlDrawRectangle(box, DARKBLUE);
        rlDrawRectangle((RLRectangle2F){ place.X, place.Y, size.X, size.Y }, BLUE);
        rlDrawText(NULL, text, (RLPoint2F){ place.X, place.Y }, 60, WHITE);
        rlDrawText(NULL, exText("Arrow keys: %s, %s", horizontal[x], vertical[y]), (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
