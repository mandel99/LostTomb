#ifndef PHARAOH_RUNTIME_CRT_STREAM_OPEN_DISPATCH_H
#define PHARAOH_RUNTIME_CRT_STREAM_OPEN_DISPATCH_H
#include "pharaoh/runtime/legacy_stream_pool.h"
typedef struct PharaohCrtStreamModeContext {
    const uint32_t *default_flags; /* 0x012666D8 */
    uint32_t *open_count; /* 0x0126640C */
    void *user_data;
    int32_t (*open_descriptor)(void *, const char *path, uint32_t flags,
        int32_t sharing, uint32_t permissions); /* 0x00568EC2 */
} PharaohCrtStreamModeContext;
PharaohLegacyStream *pharaoh_crt_stream_open_acquired(const PharaohCrtStreamModeContext *c,
    const char *path, const char *mode, int32_t sharing, PharaohLegacyStream *stream); /* 0x005648C9 */

typedef struct PharaohCrtStreamOpenContext {
    PharaohLegacyStreamPool *pool;
    const PharaohCrtStreamModeContext *mode_context;
} PharaohCrtStreamOpenContext;
PharaohLegacyStream *pharaoh_crt_stream_open_shared(const PharaohCrtStreamOpenContext *c,
    const char *path, const char *mode, int32_t sharing); /* 0x005619EA */
PharaohLegacyStream *pharaoh_crt_stream_open(const PharaohCrtStreamOpenContext *c,
    const char *path, const char *mode); /* 0x00561A0A */
#endif
