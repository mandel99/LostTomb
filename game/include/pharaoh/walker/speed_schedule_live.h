#ifndef PHARAOH_SPEED_SCHEDULE_LIVE_H
#define PHARAOH_SPEED_SCHEDULE_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include <stdint.h>
typedef struct PharaohSpeedScheduleContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    void *user_data;
    int32_t (*advance)(void *,int32_t,int32_t); /* 0x004B27E0 */
} PharaohSpeedScheduleContext;
int32_t pharaoh_walker_wait_schedule_live(const PharaohSpeedScheduleContext *,int32_t walker,int32_t interval); /* 004A3B00 */
void pharaoh_walker_speed_schedule_live(const PharaohSpeedScheduleContext *,int32_t walker,uint32_t mode); /* 004A5DA0, side-effect contract */
#endif
