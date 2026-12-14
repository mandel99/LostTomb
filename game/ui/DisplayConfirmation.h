#pragma once

#include <stdint.h>

typedef struct DisplayConfirmationState {
    int32_t currentDisplayMode; /* 0x00E38E68 */
    int32_t confirmedDisplayMode; /* 0x00E38EE4 */
    uint32_t openedTick; /* 0x006057E8 */
    uint8_t currentWindow; /* 0x00E38DDA */
    uint32_t previousWindow; /* 0x0070570C */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uintptr_t mainWindow; /* 0x00E39140 */
} DisplayConfirmationState;

typedef uint32_t (*DisplayConfirmationClock)(void *userData);
typedef int32_t (*DisplayConfirmationPostMessage)(
    void *userData, uintptr_t window, uint32_t message,
    uintptr_t wparam, intptr_t lparam);

void DisplayConfirmationOpen(
    DisplayConfirmationState *state,
    DisplayConfirmationClock clock,
    void *clockUserData); /* 0x00402DA0 */

void DisplayConfirmationTimeout(
    DisplayConfirmationState *state,
    DisplayConfirmationPostMessage postMessage,
    void *postUserData); /* 0x00402DE0 */

void DisplayCheckButtonOk(
    DisplayConfirmationState *state); /* 0x00402E10 */
