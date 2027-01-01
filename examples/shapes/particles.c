// particles.c : Water, smoke and fire from the same particles

#include "examples.h"

#define MAX_PARTICLES 3000

typedef struct Particle
{
    RLPoint2F Position;
    RLVector2F Speed;
    float Age, Life;
}Particle;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shapes - particles", RLWF_RESIZABLE))
        return 1;

    static Particle particles[MAX_PARTICLES];
    const char* const names[] = { "Water", "Smoke", "Fire" };
    int kind = 2, count = 0;
    float wait = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float time = fminf(rlGetFrameTime(), 0.05f);
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
        {
            kind = (kind + 1) % 3;
            count = 0;
        }

        RLPoint2F source = rlIsMouseButtonDown(RLMB_LEFT) ? rlGetMousePosition() : (RLPoint2F){ 480, 400 };
        for (wait += time; wait > 0.002f; wait -= 0.002f)
        {
            if (count == MAX_PARTICLES)
                continue;
            Particle particle = { source, { 0 }, 0, 0 };
            particle.Speed = kind == 0 ? (RLVector2F){ exRandomFloat(-120, 120), exRandomFloat(-420, -300) } : kind == 1 ? (RLVector2F){ exRandomFloat(-25, 25), exRandomFloat(-110, -60) } : (RLVector2F){ exRandomFloat(-40, 40), exRandomFloat(-220, -90) };
            particle.Life = kind == 0 ? 2.0f : kind == 1 ? exRandomFloat(2, 4) : exRandomFloat(0.5f, 1.2f);
            particles[count++] = particle;
        }

        for (int i = 0; i < count; i++)
        {
            Particle* particle = &particles[i];
            particle->Age += time;
            particle->Speed.Y += kind == 0 ? 500 * time : 0;
            particle->Position = rlVector2FAdd(particle->Position, rlVector2FScale(particle->Speed, time));
            if (particle->Age >= particle->Life)
                particles[i--] = particles[--count];
        }

        rlClearBackground((RLColor){ 25, 25, 35, 255 });
        if (kind == 2)
            rlBeginBlendMode(RLBM_ADD);
        for (int i = 0; i < count; i++)
        {
            float old = particles[i].Age / particles[i].Life;
            if (kind == 0)
                rlDrawCircle(particles[i].Position, 4, rlColorAlpha(SKYBLUE, 1 - old));
            else if (kind == 1)
                rlDrawCircle(particles[i].Position, 6 + old * 25, rlColorAlpha(LIGHTGRAY, 0.15f * (1 - old)));
            else
                rlDrawCircle(particles[i].Position, 14 * (1 - old) + 1, rlColorAlpha(rlColorLerp(ORANGE, RED, old), 0.4f * (1 - old)));
        }
        rlEndBlendMode();
        rlDrawText(NULL, exText("Space: %s, left button: move it", names[kind]), (RLPoint2F){ 20, 20 }, 20, LIGHTGRAY);
        rlDrawText(NULL, exText("%d particles", count), (RLPoint2F){ 20, 50 }, 10, GRAY);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
