#ifndef PHARAOH_SERVICE_ROAM_LIVE_H
#define PHARAOH_SERVICE_ROAM_LIVE_H
#include "pharaoh/walker/service_choices_live.h"
#include "pharaoh/walker/speed_schedule_live.h"
#include "pharaoh/walker/walker_more_actions.h"
#include "pharaoh/walker/contact.h"
typedef struct PharaohServiceRoamContext {
    PharaohWalkerQueryRecord *walkers;
    PharaohWalkerMovementRecord *movement; /* same backing pool */
    const int32_t *current_walker;
    uint32_t *movement_scratch;
    const int32_t *speed_by_type; /* normalized speeds per type; native field 0x7090EC + type * 0x38 */
    const uint8_t *tile_random;
    const PharaohServiceChoicesContext *choices;
    const PharaohSpeedScheduleContext *speed;
    const PharaohWalkerRoadTurnContext *road_turn;
    const PharaohWalkerMotionContext *motion;
    void *user_data;
    int32_t (*prepare_eax)(void *,int32_t,int32_t); /* 004BAA10, full return */
} PharaohServiceRoamContext;
void pharaoh_walker_service_roam_live(const PharaohServiceRoamContext *,int32_t,int32_t); /* 004B1EF0 */
#endif
