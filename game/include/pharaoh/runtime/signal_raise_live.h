#ifndef PHARAOH_SIGNAL_RAISE_LIVE_H
#define PHARAOH_SIGNAL_RAISE_LIVE_H
#include "pharaoh/runtime/crt_signal_table.h"
typedef struct PharaohSignalRaiseContext {
    uint32_t *handler_2,*handler_15,*handler_21,*handler_22;
    PharaohCrtSignalRecord *records;
    const uint32_t *record_count;
    const int32_t *fpe_start,*fpe_count;
    uint32_t *exception_info;
    int32_t *fpe_code;
    void *user;
    void (*terminate)(void *,int32_t); /* must not return */
    void (*invoke_one)(void *,uint32_t,int32_t);
    void (*invoke_two)(void *,uint32_t,int32_t,int32_t);
} PharaohSignalRaiseContext;
int32_t pharaoh_crt_raise_live(PharaohSignalRaiseContext *c,int32_t signal);
#endif
