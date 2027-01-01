// text_in_rectangle.c : Breaks lines so that text fits into a box

#include "examples.h"

// Fills result with the text and the line breaks it needs for the width
static void WrapText(const char* text, float size, float width, char* result, size_t resultSize)
{
    size_t length = 0, lineStart = 0;
    while (*text && length + 2 < resultSize)
    {
        // One word with the space in front of it
        size_t word = strcspn(text + 1, " \n") + 1;
        if (word > resultSize - length - 2)
            word = resultSize - length - 2;
        memcpy(result + length, text, word);
        result[length + word] = 0;
        if (*text == '\n')
            lineStart = length + 1;
        else if (*text == ' ' && length > lineStart && rlMeasureText(NULL, result + lineStart, size).X > width)
        {
            result[length] = '\n';
            lineStart = length + 1;
        }
        length += word;
        text += word;
    }
    result[length] = 0;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - text in rectangle", RLWF_RESIZABLE))
        return 1;

    const char* text = "Text that is longer than the box begins a new line before the word that does not fit. Move the lower right corner with the mouse, and all lines find their place again.\nLine breaks that were there before are kept.";
    RLRectangle2F box = (RLRectangle2F){ 60, 70, 500, 300 };
    bool isPulling = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F corner = (RLPoint2F){ box.X + box.Width, box.Y + box.Height };
        if (rlIsMouseButtonPressed(RLMB_LEFT) && rlCheckCollisionPointCircle(rlGetMousePosition(), corner, 20))
            isPulling = true;
        if (!rlIsMouseButtonDown(RLMB_LEFT))
            isPulling = false;
        if (isPulling)
        {
            box.Width = rlClamp(rlGetMousePosition().X - box.X, 160, 860);
            box.Height = rlClamp(rlGetMousePosition().Y - box.Y, 40, 440);
        }

        char wrapped[1024];
        WrapText(text, 20, box.Width - 20, wrapped, sizeof(wrapped));
        bool isTooHigh = rlMeasureText(NULL, wrapped, 20).Y > box.Height - 20;

        rlClearBackground(RAYWHITE);
        rlDrawRectangle(box, rlColorAlpha(SKYBLUE, 0.3f));
        rlDrawRectangleOutline(box, 2, isTooHigh ? RED : BLUE);
        rlBeginScissor(box);
        rlDrawText(NULL, wrapped, (RLPoint2F){ box.X + 10, box.Y + 10 }, 20, DARKGRAY);
        rlEndScissor();
        rlDrawCircle(corner, 10, isPulling ? RED : BLUE);
        rlDrawText(NULL, "Pull the corner", (RLPoint2F){ 60, 25 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
