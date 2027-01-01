// loading_thread.c : Loads in another thread, so that the window never has to wait
//
// loading_bar.c does the same without threads. reylib has no threads of its own, this uses those of SDL.

#include "examples.h"

#include "SDL3/SDL.h"

#define PICTURES 48

// The thread writes Pictures, and then how many there are. The window only looks at those that are counted.
typedef struct Loader
{
    RLTexture Pictures[PICTURES];
    SDL_AtomicInt Loaded;
    SDL_AtomicInt WantStop;
}Loader;

static int SDLCALL LoadPictures(void* userData)
{
    Loader* loader = (Loader*)userData;
    for (int i = 0; i < PICTURES && !SDL_GetAtomicInt(&loader->WantStop); i++)
    {
        // With a file this would be rlLoadTexture, rlLoadModel works too
        RLImage image = rlNewImagePerlinNoise(400, 400, (RLPoint2F){ i * 500.0f, 0 }, 60, 1);
        rlConvertImage(&image, RLPF_RGB8);
        rlTintImage(image, rlColorFromHSV(i * 360.0f / PICTURES, 0.6f, 1));
        loader->Pictures[i] = exMakeTexture(image);
        SDL_SetAtomicInt(&loader->Loaded, i + 1);
    }
    return 0;
}

static void DestroyPictures(Loader* loader)
{
    for (int i = 0; i < SDL_GetAtomicInt(&loader->Loaded); i++)
        rlDestroyTexture(loader->Pictures[i]);
    SDL_SetAtomicInt(&loader->Loaded, 0);
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - loading thread", RLWF_RESIZABLE))
        return 1;

    static Loader loader = { 0 };
    SDL_Thread* thread = SDL_CreateThread(LoadPictures, "loader", &loader);

    while (!rlWantExit())
    {
        rlBeginFrame();
        rlClearBackground(RAYWHITE);

        int loaded = SDL_GetAtomicInt(&loader.Loaded);
        for (int i = 0; i < loaded; i++)
            rlDrawTexture(loader.Pictures[i], (RLRectangle2F){ 30 + i % 12 * 75.0f, 130 + i / 12 * 90.0f, 70, 80 }, WHITE);
        rlDrawText(NULL, loaded < PICTURES ? exText("Loading: %d%%", loaded * 100 / PICTURES) : "Done, press Space to do it again", (RLPoint2F){ 30, 30 }, 20, DARKGRAY);
        rlDrawRectangle((RLRectangle2F){ 30, 65, 895, 30 }, LIGHTGRAY);
        rlDrawRectangle((RLRectangle2F){ 30, 65, 895.0f * loaded / PICTURES, 30 }, BLUE);

        // Turns smoothly, as nothing here waits for the thread
        float angle = (float)rlGetTime() * 4;
        rlDrawCircle((RLPoint2F){ 900 + cosf(angle) * 14, 36 + sinf(angle) * 14 }, 6, BLUE);

        if (loaded == PICTURES && rlIsPhysicalKeyPressed(RLPK_SPACE))
        {
            SDL_WaitThread(thread, NULL);
            DestroyPictures(&loader);
            thread = SDL_CreateThread(LoadPictures, "loader", &loader);
        }

        rlEndFrame();
    }

    // The thread has to be done before rlShutdown
    SDL_SetAtomicInt(&loader.WantStop, 1);
    SDL_WaitThread(thread, NULL);
    DestroyPictures(&loader);
    rlShutdown();
    return 0;
}
