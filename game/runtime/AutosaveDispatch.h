#pragma once

#include <stdint.h>

typedef struct AutosaveDispatchState {
    const int32_t *event54SuppressFlood; /* 0x00605A3C */
    /* The current player's record field (0x00EA5F8C + player * 0x49D8). */
    int32_t *currentPlayerSaveState;
    const int32_t *saveStateBlocker;      /* 0x00E38EEC */
    const uint8_t *replaySaveMode;        /* 0x007027B4 */
    char *replaySavePath;                 /* 0x00700998 */
} AutosaveDispatchState;

typedef struct AutosaveDispatchOperations {
    void *userData;
    char *(*obtainSavePathPrefix)(void *userData); /* 0x005169C0 */
    void (*writeMissionSave)(void *userData, const char *path); /* 0x004D4E20 */
    uint32_t (*getReplaySaveResource)(void *userData); /* 0x00516A20 */
    void (*commitReplaySaveResource)(void *userData,
        uint32_t resource); /* 0x0041B8A0, receiver 0x006FDD08 */
} AutosaveDispatchOperations;

/* Typed translation of native autosave dispatch 0x004D5C30. */
void AutosaveDispatch(
    const AutosaveDispatchState *state,
    const AutosaveDispatchOperations *operations);
