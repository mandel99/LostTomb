#ifndef PHARAOH_BUILDING_WORK_CAMP_H
#define PHARAOH_BUILDING_WORK_CAMP_H

#include <stdint.h>

#include "pharaoh/city/labor.h"
#include "pharaoh/religion/god_effects.h"
#include "pharaoh/simulation/flood_canals.h"
#include "pharaoh/simulation/industry_queries.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohWorkCampContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    PharaohWalkerCreateContext *walker_create;
    PharaohRoadAccessContext *road_access;     /* result_x/result_y = 0x00D3B4E4/0x00D3B4E0 */
    const PharaohIndustryQueryContext *industry;
    PharaohGodEffectContext *patrol;           /* 0x004B1DF0 */
    const PharaohLaborBuildingModel *models;   /* 0x00705EB8, stride 40 */
    const PharaohFloodPlayer *players;         /* 0x00EA1870 */
    const uint32_t *current_player;
} PharaohWorkCampContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_work_camp_spawn_floodplain_walker(PharaohWorkCampContext *c, int32_t building_id); /* 0x00467220 */
void pharaoh_work_camp_spawn_laborers(PharaohWorkCampContext *c, int32_t building_id);          /* 0x004BED70 */

#endif
