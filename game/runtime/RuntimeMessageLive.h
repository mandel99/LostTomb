#pragma once
#include "runtime/CrtMessageBoxLive.h"
typedef struct RuntimeMessageRecord {int32_t code;const char *text;} RuntimeMessageRecord;
typedef struct RuntimeMessageContext {
    const RuntimeMessageRecord *table; /* 19 entries including the extra native record */
    const int32_t *mode,*applicationType;
    const CrtMessageBoxContext *box;
    void *user;
    uint32_t (*moduleFilename)(void *,char *,uint32_t);
    uint32_t (*standardHandle)(void *,int32_t);
    int32_t (*writeFile)(void *,uint32_t,const char *,uint32_t,uint32_t *);
} RuntimeMessageContext;
void CrtRuntimeMessageLive(RuntimeMessageContext *c,int32_t code);
