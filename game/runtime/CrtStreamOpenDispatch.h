#pragma once
#include "runtime/LegacyStreamPool.h"
typedef struct CrtStreamModeContext {
    const uint32_t *defaultFlags; /* 0x012666D8 */
    uint32_t *openCount; /* 0x0126640C */
    void *userData;
    int32_t (*openDescriptor)(void *, const char *path, uint32_t flags,
        int32_t sharing, uint32_t permissions); /* 0x00568EC2 */
} CrtStreamModeContext;
LegacyStream *CrtStreamOpenAcquired(const CrtStreamModeContext *c,
    const char *path, const char *mode, int32_t sharing, LegacyStream *stream); /* 0x005648C9 */

typedef struct CrtStreamOpenContext {
    LegacyStreamPool *pool;
    const CrtStreamModeContext *modeContext;
} CrtStreamOpenContext;
LegacyStream *CrtStreamOpenShared(const CrtStreamOpenContext *c,
    const char *path, const char *mode, int32_t sharing); /* 0x005619EA */
LegacyStream *CrtStreamOpen(const CrtStreamOpenContext *c,
    const char *path, const char *mode); /* 0x00561A0A */
