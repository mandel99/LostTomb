#pragma once

#include "ui/GenericButtonFocus.h"

typedef struct ImageButtonInputState {
    int32_t cursorX; /* 0x00E38E34 */
    int32_t cursorY; /* 0x00E38E30 */
    int32_t hitX; /* 0x00E38E2C */
    int32_t hitY; /* 0x00E38E28 */
    uint8_t leftPressed; /* 0x00E38E03 */
    uint8_t rightPressed; /* 0x00E38DF8 */
    uint8_t leftDown; /* 0x00E38E00 */
    uint8_t redrawRequested; /* 0x00E38DCA */
    uint32_t primaryParameter; /* 0x00D3B198 */
    uint32_t secondaryParameter; /* 0x00D3B194 */
    void *userData;
    /* The native calls the handler DWORD at record +0x10 or +0x14. */
    void (*dispatch)(void *userData, uint32_t action);
} ImageButtonInputState;

/* Native00425990 reads the trigger AFTER the counted records for its initial
 * gating. trailingTrigger must come from that actual adjacent native storage;
 * it is not the hovered button's trigger. Callback DWORDs are dispatch tokens,
 * never process addresses. Native0047D350's discarded zero result has no effect. */
int32_t ImageButtonsHandleMouse(int32_t x, int32_t y,
    ImageButtonRecord *buttons, int32_t count, int16_t trailingTrigger,
    ImageButtonInputState *state);
