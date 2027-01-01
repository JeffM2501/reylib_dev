// double_pendulum.c : Small differences at the start, and soon nothing is alike

#include "examples.h"

#define COUNT 3
#define TRAIL 300

typedef struct Pendulum
{
    float AngleA, AngleB, SpeedA, SpeedB;
    RLPoint2F Trail[TRAIL];
}Pendulum;

// Two equal arms with equal weights
static void Step(Pendulum* p, float time)
{
    const float gravity = 9.81f, length = 1;
    float difference = p->AngleA - p->AngleB, divisor = length * (3 - cosf(2 * difference));
    float a = (-3 * gravity * sinf(p->AngleA) - gravity * sinf(p->AngleA - 2 * p->AngleB) - 2 * sinf(difference) * length * (p->SpeedB * p->SpeedB + p->SpeedA * p->SpeedA * cosf(difference))) / divisor;
    float b = 2 * sinf(difference) * (2 * p->SpeedA * p->SpeedA * length + 2 * gravity * cosf(p->AngleA) + p->SpeedB * p->SpeedB * length * cosf(difference)) / divisor;
    p->SpeedA += a * time;
    p->SpeedB += b * time;
    p->AngleA += p->SpeedA * time;
    p->AngleB += p->SpeedB * time;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - double pendulum", RLWF_RESIZABLE))
        return 1;

    static Pendulum pendulums[COUNT];
    const RLColor colors[COUNT] = { ORANGE, SKYBLUE, LIME };
    const RLPoint2F center = { 480, 220 };
    for (int i = 0; i < COUNT; i++)
    {
        pendulums[i].AngleA = 2.1f;
        pendulums[i].AngleB = 1.8f + i * 0.002f;
    }
    int trailCount = 0;
    float left = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        // Short steps, as large ones would add energy
        left += fminf(rlGetFrameTime(), 0.05f);
        bool hasMoved = left >= 0.002f;
        for (; left >= 0.002f; left -= 0.002f)
            for (int i = 0; i < COUNT; i++)
                Step(&pendulums[i], 0.002f);

        rlClearBackground((RLColor){ 20, 20, 30, 255 });
        if (hasMoved && trailCount < TRAIL)
            trailCount++;
        for (int i = 0; i < COUNT; i++)
        {
            Pendulum* p = &pendulums[i];
            RLPoint2F middle = rlVector2FAdd(center, (RLPoint2F){ sinf(p->AngleA) * 130, cosf(p->AngleA) * 130 });
            RLPoint2F end = rlVector2FAdd(middle, (RLPoint2F){ sinf(p->AngleB) * 130, cosf(p->AngleB) * 130 });
            if (hasMoved)
            {
                memmove(&p->Trail[1], &p->Trail[0], sizeof(p->Trail) - sizeof(p->Trail[0]));
                p->Trail[0] = end;
            }
            for (int j = 1; j < trailCount; j++)
                rlDrawLine(p->Trail[j - 1], p->Trail[j], 3, rlColorAlpha(colors[i], 0.7f * (1 - (float)j / TRAIL)));
            rlDrawLine(center, middle, 4, GRAY);
            rlDrawLine(middle, end, 4, GRAY);
            rlDrawCircle(middle, 9, colors[i]);
            rlDrawCircle(end, 12, colors[i]);
        }
        rlDrawText(NULL, "Three pendulums that began almost the same", (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
