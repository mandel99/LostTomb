#pragma once

#include <stdint.h>

typedef struct SmackVideoShutdownOperations {
    void *userData;
    /* 0x004CE100 */
    void (*changeToMediaRoot)(void *userData, char *path);
    void (*closeMovie)(void *userData, void *movieHandle); /* SmackClose, IAT 0x0056F32C */
    /* 0x004CE2D0, reached by the native's tail jump */
    void (*resetDirectory)(void *userData);
} SmackVideoShutdownOperations;

typedef struct SmackVideoShutdownContext {
    uint32_t playbackActive; /* 0x00F54054 */
    uint32_t resourcePathPrepared; /* 0x00F5404C */
    char *moviePath; /* 0x00F5400C */
    void **movieHandle; /* 0x00F54114 */
    const SmackVideoShutdownOperations *operations;
} SmackVideoShutdownContext;

/* Original entry 0x005391E0. */
void SmackVideoShutdown(
    const SmackVideoShutdownContext *context);
