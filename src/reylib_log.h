#pragma once

#include "SDL3/SDL_log.h"

// Messages of the library, in the same form as those of raylib. Text has to be a string literal, it begins with the part it is about.
// SDL writes WARNING in front of warnings by itself, but nothing in front of information. For any thread.
#define RL_LOG_INFO(...)    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "INFO: " __VA_ARGS__)
#define RL_LOG_WARNING(...) SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, __VA_ARGS__)
