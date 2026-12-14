#pragma once
#include "runtime/CrtSignalTable.h"
typedef struct SignalRaiseContext {
    uint32_t *handler2,*handler15,*handler21,*handler22;
    CrtSignalRecord *records;
    const uint32_t *recordCount;
    const int32_t *fpeStart,*fpeCount;
    uint32_t *exceptionInfo;
    int32_t *fpeCode;
    void *user;
    void (*terminate)(void *,int32_t); /* must not return */
    void (*invokeOne)(void *,uint32_t,int32_t);
    void (*invokeTwo)(void *,uint32_t,int32_t,int32_t);
} SignalRaiseContext;
int32_t CrtRaiseLive(SignalRaiseContext *c,int32_t signal);
