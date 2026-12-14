#pragma once

#include <stdint.h>

#include "ui/MainMenu.h"

typedef enum GenericButtonTrigger {
    GenericButtonTriggerPress = 1,
    GenericButtonTriggerHold = 2,
    GenericButtonTriggerRelease = 3,
    GenericButtonTriggerLeftPress = 4
} GenericButtonTrigger;

typedef void (*GenericButtonAction)(void *context);

/* Native 0x1C-byte generic button record (0x004261D0, 0x00426450). */
typedef struct GenericButton {
    MenuRect bounds;                  /* +0x00 */
    GenericButtonAction leftAction;  /* +0x08 */
    GenericButtonAction rightAction; /* +0x0C */
    uint8_t reserved10;
    uint8_t activated;                       /* +0x11 */
    uint8_t reserved12;
    uint8_t trigger;                         /* +0x13 GenericButtonTrigger */
    int32_t primaryParameter;               /* +0x14 */
    int32_t secondaryParameter;             /* +0x18 */
} GenericButton;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(GenericButton) == 0x1c,
    "native generic button record stride");
#endif

typedef struct GenericButtonInputState {
    int32_t originX;
    int32_t originY;
    int32_t cursorX;
    int32_t cursorY;
    uint8_t leftDown;
    uint8_t leftPressed;
    uint8_t leftDoubleClick;
    uint8_t leftReleased;
    uint8_t rightDown;
    uint8_t rightPressed;
    uint8_t rightDoubleClick;
    uint8_t rightReleased;
    int32_t holdActionEnabled;
    int32_t clearDragAction;
    int32_t selectedPrimaryParameter;
    int32_t selectedSecondaryParameter;
    void *actionContext;
} GenericButtonInputState;

/* Original entry 0x004261D0. Returns the first activated button as a
   one-based index; callbacks are required when their trigger can select them. */
int32_t GenericButtonsHandleMouse(
    GenericButtonInputState *state,
    GenericButton *buttons,
    int32_t buttonCount);
