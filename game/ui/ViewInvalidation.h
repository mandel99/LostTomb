#pragma once

#include <stdint.h>

enum {
    RedrawNone = 0,
    RedrawAll = 1
};

/* The native tests the DWORD flag and stores the redraw BYTE. */
typedef struct ViewState {
    int32_t layoutEditActive; /* 0x00E94D98 */
    uint8_t redrawRequest;     /* 0x00E38DCA */
} ViewState;

/* Complete typed translation of Pharaoh.exe 0x004D6070. */
void ViewInvalidateIfEditing(ViewState *state);
