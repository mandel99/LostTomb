#ifndef PHARAOH_MONUMENTS_MONUMENT_WORK_SPOTS_H
#define PHARAOH_MONUMENTS_MONUMENT_WORK_SPOTS_H

#include "pharaoh/monuments/stages.h"
#include "pharaoh/rendering/monument_spot_animation.h"

#include <stdint.h>

typedef struct PharaohMonumentWorkEntry {
    int32_t stage;
    int32_t walker_type;
    PharaohMonumentSpotAnimation *spot;
    int32_t reserved;
} PharaohMonumentWorkEntry;

typedef struct PharaohMonumentWorkSpotContext {
    PharaohMonumentStageContext *stage_context;
    PharaohWalkerQueryRecord *walkers;
    PharaohMonumentWorkEntry *entries;
    int32_t entry_count;
    void *monument_object;
    const PharaohMonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t script_count;
    PharaohCrtRandom *random; /* 0x00604950 */
} PharaohMonumentWorkSpotContext;

void pharaoh_sun_temple_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id);
void pharaoh_sun_temple_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action);
void pharaoh_library_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id);
void pharaoh_library_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action);
void pharaoh_caesareum_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id);
void pharaoh_caesareum_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action);
void pharaoh_lighthouse_check_stage_done(
    PharaohMonumentWorkSpotContext *context, int32_t building_id);
void pharaoh_lighthouse_walker_work_tick_spot(
    PharaohMonumentWorkSpotContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action);

#endif
