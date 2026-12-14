#pragma once

#include "runtime/FileSize.h"

#include <stdint.h>

typedef struct MapFileLoadOperations {
    void *userData;
    /* Native 0x004CE2D0; this restores the game's current directory. */
    void (*restoreApplicationDirectory)(void *userData);
    /* Native 0x004BD330. */
    void (*loadScenarioSettings)(void *userData);
    /* Native 0x004D4AE0. */
    void (*parseMapFile)(void *userData, int32_t fileHandle);
    /* Native 0x004F4520, 0x0053D970, and 0x004BC720, in that order. */
    void (*initializeMapAssets)(void *userData);
    /* Native 0x004F78A0(1) when the gate at 0x00605A3C is 1, its x87
       result truncated by _ftol 0x0056133C. */
    int32_t (*calculateMonumentRating)(void *userData, int32_t factor);
} MapFileLoadOperations;

typedef struct MapFileLoadContext {
    const FileSizeContext *files;
    const MapFileLoadOperations *operations;
    int32_t *currentMapEnvironment; /* 0x00784F10 */
    const int16_t *selectedEnvironment; /* 0x007848DC */
    const uint32_t *ratingUpdateEnabled; /* 0x00605A3C */
    int32_t *storedMonumentRating; /* 0x00784C2C */
} MapFileLoadContext;

/* Native 0x004D5820 wrapper. Returns 1 when the path cannot be opened and 0
   after parsing; mode 0 also initializes map assets. */
int32_t MapFileLoad(
    const MapFileLoadContext *context, const char *path, int32_t mode);
