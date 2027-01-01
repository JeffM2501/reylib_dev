// particles_blending.c : The same particles, covering each other or adding their light

#include "examples.h"

#define PARTICLES 300

typedef struct Particle
{
    RLPoint2F Position;
    float Age, Size, Angle;
    RLColor Color;
}Particle;

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib textures - particles blending", RLWF_RESIZABLE))
        return 1;

    Particle particles[PARTICLES] = { 0 };
    for (int i = 0; i < PARTICLES; i++)
        particles[i].Age = (float)i / PARTICLES;
    RLTexture glow = exMakeTexture(exMakeGlow(64));
    bool isAdding = true;

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isAdding = !isAdding;

        for (int i = 0; i < PARTICLES; i++)
        {
            Particle* particle = &particles[i];
            particle->Age += rlGetFrameTime() * 0.4f;
            if (particle->Age >= 1)
            {
                particle->Age -= 1;
                particle->Position = rlGetMousePosition();
                particle->Size = exRandomFloat(30, 100);
                particle->Color = rlColorFromHSV(exRandomFloat(0, 360), 0.8f, 1);
                particle->Angle = exRandomFloat(0, 2 * RL_PI);
            }
            RLVector2F way = rlVector2FRotate((RLPoint2F){ 60, 0 }, particle->Angle);
            particle->Position = rlVector2FAdd(particle->Position, rlVector2FScale(rlVector2FAdd(way, (RLPoint2F){ 0, 60 }), rlGetFrameTime()));
        }

        rlClearBackground(DARKGRAY);
        rlBeginBlendMode(isAdding ? RLBM_ADD : RLBM_ALPHA);
        for (int i = 0; i < PARTICLES; i++)
        {
            float size = particles[i].Size;
            rlDrawTexture(glow, (RLRectangle2F){ particles[i].Position.X - size / 2, particles[i].Position.Y - size / 2, size, size }, rlColorAlpha(particles[i].Color, 0.4f * (1 - particles[i].Age)));
        }
        rlEndBlendMode();
        rlDrawText(NULL, isAdding ? "Space: they add their light" : "Space: they cover each other", (RLPoint2F){ 20, 20 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyTexture(glow);
    rlShutdown();
    return 0;
}
