#ifndef PHARAOH_LOWIO_READ_LIVE_H
#define PHARAOH_LOWIO_READ_LIVE_H
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_error_translation.h"
typedef struct PharaohLowioReadLive {
    PharaohCrtLowioState *lowio;
    PharaohCrtErrorState *errors; /* error mapping scratch; result published into lowio cells */
    int32_t (*read_file)(uint32_t,void *,uint32_t,uint32_t *);
    uint32_t (*last_error)(void);
} PharaohLowioReadLive;
int32_t pharaoh_crt_read_descriptor_live(const PharaohLowioReadLive *,uint32_t,uint8_t *,uint32_t); /* 0x005660ED */
int32_t pharaoh_crt_tell_stream_live(PharaohCrtLowioState *,PharaohCrtFileLeaf *); /* 0x0056637D */
#endif
