#pragma once

#include <stdint.h>

typedef struct MenuDialogState {
    uint8_t *accepted;
    uint8_t *redrawRequested;
    uint8_t *currentWindowId;
    const uint8_t *returnWindowId;
} MenuDialogState;

typedef struct MenuDialogOperations {
    void *userData;
    void (*respond)(void *userData);
} MenuDialogOperations;

/* Complete typed translations of native 0x00426590 and 0x004265B0. */
void MenuDialogAccept(const MenuDialogState *state,
    const MenuDialogOperations *operations);
void MenuDialogReject(const MenuDialogState *state,
    const MenuDialogOperations *operations);
