#pragma once

#include "runtime/GameDataLoading.h"

#include <stdint.h>

typedef struct SpritePixelMemoryOperations {
    void *(*allocate)(void *userData, uint32_t byteCount); /* operator new 0x00561A1D */
    void (*release)(void *userData, void *allocation); /* operator delete 0x00561A2B */
} SpritePixelMemoryOperations;

typedef struct SpritePixelLoadContext {
    const GameDataLoadContext *gameData;
    const SpritePixelMemoryOperations *memoryOperations;
    void *memoryUserData;
    void *sharedPixelBuffer; /* copy of the native shared-buffer cell */
    int32_t pixelMode;
} SpritePixelLoadContext;

void SpriteReleasePixels(const SpritePixelLoadContext *context,
    uint8_t **pixels, uint8_t preserveSharedBuffer); /* 0x0053F790; flag in AL */
uint32_t SpriteLoadPixels(const SpritePixelLoadContext *context,
    const char *name, uint8_t **pixels, uint8_t convert,
    uint32_t byteCount, uint8_t compressed, int32_t destinationOffset,
    uint32_t fileOffset);
