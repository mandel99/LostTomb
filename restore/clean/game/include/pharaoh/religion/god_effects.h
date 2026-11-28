#ifndef PHARAOH_RELIGION_GOD_EFFECTS_H
#define PHARAOH_RELIGION_GOD_EFFECTS_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/building_access_queries.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/monuments/progress_reports.h"
#include "pharaoh/population/migration.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/walker/create.h"

/* Typed views of native records (generated; offsets checked with tools/disasm.py). */
typedef struct PharaohGodEffectBuilding {
    uint8_t state;
    uint8_t reserved_001[0x5];
    int16_t x;
    int16_t y;
    uint8_t reserved_00a[0x2];
    int32_t grid_offset;
    int16_t type;
    uint8_t reserved_012[0xa];
    int16_t house_population;
    uint8_t reserved_01e[0x10];
    int16_t frog_walker_id;
    uint8_t reserved_030[0x4];
    uint8_t patrol_cycle;
    uint8_t reserved_035[0x1f];
    uint8_t pyramid_variant;
    uint8_t pyramid_work_phase;
    uint8_t reserved_056[0x31];
    uint8_t house_is_sick;
    uint8_t reserved_088[0x60];
    int32_t plague_e8;
    uint8_t reserved_0ec[0x4];
    int32_t plague_state;
    uint8_t reserved_0f4[0x8];
    int32_t plague_fc;
    uint8_t reserved_100[0x8];
} PharaohGodEffectBuilding;
_Static_assert(sizeof(PharaohGodEffectBuilding) == 0x108 &&
    offsetof(PharaohGodEffectBuilding, state) == 0x0 &&
    offsetof(PharaohGodEffectBuilding, x) == 0x6 &&
    offsetof(PharaohGodEffectBuilding, y) == 0x8 &&
    offsetof(PharaohGodEffectBuilding, grid_offset) == 0xc &&
    offsetof(PharaohGodEffectBuilding, type) == 0x10 &&
    offsetof(PharaohGodEffectBuilding, house_population) == 0x1c &&
    offsetof(PharaohGodEffectBuilding, frog_walker_id) == 0x2e &&
    offsetof(PharaohGodEffectBuilding, patrol_cycle) == 0x34 &&
    offsetof(PharaohGodEffectBuilding, pyramid_variant) == 0x54 &&
    offsetof(PharaohGodEffectBuilding, pyramid_work_phase) == 0x55 &&
    offsetof(PharaohGodEffectBuilding, house_is_sick) == 0x87 &&
    offsetof(PharaohGodEffectBuilding, plague_e8) == 0xe8 &&
    offsetof(PharaohGodEffectBuilding, plague_state) == 0xf0 &&
    offsetof(PharaohGodEffectBuilding, plague_fc) == 0xfc,
    "native PharaohGodEffectBuilding layout");

typedef struct PharaohGodEffectWalker {
    uint8_t reserved_000[0x24];
    int16_t destination_x;
    int16_t destination_y;
    uint8_t reserved_028[0xe];
    int16_t wait_ticks;
    uint8_t action_state;
    uint8_t native_39;
    uint8_t reserved_03a[0xc];
    uint8_t no_destination;
    uint8_t reserved_047[0x1];
    uint8_t native_48;
    uint8_t native_49;
    uint8_t reserved_04a[0x10];
    int16_t home_building;
    int16_t target_building;
    uint8_t reserved_05e[0x6];
    uint8_t native_64;
    uint8_t reserved_065[0xd];
    uint8_t native_72;
    uint8_t reserved_073[0x111];
} PharaohGodEffectWalker;
_Static_assert(sizeof(PharaohGodEffectWalker) == 0x184 &&
    offsetof(PharaohGodEffectWalker, destination_x) == 0x24 &&
    offsetof(PharaohGodEffectWalker, destination_y) == 0x26 &&
    offsetof(PharaohGodEffectWalker, wait_ticks) == 0x36 &&
    offsetof(PharaohGodEffectWalker, action_state) == 0x38 &&
    offsetof(PharaohGodEffectWalker, native_39) == 0x39 &&
    offsetof(PharaohGodEffectWalker, no_destination) == 0x46 &&
    offsetof(PharaohGodEffectWalker, native_48) == 0x48 &&
    offsetof(PharaohGodEffectWalker, native_49) == 0x49 &&
    offsetof(PharaohGodEffectWalker, home_building) == 0x5a &&
    offsetof(PharaohGodEffectWalker, target_building) == 0x5c &&
    offsetof(PharaohGodEffectWalker, native_64) == 0x64 &&
    offsetof(PharaohGodEffectWalker, native_72) == 0x72,
    "native PharaohGodEffectWalker layout");

