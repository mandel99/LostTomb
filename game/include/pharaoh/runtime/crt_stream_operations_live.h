#ifndef PHARAOH_CRT_STREAM_OPERATIONS_LIVE_H
#define PHARAOH_CRT_STREAM_OPERATIONS_LIVE_H
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/crt_small_heap_free.h"
/* The existing FILE view contains host callbacks beyond native offset 0x1c;
 * the native temporary filename slot is therefore supplied independently. */
typedef struct PharaohCrtStreamOperationsLive {
    PharaohCrtLowioState *lowio;
    PharaohCrtSmallHeapFreeContext *heap;
    int32_t *error_number; /* 0x01266430 */
    int32_t (*fill_read)(PharaohCrtFileLeaf *); /* 0x00566014 */
    int32_t (*tell)(PharaohCrtFileLeaf *); /* 0x0056637D */
    void (*release_buffer)(PharaohCrtFileLeaf *); /* 0x0056489E */
} PharaohCrtStreamOperationsLive;
typedef struct PharaohCrtFlushAllLive {
    PharaohCrtFileLeaf **volatile *streams; /* 0x01266A90 */
    const volatile int32_t *count; /* 0x01267AA0 */
    PharaohCrtLowioLeafState *lowio;
} PharaohCrtFlushAllLive;
char *pharaoh_crt_read_line_live(const PharaohCrtStreamOperationsLive *c, char *out, int32_t size, PharaohCrtFileLeaf *stream); /* 0x00561E4D */
int32_t pharaoh_crt_seek_stream_live(const PharaohCrtStreamOperationsLive *c, PharaohCrtFileLeaf *stream, int32_t offset, int32_t origin); /* 0x00561EA4 */
int32_t pharaoh_crt_close_stream_live(const PharaohCrtStreamOperationsLive *c, PharaohCrtFileLeaf *stream, char **temporary_filename); /* 0x00561994 */
int32_t pharaoh_crt_flush_all_live(const PharaohCrtFlushAllLive *c, int32_t mode); /* 0x00562C8A */
#endif
