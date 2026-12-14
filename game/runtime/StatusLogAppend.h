#pragma once

#include <stdint.h>

typedef struct StatusLogAppendOperations {
    void *userData;
    int32_t (*openFile)(void *userData, const char *path,
        uint32_t flags, uint32_t permissionMode);
    uint32_t (*seekFile)(void *userData, int32_t descriptor,
        int32_t offset, uint32_t origin);
    int32_t (*writeFile)(void *userData, int32_t descriptor,
        const void *bytes, uint32_t byteCount);
    int32_t (*flushFile)(void *userData, int32_t descriptor);
    int32_t (*closeFile)(void *userData, int32_t descriptor);
} StatusLogAppendOperations;

typedef struct StatusLogAppendState {
    /* Native 0x00E92E48: zero selects truncate/create; success sets it to one. */
    uint32_t statusFileInitialized; /* 0x00E92E48 */
} StatusLogAppendState;

/* Native entry 0x004CE860. `bytes` is the already formatted buffer supplied
   by 0x004CE6E0; count is a byte length, not a string length. */
void StatusLogAppend(StatusLogAppendState *state,
    const uint8_t *bytes, uint32_t byteCount,
    const StatusLogAppendOperations *operations);
