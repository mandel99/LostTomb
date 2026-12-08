#ifndef PHARAOH_CRIMINAL_LIVE_H
#define PHARAOH_CRIMINAL_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"

/* Thief walker (Pharaoh.exe 0x00492770): waits beside its spawn point, walks to the
   building chosen by the criminal target search and steals a difficulty share of the
   mansion savings or the stored treasury funds. */
typedef struct PharaohThiefLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*find_target)(void *,int32_t); /* 0x00492650 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*refresh_money_values)(void *); /* 0x004684E0 */
    void (*post_warning)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const uint32_t *difficulty; /* 0x00E39080, index 0..4 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    int32_t *money_popup; /* 0x00E950DC */
    const int32_t *walk_image; /* 0x00F55DEC */
    const int32_t *death_image; /* 0x00F55DF4 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohThiefLive;
void pharaoh_walker_thief_action_live(const PharaohThiefLive *c); /* 0x00492770 */

/* Tomb robber walker (Pharaoh.exe 0x004930B0): lurks, walks to the entry tile of the
   monument picked by the robber target search and robs it; the kingdom rating drops
   by {2,4,6,8,10} (difficulty), halved for a monument still under construction. */
typedef struct PharaohTombRobberLive {
    void *user_data;
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    int32_t (*find_target)(void *,int32_t); /* 0x00492D20 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*change_kingdom)(void *,int32_t); /* 0x004E96C0 */
    void (*post_warning)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
    void (*consume_resource)(void *); /* 0x00492FC0 */
    void (*mausoleum_entry)(void *,int32_t,int32_t *,int32_t *); /* 0x004E0CC0 */
    void (*pyramid_entry)(void *,int32_t,int32_t *,int32_t *); /* 0x004F6420 */
    void (*small_tomb_entry)(void *,int32_t,int32_t *,int32_t *); /* 0x00545A30 */
    void (*medium_tomb_entry)(void *,int32_t,int32_t *,int32_t *); /* 0x00558F00 */
    void (*large_tomb_entry)(void *,int32_t,int32_t *,int32_t *); /* 0x00556230 */
    void (*grand_tomb_entry)(void *,int32_t,int32_t *,int32_t *); /* 0x0054F8A0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const uint32_t *difficulty; /* 0x00E39080, index 0..4 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *walk_image; /* 0x00F5712C */
    const int32_t *death_image; /* 0x00F57134 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohRandomGeneratorContext random; /* values 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohTombRobberLive;
void pharaoh_walker_tomb_robber_action_live(const PharaohTombRobberLive *c); /* 0x004930B0 */
#endif
