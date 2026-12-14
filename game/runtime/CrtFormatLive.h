#pragma once
#include "runtime/CrtVarargs.h"
#include "runtime/CrtNumericBits.h"
#include <stddef.h>
#include "runtime/CrtRuntimeLeaves.h"
typedef struct CrtFormatLiveState {
    CrtFileLeaf *stream; /* native first argument */
    const struct LowioWriteLive *flush; /* _flsbuf 0x00564AB1 binding */
    void *user;
    const uint16_t *const *characterTypes; /* 0x00604C58 */ /* native lead flag 0x8000 */
    const uint8_t *const *nullNarrow; /* 0x00604C48 */
    const uint16_t *const *nullWide; /* 0x00604C4C */
    /* Resolve native 32-bit pointer-valued arguments. The host owns mappings. */
    uint8_t *(*resolvePointer)(void *,uint32_t);
    int32_t (*wideToMultibyte)(void *userData,uint8_t *,uint16_t); /* 0x005691E5 */
    void (*formatFloat)(void *,const CrtDoubleBits *,uint8_t *,int32_t,int32_t,int32_t); /* live 00604C30 */
    void (*cropFloatZeros)(void *,uint8_t *); /* live 00604C34 */
    void (*forceDecimalPoint)(void *,uint8_t *); /* live 00604C3C */
} CrtFormatLiveState;
/* 00564BC6: native CRT _output. Caller supplies valid format/vararg storage,
   including <=512 bytes for integer conversion and float converter output. */
int32_t CrtFormatLive(const CrtFormatLiveState *c,const uint8_t *format,CrtVarargCursor arguments);
