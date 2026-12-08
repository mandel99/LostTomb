#ifndef PHARAOH_CROSS_COUNTRY_ROAMERS_LIVE_H
#define PHARAOH_CROSS_COUNTRY_ROAMERS_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Roamers that leave their building across country to a road tile, roam the
   streets and cross country back: tax collector (Pharaoh.exe 0x0048C2B0) and
   architect (0x0048C6A0). */
typedef struct PharaohCrossCountryRoamerLive {
    void *user_data;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*road_within)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0047FE60 */
    void (*cross_country_setup)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B4220 */
    int32_t (*cross_country_advance)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    void (*patrol_target)(void *,int32_t); /* 0x004B1DF0 */
    void (*roam_ticks)(void *,int32_t,int32_t); /* 0x004B1EF0 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohCrossCountryRoamerLive;
void pharaoh_walker_tax_collector_action_live(const PharaohCrossCountryRoamerLive *c); /* 0x0048C2B0, type 7 */
void pharaoh_walker_architect_action_live(const PharaohCrossCountryRoamerLive *c); /* 0x0048C6A0, type 8 */
#endif
