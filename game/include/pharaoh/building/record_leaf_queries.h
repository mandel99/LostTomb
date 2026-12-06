#ifndef PHARAOH_BUILDING_RECORD_LEAF_QUERIES_H
#define PHARAOH_BUILDING_RECORD_LEAF_QUERIES_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/simulation/culture_ratings.h"
#include "pharaoh/core/dynamic_queue_growth.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/scenario/scenario_init_custom.h"

typedef struct PharaohBuildingKingdomBindings {
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const PharaohBuildingTypeRecord *types; /* 0x007999D8 */
    int32_t *kingdom_rating; /* 0x00EA5B48 + player*0x49D8 */
} PharaohBuildingKingdomBindings;
typedef struct PharaohWalkerQueueBindings {
    const PharaohBuildingQueueSelectorRecord *buildings; /* 0x007999D8 */
    const uint8_t *walkers; /* 0x00BCD5F8, stride 0x184, action byte at 0x38 */
    PharaohDynamicQueueSlot *queues; /* 0x009783A4 */
    const PharaohHistoryMemory *memory; /* [scratch] only the queue push receives it */
} PharaohWalkerQueueBindings;
typedef struct PharaohBuildingCaptionBindings {
    const uint8_t *buildings; /* 0x007999D8, stride 0x108 */
    PharaohTextSelection *text; /* 0x00E20764 */
} PharaohBuildingCaptionBindings;
typedef struct PharaohBuildingFileBindings {
    const char *mode; /* 0x0057C280 */
    void *(*open)(const char *,const char *); /* 0x00561A0A */
    uint32_t (*transfer)(void *,uint32_t,uint32_t,void *); /* 0x00561F5F */
    int32_t (*close)(void *); /* 0x00561994 */
} PharaohBuildingFileBindings;

/* 0x004C5300 */
void pharaoh_building_update_kingdom_group(const PharaohBuildingKingdomBindings *c);
/* 0x004A4340 */
uint8_t pharaoh_walker_enqueue_for_building(const PharaohWalkerQueueBindings *c,int32_t walker_id,int32_t building_id);
/* 0x004CA6D0 */
void pharaoh_building_select_value_caption(const PharaohBuildingCaptionBindings *c,int32_t building_id);
/* 0x004C58D0 */
uint8_t pharaoh_building_file_transfer_record(const PharaohBuildingFileBindings *c,void *record,const char *path);
#endif
