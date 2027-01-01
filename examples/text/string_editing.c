// string_editing.c : Words that can be moved around

#include "examples.h"

#define MAX_WORDS 32

typedef struct Word
{
    char Text[32];
    RLRectangle2F Place;
    RLColor Color;
}Word;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib text - string editing", RLWF_RESIZABLE))
        return 1;

    const char* text = "Drag these words with the mouse to write something new";
    Word words[MAX_WORDS];
    int count = 0, held = -1;
    RLPoint2F next = (RLPoint2F){ 40, 100 };
    while (*text && count < MAX_WORDS)
    {
        size_t length = strcspn(text, " ");
        Word* word = &words[count];
        snprintf(word->Text, sizeof(word->Text), "%.*s", (int)length, text);
        float width = rlMeasureText(NULL, word->Text, 30).X + 24;
        if (next.X + width > 920)
            next = (RLPoint2F){ 40, next.Y + 60 };
        word->Place = (RLRectangle2F){ next.X, next.Y, width, 46 };
        word->Color = rlColorFromHSV(count * 36.0f, 0.4f, 0.95f);
        next.X += width + 10;
        count++;
        text += length + (text[length] == ' ');
    }

    while (!rlWantExit())
    {
        rlBeginFrame();

        RLPoint2F mouse = rlGetMousePosition();
        if (rlIsMouseButtonPressed(RLMB_LEFT))
            for (int i = 0; i < count; i++)
                if (rlCheckCollisionPointRectangle(mouse, words[i].Place))
                    held = i;
        if (held >= 0 && rlIsMouseButtonDown(RLMB_LEFT))
        {
            words[held].Place.X += rlGetMouseDelta().X;
            words[held].Place.Y += rlGetMouseDelta().Y;
        }
        else
            held = -1;

        // The right button turns a word around, U changes its letters
        for (int i = 0; i < count; i++)
        {
            if (!rlCheckCollisionPointRectangle(mouse, words[i].Place))
                continue;
            char* letters = words[i].Text;
            size_t length = strlen(letters);
            for (size_t j = 0; rlIsMouseButtonPressed(RLMB_RIGHT) && j < length / 2; j++)
            {
                char swap = letters[j];
                letters[j] = letters[length - 1 - j];
                letters[length - 1 - j] = swap;
            }
            for (size_t j = 0; rlIsPhysicalKeyPressed(RLPK_U) && j < length; j++)
                letters[j] = (char)(letters[j] >= 'a' && letters[j] <= 'z' ? letters[j] - 32 : letters[j] >= 'A' && letters[j] <= 'Z' ? letters[j] + 32 : letters[j]);
        }

        rlClearBackground(RAYWHITE);
        for (int i = 0; i < count; i++)
        {
            rlDrawRectangleRounded(words[i].Place, 8, words[i].Color);
            rlDrawRectangleRoundedOutline(words[i].Place, 8, 2, i == held ? RED : GRAY);
            rlDrawText(NULL, words[i].Text, (RLPoint2F){ words[i].Place.X + 12, words[i].Place.Y + 8 }, 30, BLACK);
        }
        rlDrawText(NULL, "Left button: move, right button: turn around, U: capitals", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
