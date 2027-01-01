// game_of_life.c : A shader that uses its own last result

#include "examples.h"
#include "life.h"

#define WIDTH 480
#define HEIGHT 270

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib shaders - game of life", RLWF_NONE))
        return 1;

    RLShader shader = rlLoadShaderFromData(&LifeShader);
    rlSetShaderVector2F(shader, "Pixel", (RLVector2F){ 1.0f / WIDTH, 1.0f / HEIGHT });

    // A target can not read itself, so there are two that change places
    RLRenderTarget worlds[2] = { rlCreateRenderTarget(WIDTH, HEIGHT), rlCreateRenderTarget(WIDTH, HEIGHT) };
    worlds[0].Texture.Filter = worlds[1].Texture.Filter = RLTF_NEAREST;
    RLTexture start = exMakeTexture(rlNewImageWhiteNoise(WIDTH, HEIGHT, 0.25f, 1));
    int now = 0;
    float waiting = 0;
    bool isNew = true, isPaused = false;

    while (!rlWantExit())
    {
        rlBeginFrame();

        isNew = isNew || rlIsPhysicalKeyPressed(RLPK_RETURN);
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            isPaused = !isPaused;
        if (isNew)
        {
            rlBeginRenderTarget(worlds[now]);
            rlClearBackground(BLACK);
            rlDrawTextureAtPosition(start, (RLPoint2F){ 0, 0 }, WHITE);
            rlEndRenderTarget();
            isNew = false;
        }

        // The mouse adds life
        if (rlIsMouseButtonDown(RLMB_LEFT))
        {
            rlBeginRenderTarget(worlds[now]);
            for (int i = 0; i < 20; i++)
                rlDrawRectangle((RLRectangle2F){ floorf(rlGetMousePosition().X / 2) + exRandom(-8, 8), floorf(rlGetMousePosition().Y / 2) + exRandom(-8, 8), 1, 1 }, WHITE);
            rlEndRenderTarget();
        }

        waiting += rlGetFrameTime();
        if (waiting > 1 / 30.0f && !isPaused)
        {
            waiting = 0;
            rlBeginRenderTarget(worlds[1 - now]);
            rlBeginShader(shader);
            rlDrawTextureAtPosition(worlds[now].Texture, (RLPoint2F){ 0, 0 }, WHITE);
            rlEndShader();
            rlEndRenderTarget();
            now = 1 - now;
        }

        rlClearBackground(BLACK);
        rlDrawTexture(worlds[now].Texture, (RLRectangle2F){ 0, 0, 960, 540 }, LIME);
        rlDrawRectangle((RLRectangle2F){ 0, 0, 960, 40 }, BLACK);
        rlDrawText(NULL, "Draw with the left button, Space: stop, Enter: start again", (RLPoint2F){ 20, 10 }, 20, WHITE);

        rlEndFrame();
    }

    rlDestroyRenderTarget(worlds[0]);
    rlDestroyRenderTarget(worlds[1]);
    rlDestroyTexture(start);
    rlDestroyShader(shader);
    rlShutdown();
    return 0;
}
