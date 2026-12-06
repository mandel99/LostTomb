#ifndef PHARAOH_POPULATION_PLAYER_CENSUS_LIVE_H
#define PHARAOH_POPULATION_PLAYER_CENSUS_LIVE_H
#include <stdint.h>
#include "pharaoh/runtime/game_file_upgrade.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/population/age_counts.h"
typedef struct PharaohPlayerCensusLive {
    PharaohUpgradePlayerRecord *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    /* players[i].bytes+0x25C4 of players 0 and 1 */
    int16_t *people_at_age[2];      /* 0x00EA3E34 0x00EA880C */
    const uint32_t *random_pool;    /* 0x00D3B1C8 */
    const int32_t *random_pool_index; /* 0x00D3B1C4 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
} PharaohPlayerCensusLive;
/* 0x004E91E0 */
void pharaoh_population_add_displaced_to_census(const PharaohPlayerCensusLive *c,int32_t player,int32_t people);
/* 0x004E8EC0; provisional name, thresholds are native */
int32_t pharaoh_population_ratio_penalty(const PharaohPlayerCensusLive *c);
/* 0x004E8DB0 */
void pharaoh_population_update_house_native_e4(const PharaohPlayerCensusLive *c);
#endif
