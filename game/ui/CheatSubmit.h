#pragma once

#include <stdint.h>

#include "ui/CheatLookup.h"

typedef struct CheatSubmitContext {
    const uint8_t *returnWindow;        /* 0x007027E8 */
    uint8_t *currentWindow;             /* 0x00E38DDA */
    const char *text;                    /* 0x007027EC */
    uint8_t inputEnabled, cheatsDisabled; /* inputs of 0x0041D050 */
    const CheatRecord *records;
    uint32_t recordCount;
    int32_t *executionCount;            /* 0x0041D010 state */
} CheatSubmitContext;

/* Complete typed C translation of Pharaoh.exe 0x0041D3F0: close the cheat
   prompt and run the typed cheat. */
void CheatSubmit(const CheatSubmitContext *c);
