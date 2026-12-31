#pragma once

// Opens files for the optional reylib_io headers. They include it on their own, programs do not need it.
// Not part of the core library.

#include <stdio.h>

#if defined(_WIN32)
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "reylib_text.h"
#endif

// Opens a file to read it. The path is UTF-8 like all text in reylib. Returns NULL on failure.
static inline FILE* rlIoOpenFile(const char* filePath)
{
    if (!filePath)
        return NULL;

#if defined(_WIN32)
    // fopen on Windows takes paths in the character set of the system, so the path has to become UTF-16.
    // That never has more units than UTF-8 has bytes.
    wchar_t* widePath = (wchar_t*)malloc((strlen(filePath) + 1) * sizeof(wchar_t));
    if (!widePath)
        return NULL;

    size_t length = 0;
    uint32_t codepoint = 0;
    while ((codepoint = rlGetNextCodepoint(&filePath)) != 0)
    {
        if (codepoint >= 0x10000)
        {
            codepoint -= 0x10000;
            widePath[length++] = (wchar_t)(0xD800 + (codepoint >> 10));
            codepoint = 0xDC00 + (codepoint & 0x3FF);
        }
        widePath[length++] = (wchar_t)codepoint;
    }
    widePath[length] = 0;

    FILE* file = NULL;
#if defined(_MSC_VER)
    if (_wfopen_s(&file, widePath, L"rb") != 0)
        file = NULL;
#else
    file = _wfopen(widePath, L"rb");
#endif

    free(widePath);
    return file;
#else
    return fopen(filePath, "rb");
#endif
}
