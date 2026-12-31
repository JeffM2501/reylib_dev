#include "reylib_memory.h"

#include "SDL3/SDL_stdinc.h"

void* rlMemAlloc(size_t size)
{
    return SDL_malloc(size);
}

void* rlMemRealloc(void* memory, size_t size)
{
    return SDL_realloc(memory, size);
}

void rlMemFree(void* memory)
{
    SDL_free(memory);
}
