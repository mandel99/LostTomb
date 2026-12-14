#pragma once
#include "runtime/CrtLowio.h"
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtErrorTranslation.h"
typedef struct LowioReadLive {
    CrtLowioState *lowio;
    CrtErrorState *errors; /* error mapping scratch; result published into lowio cells */
    int32_t (*readFile)(uint32_t,void *,uint32_t,uint32_t *);
    uint32_t (*lastError)(void);
} LowioReadLive;
int32_t CrtReadDescriptorLive(const LowioReadLive *,uint32_t,uint8_t *,uint32_t); /* 0x005660ED */
int32_t CrtTellStreamLive(CrtLowioState *,CrtFileLeaf *); /* 0x0056637D */
