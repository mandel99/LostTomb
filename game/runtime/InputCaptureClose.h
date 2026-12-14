#pragma once

#include <stdint.h>

#include "runtime/CrtQuicktimeGlue.h"

typedef struct InputCaptureCloseContext {
    QuickTimeGlue *quicktime;
    uint32_t *primaryComponent;   /* 0x006FDC38 */
    uint32_t *secondaryComponent; /* 0x006FDC3C */
    uint32_t *captureState;       /* 0x006FDC40 */
    uint32_t *inputSlots;         /* 0x006FDB38, 68 DWORDs */
} InputCaptureCloseContext;

void InputCaptureClose(InputCaptureCloseContext *context);
