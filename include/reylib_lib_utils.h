#pragma once

#include <stdint.h>
#include <stdbool.h>

// Define REYLIB_BUILD_SHARED when building reylib as a shared library,
// and REYLIB_USE_SHARED in programs that link to it.
#if defined(_WIN32) && defined(REYLIB_BUILD_SHARED)
#define RL_API __declspec(dllexport)
#elif defined(_WIN32) && defined(REYLIB_USE_SHARED)
#define RL_API __declspec(dllimport)
#elif defined(__GNUC__) && defined(REYLIB_BUILD_SHARED)
#define RL_API __attribute__((visibility("default")))
#else
#define RL_API
#endif

// NOTE: MSVC C++ compiler does not support compound literals (C99 feature)
// Plain structures in C++ (without constructors) can be initialized with { }
// This is called aggregate initialization (C++11 feature)
#if defined(__cplusplus)
#define CLITERAL(type)      type
#else
#define CLITERAL(type)      (type)
#endif
