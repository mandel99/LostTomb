#pragma once
#include "walker/RecordQueries.h"
#include <stdint.h>
typedef struct SpeedScheduleContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    void *userData;
    int32_t (*advance)(void *,int32_t,int32_t); /* 0x004B27E0 */
} SpeedScheduleContext;
int32_t WalkerWaitScheduleLive(const SpeedScheduleContext *,int32_t walker,int32_t interval); /* 004A3B00 */
void WalkerSpeedScheduleLive(const SpeedScheduleContext *,int32_t walker,uint32_t mode); /* 004A5DA0, side-effect contract */
