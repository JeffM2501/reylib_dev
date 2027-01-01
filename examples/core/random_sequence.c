// random_sequence.c : Mixes numbers, so that each appears once

#include "examples.h"

#define MAX_BARS 60

static void Shuffle(int* values, int count)
{
    for (int i = count - 1; i > 0; i--)
    {
        int other = exRandom(0, i), value = values[i];
        values[i] = values[other];
        values[other] = value;
    }
}

static void Fill(int* values, int count)
{
    for (int i = 0; i < count; i++)
        values[i] = i;
    Shuffle(values, count);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - random sequence", RLWF_RESIZABLE))
        return 1;

    int values[MAX_BARS], count = 20;
    Fill(values, count);

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE) || rlIsMouseButtonPressed(RLMB_LEFT))
            Shuffle(values, count);

        int wanted = (int)rlClamp((float)count + (rlIsPhysicalKeyPressed(RLPK_UP) - rlIsPhysicalKeyPressed(RLPK_DOWN)) * 5, 5, MAX_BARS);
        if (wanted != count)
        {
            count = wanted;
            Fill(values, count);
        }

        rlClearBackground(RAYWHITE);
        float width = 920.0f / count;
        for (int i = 0; i < count; i++)
        {
            float height = 380.0f * (values[i] + 1) / count;
            rlDrawRectangle((RLRectangle2F){ 20 + i * width, 520 - height, width - 2, height }, rlColorFromHSV(300.0f * values[i] / count, 0.6f, 0.85f));
        }
        rlDrawText(NULL, "Space or a click mixes them", (RLPoint2F){ 20, 20 }, 20, DARKGRAY);
        rlDrawText(NULL, exText("Up and down change how many there are: %d", count), (RLPoint2F){ 20, 50 }, 20, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
