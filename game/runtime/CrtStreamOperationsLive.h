#pragma once
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtLowio.h"
#include "runtime/CrtSmallHeapFree.h"
typedef struct CrtStreamOperationsLive {
    CrtLowioState *lowio;
    CrtSmallHeapFreeContext *heap;
    int32_t *errorNumber; /* 0x01266430 */
    int32_t (*fillRead)(CrtFileLeaf *); /* 0x00566014 */
    int32_t (*tell)(CrtFileLeaf *); /* 0x0056637D */
    void (*releaseBuffer)(CrtFileLeaf *); /* 0x0056489E */
    const CrtFileWriteContext *writer; /* write used by the buffer flush */
} CrtStreamOperationsLive;
typedef struct CrtFlushAllLiveState {
    CrtFileLeaf **volatile *streams; /* 0x01266A90 */
    const volatile int32_t *count; /* 0x01267AA0 */
    CrtLowioLeafState *lowio;
    const CrtFileWriteContext *writer; /* write used by the buffer flush */
} CrtFlushAllLiveState;
char *CrtReadLineLive(const CrtStreamOperationsLive *c, char *out, int32_t size, CrtFileLeaf *stream); /* 0x00561E4D */
int32_t CrtSeekStreamLive(const CrtStreamOperationsLive *c, CrtFileLeaf *stream, int32_t offset, int32_t origin); /* 0x00561EA4 */
int32_t CrtCloseStreamLive(const CrtStreamOperationsLive *c, CrtFileLeaf *stream); /* 0x00561994 */
int32_t CrtFlushAllLive(const CrtFlushAllLiveState *c, int32_t mode); /* 0x00562C8A */
