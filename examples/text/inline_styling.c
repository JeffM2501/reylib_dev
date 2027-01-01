// inline_styling.c : Colors inside of a text

#include "examples.h"

// {RRGGBB} changes the color, and {} goes back to the first one
static void DrawStyledText(const char* text, RLPoint2F position, float size, RLColor color)
{
    RLPoint2F start = position;
    RLColor current = color;
    while (*text)
    {
        if (*text == '{')
        {
            unsigned int value = 0;
            current = sscanf(text, "{%6x}", &value) == 1 ? rlColorFromInt(value << 8 | 0xff) : color;
            text += strcspn(text, "}");
            text += *text == '}';
            continue;
        }
        if (*text == '\n')
        {
            position = (RLPoint2F){ start.X, position.Y + size * 1.4f };
            text++;
            continue;
        }

        // Everything up to the next change is drawn at once
        const char* part = exText("%.*s", (int)strcspn(text, "{\n"), text);
        rlDrawText(NULL, part, position, size, current);
        const RLFont* font = rlGetDefaultFont();
        position.X += rlMeasureText(NULL, part, size).X + font->LetterSpacing * size / font->Size;
        text += strcspn(text, "{\n");
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - inline styling", RLWF_RESIZABLE))
        return 1;

    while (!rlWantExit())
    {
        rlBeginFrame();

        rlClearBackground(RAYWHITE);
        DrawStyledText("You found a {e62937}ruby{} and {c89600}12 coins{}.\n\n{0079f1}Blue{}, {009e2f}green{} and {873cbe}violet{} in one line.\n\nThe {ff6dc2}next {ffa100}color {00b0c0}comes {787878}soon{}.",
            (RLPoint2F){ 100, 150 }, 30, BLACK);
        rlDrawText(NULL, "The text itself says which color comes next", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
