#ifndef PHARAOH_RUNTIME_MESSAGE_LIVE_H
#define PHARAOH_RUNTIME_MESSAGE_LIVE_H
#include "pharaoh/runtime/crt_message_box_live.h"
typedef struct PharaohRuntimeMessageRecord {int32_t code;const char *text;} PharaohRuntimeMessageRecord;
typedef struct PharaohRuntimeMessageContext {
    const PharaohRuntimeMessageRecord *table; /* 19 entries including the extra native record */
    const int32_t *mode,*application_type;
    const PharaohCrtMessageBoxContext *box;
    void *user;
    uint32_t (*module_filename)(void *,char *,uint32_t);
    uint32_t (*standard_handle)(void *,int32_t);
    int32_t (*write_file)(void *,uint32_t,const char *,uint32_t,uint32_t *);
} PharaohRuntimeMessageContext;
void pharaoh_crt_runtime_message_live(PharaohRuntimeMessageContext *c,int32_t code);
#endif