typedef struct PharaohGodEffectCity {
    uint8_t reserved_000[0x4980];
    int32_t plague_walkers;
    uint8_t reserved_4984[0x54];
} PharaohGodEffectCity;
_Static_assert(sizeof(PharaohGodEffectCity) == 0x49d8 &&
    offsetof(PharaohGodEffectCity, plague_walkers) == 0x4980,
    "native PharaohGodEffectCity layout");

typedef struct PharaohGodEffectContext {
    PharaohGodEffectBuilding *buildings;
    const int32_t *highest_building_id;
    PharaohGodEffectWalker *walkers;          /* same storage as walker_create->walkers */
    PharaohGodEffectCity *cities;
    const uint32_t *current_player;
    PharaohMigrationContext *migration;       /* census change 0x004E90F0 */
    const PharaohTutorialCompletionContext *tutorial;
    PharaohWalkerCreateContext *walker_create;
    const PharaohRandomGeneratorContext *random;
    const PharaohRoadAccessMap *road_map;
    const PharaohMapRingActorSearch *ring_search;
    const int32_t *map_width, *map_height;    /* 0x00BCA2D0/0x00BCA2D4 */
    void (*debug_output)(void *user_data, const char *text); /* OutputDebugStringA */
    void *debug_user_data;
    /* Pyramid queries. */
    const uint8_t *pyramid_scenario;          /* 0x00E38EC3 */
    PharaohPyramidSummaryContext *pyramid_summary;
    uint32_t pyramid_style;
    const int32_t *regular_part_counts, *style_five_part_counts;
    int32_t *frontier_parts, *frontier_count; /* 0x00EAAF58 count */
    const int32_t *complex_temple_by_variant;
    const int32_t *variant_entry_offsets;     /* 0x005F5D08 */
    const int32_t *grid_start;                /* 0x00BCA2D8 */
    PharaohMapSurfaceContext *surface;
    const int32_t *segment_blocked;           /* 0x00EAAE90 */
} PharaohGodEffectContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_house_plague_clear(PharaohGodEffectContext *c, int32_t building_id);          /* 0x0042FB30 */
uint32_t pharaoh_house_plague_spawn(PharaohGodEffectContext *c, int32_t building_id);      /* 0x0042FE90 */
void pharaoh_walker_patrol_set_target(PharaohGodEffectContext *c, int32_t walker_id);      /* 0x004B1DF0 */
void pharaoh_frog_try_spawn(PharaohGodEffectContext *c, int32_t building_id);              /* 0x004E7300 */
void pharaoh_frog_spawn(PharaohGodEffectContext *c, int32_t building_id, int32_t x, int32_t y); /* 0x004E7410 */
int32_t pharaoh_frog_find_water(PharaohGodEffectContext *c, int32_t building_id,
    int32_t *x, int32_t *y);                                                               /* 0x004E75A0 */
int32_t pharaoh_pyramid_progress_band(PharaohGodEffectContext *c);                          /* 0x004F5340 */
int32_t pharaoh_pyramid_ready_for_completion(PharaohGodEffectContext *c, int32_t building_id); /* 0x004F53D0 */

#endif
