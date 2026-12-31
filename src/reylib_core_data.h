#pragma once

#include <stdbool.h>

#include "reylib_geometry_types.h"

typedef struct RLCoreData
{
    bool    WantClose;
    double  LastFrameTime;
    float  DeltaTime;
    float  AverageDeltaTime;
}RLCoreData;

extern RLCoreData rlCoreData;

// Call once per frame
void rlUpdateFrameTime(void);

// Frees the built-in font
void rlShutdownText(void);
