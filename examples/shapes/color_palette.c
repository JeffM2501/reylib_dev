// color_palette.c : All colors that have a name

#include "examples.h"

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - color palette", RLWF_RESIZABLE))
        return 1;

    const struct { const char* Name; RLColor Color; } colors[] =
    {
        { "DARKGRAY", DARKGRAY }, { "MAROON", MAROON }, { "ORANGE", ORANGE }, { "DARKGREEN", DARKGREEN }, { "DARKBLUE", DARKBLUE }, { "DARKPURPLE", DARKPURPLE }, { "DARKBROWN", DARKBROWN },
        { "GRAY", GRAY }, { "RED", RED }, { "GOLD", GOLD }, { "LIME", LIME }, { "BLUE", BLUE }, { "VIOLET", VIOLET }, { "BROWN", BROWN },
        { "LIGHTGRAY", LIGHTGRAY }, { "PINK", PINK }, { "YELLOW", YELLOW }, { "GREEN", GREEN }, { "SKYBLUE", SKYBLUE }, { "PURPLE", PURPLE }, { "BEIGE", BEIGE }
    };

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        rlDrawText(NULL, "Point at a color for its values, click to copy its name", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        for (int i = 0; i < 21; i++)
        {
            RLRectangle2F place = { 30 + i % 7 * 130.0f, 80 + i / 7 * 145.0f, 120, 120 };
            RLColor color = colors[i].Color;
            bool isHovered = rlCheckCollisionPointRectangle(rlGetMousePosition(), place);
            rlDrawRectangleRounded(place, 8, color);
            rlDrawText(NULL, colors[i].Name, (RLPoint2F){ place.X + 4, place.Y + 125 }, 10, DARKGRAY);
            if (isHovered)
            {
                rlDrawRectangleRoundedOutline(place, 8, 4, BLACK);
                rlDrawText(NULL, exText("%d\n%d\n%d", color.R, color.G, color.B), (RLPoint2F){ place.X + 12, place.Y + 12 }, 20, WHITE);
                if (rlIsMouseButtonPressed(RLMB_LEFT))
                    rlSetClipboardText(colors[i].Name);
            }
        }

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
