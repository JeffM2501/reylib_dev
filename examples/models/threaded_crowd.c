// threaded_crowd.c : Several threads move a crowd and collect what to draw, the window only draws it
//
// crowd.c does the same without threads. reylib has no threads of its own, this uses those of SDL.

#include "examples.h"
#include "walker.h"

#include "SDL3/SDL.h"

#define COUNT 3000
#define MAX_THREADS 8

// What one thread works with. They share the model, which nobody changes.
typedef struct Worker
{
    SDL_Thread* Thread;
    SDL_Semaphore* Start;
    SDL_Semaphore* Done;
    bool WantStop;

    const RLModel* Walker;
    RLMeshList List;
    int First;
    int Count;
    float Time;
}Worker;

static RLPose Poses[COUNT];
static RLMatrix Places[COUNT];
static float Starts[COUNT];

static void MoveCrowd(Worker* worker)
{
    const RLModel* walker = worker->Walker;
    for (int i = worker->First; i < worker->First + worker->Count; i++)
    {
        // Circles around the middle, those on the outside run
        int ring = i % 30;
        float radius = 4 + ring * 1.2f, speed = ring > 15 ? 4.0f : 1.6f;
        float angle = i / 30 * 2 * RL_PI / (COUNT / 30) + worker->Time * speed / radius;
        const RLAnimation* animation = walker->AnimationCount ? &walker->Animations[ring > 15 ? 2 : 1] : NULL;
        rlAnimatePose(&Poses[i], animation, worker->Time + Starts[i], true);
        Places[i] = rlMatrixCompose((RLPoint3F){ sinf(angle) * radius, 0, cosf(angle) * radius }, rlQuaternionFromAxisAngle((RLVector3F){ 0, 1, 0 }, angle + RL_PI / 2), (RLVector3F){ 1, 1, 1 });
    }

    rlClearMeshList(worker->List);
    rlAddModelInstanced(worker->List, walker, &Poses[worker->First], &Places[worker->First], (uint32_t)worker->Count, WHITE);
}

static int SDLCALL RunWorker(void* userData)
{
    Worker* worker = (Worker*)userData;
    while (true)
    {
        SDL_WaitSemaphore(worker->Start);
        if (worker->WantStop)
            return 0;
        MoveCrowd(worker);
        SDL_SignalSemaphore(worker->Done);
    }
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib models - threaded crowd", RLWF_RESIZABLE))
        return 1;

    RLModel walker = MakeWalker();
    for (int i = 0; i < COUNT; i++)
    {
        Poses[i] = rlNewPose(&walker);
        Starts[i] = exRandomFloat(0, 10);
    }

    // One processor is for the window
    int threads = SDL_clamp(SDL_GetNumLogicalCPUCores() - 1, 1, MAX_THREADS);
    static Worker workers[MAX_THREADS];
    for (int i = 0; i < threads; i++)
    {
        Worker* worker = &workers[i];
        worker->Walker = &walker;
        worker->List = rlNewMeshList();
        worker->First = COUNT * i / threads;
        worker->Count = COUNT * (i + 1) / threads - worker->First;
        worker->Start = SDL_CreateSemaphore(0);
        worker->Done = SDL_CreateSemaphore(0);
        worker->Thread = SDL_CreateThread(RunWorker, "crowd", worker);
    }

    RLCamera3D camera = { 0 };
    camera.Position = (RLPoint3F){ 0, 20, 46 };
    const RLLight sun = rlMakeDirectionalLight((RLVector3F){ -0.5f, -1, -0.7f }, WHITE);
    bool useThreads = true;
    float milliseconds = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();
        exOrbitCamera(&camera);
        if (rlIsPhysicalKeyPressed(RLPK_SPACE))
            useThreads = !useThreads;

        double start = rlGetTime();
        for (int i = 0; i < threads; i++)
        {
            workers[i].Time = (float)start;
            if (useThreads && workers[i].Thread)
                SDL_SignalSemaphore(workers[i].Start);
            else
                MoveCrowd(&workers[i]);
        }

        // A game would do something else in the meantime
        for (int i = 0; useThreads && i < threads; i++)
        {
            if (workers[i].Thread)
                SDL_WaitSemaphore(workers[i].Done);
        }

        rlClearBackground(SKYBLUE);
        rlBeginCamera3D(&camera);
        rlDrawCircle3D((RLPoint3F){ 0, 0, 0 }, 90, (RLVector3F){ 0, 1, 0 }, LIME);
        rlBeginLights(&sun, 1, (RLColor){ 110, 110, 120, 255 });
        for (int i = 0; i < threads; i++)
            rlDrawMeshList(workers[i].List);
        milliseconds = rlLerp(milliseconds, (float)(rlGetTime() - start) * 1000, 0.05f);
        rlEndCamera3D();

        rlDrawText(NULL, exText("%d characters with %s: %.2f ms", COUNT, useThreads ? exText("%d threads", threads) : "only the main thread", milliseconds), (RLPoint2F){ 20, 20 }, 20, DARKBLUE);
        rlDrawText(NULL, "Space turns the threads on and off", (RLPoint2F){ 20, 50 }, 10, DARKBLUE);
        rlDrawFPS((RLPoint2F){ 860, 20 }, DARKBLUE);
        rlEndFrame();
    }

    for (int i = 0; i < threads; i++)
    {
        workers[i].WantStop = true;
        SDL_SignalSemaphore(workers[i].Start);
        SDL_WaitThread(workers[i].Thread, NULL);
        SDL_DestroySemaphore(workers[i].Start);
        SDL_DestroySemaphore(workers[i].Done);
        rlDestroyMeshList(workers[i].List);
    }
    for (int i = 0; i < COUNT; i++)
        rlDestroyPose(Poses[i]);
    rlDestroyModel(&walker);
    rlShutdown();
    return 0;
}
