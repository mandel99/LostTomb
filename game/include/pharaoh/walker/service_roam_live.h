#ifndef PHARAOH_SERVICE_ROAM_LIVE_H
#define PHARAOH_SERVICE_ROAM_LIVE_H
#include "pharaoh/walker/service_choices_live.h"
#include "pharaoh/walker/speed_schedule_live.h"
#include "pharaoh/walker/walker_more_actions.h"
#include "pharaoh/walker/contact.h"
typedef struct PharaohServiceRoamContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohWalkerMovementRecord *movement; /* 0x00BCD600, walker pool + 8 */
    const int32_t *current_walker; /* 0x00D056F8 */
    uint32_t *movement_scratch; /* 0x00BCD5E8 */
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC, speed at +0x20 */
    const uint8_t *tile_random; /* 0x00ACF85C */
    const PharaohServiceChoicesContext *choices;
    const PharaohSpeedScheduleContext *speed;
    const PharaohWalkerRoadTurnContext *road_turn;
    const PharaohWalkerMotionContext *motion;
    void *user_data;
    int32_t (*prepare_eax)(void *,int32_t,int32_t); /* 004BAA10, full return */
} PharaohServiceRoamContext;
void pharaoh_walker_service_roam_live(const PharaohServiceRoamContext *,int32_t,int32_t); /* 004B1EF0 */
#endif
