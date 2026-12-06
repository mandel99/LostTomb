#ifndef PHARAOH_RUNTIME_INPUT_CAPTURE_CLOSE_H
#define PHARAOH_RUNTIME_INPUT_CAPTURE_CLOSE_H

#include <stdint.h>

#include "pharaoh/runtime/crt_quicktime_glue.h"

typedef struct PharaohInputCaptureCloseContext {
    PharaohQuickTimeGlue *quicktime;
    uint32_t *primary_component;
    uint32_t *secondary_component;
    uint32_t *capture_state;
    uint32_t *input_slots; /* 68 DWORDs */
} PharaohInputCaptureCloseContext;

void pharaoh_input_capture_close(PharaohInputCaptureCloseContext *context);

#endif
