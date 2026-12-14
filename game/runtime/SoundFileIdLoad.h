#pragma once

#include <stdint.h>

#include "runtime/SoundFileTable.h"

typedef struct SoundFileIdFileOperations {
    void *userData;
    void *(*openFile)(void *userData, const char *path, const char *mode,
        uint32_t openFlags); /* fopen 0x00561A0A */
    void (*closeFile)(void *userData, void *file); /* fclose 0x00561994 */
} SoundFileIdFileOperations;

typedef struct SoundFileIdLoadContext {
    SoundFileTable *table; /* 0x00E92BF8 */
    const SoundFileMemoryOperations *memory;
    const SoundFileIdFileOperations *fileOperations;
    uint8_t fallbackDriveLetter;
} SoundFileIdLoadContext;

/* Original address 0x00539C60. */
uint32_t SoundFileIdLoad(
    const SoundFileIdLoadContext *context, const char *path);
