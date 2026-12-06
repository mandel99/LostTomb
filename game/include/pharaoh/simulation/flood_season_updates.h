#ifndef PHARAOH_SIMULATION_FLOOD_SEASON_UPDATES_H
#define PHARAOH_SIMULATION_FLOOD_SEASON_UPDATES_H
#include "pharaoh/simulation/flood_canals.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/runtime/crt_eh_vector.h"
typedef struct PharaohFloodSeasonContext {
    PharaohFloodWorld *world; /* 0x00D05720 */
    PharaohFloodplainSettings *settings; /* world +0x32C40, 0x00D38360 */
    const PharaohFloodPlayer *players; /* 0x00EA1870 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohRandomGeneratorContext *random;
    PharaohCrtRandom *crt_random; /* 0x00604950 */
} PharaohFloodSeasonContext;
void pharaoh_floodplain_settings_begin_season(const PharaohFloodSeasonContext *c); /* 0x004BD550 */
void pharaoh_floods_begin_season(const PharaohFloodSeasonContext *c); /* 0x004BE490 */
void FloodManagerDecreaseNextFloodQuality(const PharaohFloodSeasonContext *c); /* 0x004BED00 */
void FloodManagerIncreaseNextFloodQuality(const PharaohFloodSeasonContext *c); /* 0x004BED40 */

typedef struct PharaohFloodListAdvanceOperations {
    void *user_data;
    void (*process)(void *, PharaohFloodList *, uint32_t mode, uint32_t percent,
        uint8_t all); /* 0x004BD850 */
} PharaohFloodListAdvanceOperations;
void pharaoh_flood_list_advance_recede_pass(PharaohFloodList *list,
    const PharaohFloodListAdvanceOperations *o); /* 0x004BE0D0 */

typedef struct PharaohFloodWorldInitContext {
    PharaohFloodWorld *world; /* 0x00D05720 */
    PharaohFloodplainSettings *settings; /* world +0x32C40 */
    const PharaohCrtEhVectorHost *vector;
    void *element_context;
    PharaohCrtElementCallback destroy; /* 0x004BD660 (SEH-aware adapter) */
} PharaohFloodWorldInitContext;
PharaohFloodWorld *pharaoh_flood_world_construct(const PharaohFloodWorldInitContext *c); /* 0x004BD2D0 */
PharaohFloodWorld *pharaoh_flood_world_initialize_global(const PharaohFloodWorldInitContext *c); /* 0x004BD280 */
#endif
