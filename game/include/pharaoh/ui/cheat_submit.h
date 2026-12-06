#ifndef PHARAOH_UI_CHEAT_SUBMIT_H
#define PHARAOH_UI_CHEAT_SUBMIT_H

#include <stdint.h>

#include "pharaoh/ui/cheat_lookup.h"

typedef struct PharaohCheatSubmitContext {
    const uint8_t *return_window;        /* 0x007027E8 */
    uint8_t *current_window;             /* 0x00E38DDA */
    const char *text;                    /* 0x007027EC */
    uint8_t input_enabled, cheats_disabled; /* inputs of 0x0041D050 */
    const PharaohCheatRecord *records;
    uint32_t record_count;
    int32_t *execution_count;            /* 0x0041D010 state */
} PharaohCheatSubmitContext;

/* Complete typed C translation of Pharaoh.exe 0x0041D3F0: close the cheat
   prompt and run the typed cheat. */
void pharaoh_cheat_submit(const PharaohCheatSubmitContext *c);

#endif
