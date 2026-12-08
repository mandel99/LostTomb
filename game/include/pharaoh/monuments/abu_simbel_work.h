#ifndef PHARAOH_MONUMENTS_ABU_SIMBEL_WORK_H
#define PHARAOH_MONUMENTS_ABU_SIMBEL_WORK_H

#include "pharaoh/monuments/stages.h"
#include "pharaoh/rendering/monument_spot_animation.h"

#include <stdint.h>

enum { PHARAOH_ABU_SIMBEL_WORK_SPOT_COUNT = 56 };

typedef struct PharaohAbuSimbelWorkEntry {
    int32_t stage;
    int32_t walker_type;
    PharaohMonumentSpotAnimation *spot;
    int32_t reserved;
} PharaohAbuSimbelWorkEntry;

typedef struct PharaohAbuSimbelWorkContext {
    PharaohMonumentStageContext *stage_context;
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    void *monument_object; /* 0x006DE650 */
    PharaohAbuSimbelWorkEntry *entries; /* 0x005A8140, 56 rows of 16 bytes */
    const PharaohMonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t script_count;
    PharaohCrtRandom *random; /* 0x00604950 */
} PharaohAbuSimbelWorkContext;

void pharaoh_abu_simbel_check_stage_done(
    PharaohAbuSimbelWorkContext *context, int32_t building_id,
    int32_t descriptor_index);
void pharaoh_abu_simbel_walker_work_tick_spot(
    PharaohAbuSimbelWorkContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action);
void pharaoh_abu_simbel_walker_work_tick(
    PharaohAbuSimbelWorkContext *context, int32_t building_id,
    int32_t walker_id, uint8_t done_action);

#endif
