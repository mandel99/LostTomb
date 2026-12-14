#pragma once
#include "core/CompressionTables.h"

void PkImplodeOutputBits(PkImplodeState *state,
    uint32_t bitCount,uint32_t value);
void PkImplodeEncode(PkImplodeState *state);

/* Whole0055C130. Borrow genuine C callbacks and a Native-sized, initially
 * zeroed workspace. Mode/dictionary remain live inputs in Native order.
 * Results:0 encoded,1 invalid dictionary,2 invalid literal mode. */
uint32_t PkImplode(PkReadFunction read,
    PkWriteFunction write,PkImplodeState *state,
    void *userData,const uint32_t *mode,const uint32_t *dictionary);
