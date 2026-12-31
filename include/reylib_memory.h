#pragma once

#include <stddef.h>

#include "reylib_lib_utils.h"

#if defined(__cplusplus)
extern "C" {            // Prevents name mangling of functions
#endif

    // The memory behind reylib structures. Anything that fills one in, such as a file loader,
    // has to allocate with these, so that the library can free it.
    RL_API void* rlMemAlloc(size_t size);
    RL_API void* rlMemRealloc(void* memory, size_t size);
    RL_API void rlMemFree(void* memory);

#if defined(__cplusplus)
}
#endif
