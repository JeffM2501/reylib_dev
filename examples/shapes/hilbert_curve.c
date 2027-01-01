// hilbert_curve.c : One line that goes through every square

#include "examples.h"

// From the distance along the curve to the square. Size is the number of squares along a side, a power of 2.
static RLPoint2F GetSquare(int size, int distance)
{
    int x = 0, y = 0;
    for (int s = 1; s < size; s *= 2)
    {
        int right = 1 & (distance / 2), up = 1 & (distance ^ right);
        if (up == 0)
        {
            if (right == 1)
            {
                x = s - 1 - x;
                y = s - 1 - y;
            }
            int swap = x;
            x = y;
            y = swap;
        }
        x += s * right;
        y += s * up;
        distance /= 4;
    }
    return (RLPoint2F){ (float)x, (float)y };
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - hilbert curve", RLWF_RESIZABLE))
        return 1;

    float order = 5, drawn = 0;
    int before = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        int size = 1 << (int)order, count = size * size;
        if (size != before)
            drawn = 0;
        before = size;
        drawn = fminf(drawn + count / 4.0f * rlGetFrameTime(), (float)count);

        rlClearBackground((RLColor){ 20, 20, 30, 255 });
        float step = 500.0f / size;
        for (int i = 1; i < (int)drawn; i++)
        {
            RLPoint2F from = rlVector2FScale(GetSquare(size, i - 1), step), to = rlVector2FScale(GetSquare(size, i), step);
            RLPoint2F corner = (RLPoint2F){ 430 + step / 2, 20 + step / 2 };
            rlDrawLine(rlVector2FAdd(corner, from), rlVector2FAdd(corner, to), fmaxf(step * 0.25f, 1), rlColorFromHSV(i * 300.0f / count, 0.6f, 1));
        }
        order = exSlider((RLRectangle2F){ 20, 20, 240, 26 }, "Order", order, 1, 7.9f);
        rlDrawText(NULL, exText("%d x %d squares", size, size), (RLPoint2F){ 20, 60 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
