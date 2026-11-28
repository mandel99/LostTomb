#ifndef PHARAOH_RELIGION_GOD_EFFECTS_H
#define PHARAOH_RELIGION_GOD_EFFECTS_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/lifecycle.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/runtime/digital_sound_stream.h"
#include "pharaoh/ui/city_undo_live.h"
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
    uint8_t reserved_001[0x2];
    uint8_t size;
    uint8_t reserved_004[0x1];
    uint8_t house_size;
    int16_t x;
    int16_t y;
    uint8_t reserved_00a[0x2];
    int32_t grid_offset;
    int16_t type;
    int16_t subtype;
    int16_t loads_stored;
    uint8_t reserved_016[0x6];
    int16_t house_population;
    uint8_t reserved_01e[0x10];
    int16_t frog_walker_id;
    uint8_t reserved_030[0x4];
    uint8_t patrol_cycle;
    uint8_t reserved_035[0x5];
    int16_t next_part;
    uint8_t reserved_03c[0x18];
    uint8_t pyramid_variant;
    uint8_t pyramid_work_phase;
    uint8_t reserved_056[0x31];
    uint8_t house_is_sick;
    uint8_t reserved_088[0x39];
    uint8_t storage_slot;
    uint8_t reserved_0c2[0x26];
    int32_t plague_e8;
    uint8_t reserved_0ec[0x4];
    int32_t plague_state;
    uint8_t reserved_0f4[0x8];
    int32_t plague_fc;
    uint8_t reserved_100[0x8];
} PharaohGodEffectBuilding;
_Static_assert(sizeof(PharaohGodEffectBuilding) == 0x108 &&
    offsetof(PharaohGodEffectBuilding, state) == 0x0 &&
    offsetof(PharaohGodEffectBuilding, size) == 0x3 &&
    offsetof(PharaohGodEffectBuilding, house_size) == 0x5 &&
    offsetof(PharaohGodEffectBuilding, x) == 0x6 &&
    offsetof(PharaohGodEffectBuilding, y) == 0x8 &&
    offsetof(PharaohGodEffectBuilding, grid_offset) == 0xc &&
    offsetof(PharaohGodEffectBuilding, type) == 0x10 &&
    offsetof(PharaohGodEffectBuilding, subtype) == 0x12 &&
    offsetof(PharaohGodEffectBuilding, loads_stored) == 0x14 &&
    offsetof(PharaohGodEffectBuilding, house_population) == 0x1c &&
    offsetof(PharaohGodEffectBuilding, frog_walker_id) == 0x2e &&
    offsetof(PharaohGodEffectBuilding, patrol_cycle) == 0x34 &&
    offsetof(PharaohGodEffectBuilding, next_part) == 0x3a &&
    offsetof(PharaohGodEffectBuilding, pyramid_variant) == 0x54 &&
    offsetof(PharaohGodEffectBuilding, pyramid_work_phase) == 0x55 &&
    offsetof(PharaohGodEffectBuilding, house_is_sick) == 0x87 &&
    offsetof(PharaohGodEffectBuilding, storage_slot) == 0xc1 &&
    offsetof(PharaohGodEffectBuilding, plague_e8) == 0xe8 &&
    offsetof(PharaohGodEffectBuilding, plague_state) == 0xf0 &&
    offsetof(PharaohGodEffectBuilding, plague_fc) == 0xfc,
    "native PharaohGodEffectBuilding layout");

typedef struct PharaohGodEffectWalker {
    uint8_t reserved_000[0xa];
    uint8_t type;
    uint8_t reserved_00b[0x3];
    uint8_t state;
    uint8_t reserved_00f[0x15];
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
    offsetof(PharaohGodEffectWalker, type) == 0xa &&
    offsetof(PharaohGodEffectWalker, state) == 0xe &&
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
    uint8_t reserved_000[0x4860];
    int32_t storage_space[36];
    int32_t storage_stored[36];
    int32_t plague_walkers;
    uint8_t reserved_4984[0x54];
} PharaohGodEffectCity;
_Static_assert(sizeof(PharaohGodEffectCity) == 0x49d8 &&
    offsetof(PharaohGodEffectCity, storage_space) == 0x4860 &&
    offsetof(PharaohGodEffectCity, storage_stored) == 0x48f0 &&
    offsetof(PharaohGodEffectCity, plague_walkers) == 0x4980,
    "native PharaohGodEffectCity layout");

typedef struct PharaohGodFormation {
    uint8_t in_use;
    uint8_t reserved_001[0x5];
    int16_t building_id;
    int16_t walkers[16];
    uint8_t reserved_028[0x1a];
    uint8_t has_fort;
    uint8_t reserved_043[0x37];
    int16_t strength;
    uint8_t reserved_07c[0x14];
} PharaohGodFormation;
_Static_assert(sizeof(PharaohGodFormation) == 0x90 &&
    offsetof(PharaohGodFormation, in_use) == 0x0 &&
    offsetof(PharaohGodFormation, building_id) == 0x6 &&
    offsetof(PharaohGodFormation, walkers) == 0x8 &&
    offsetof(PharaohGodFormation, has_fort) == 0x42 &&
    offsetof(PharaohGodFormation, strength) == 0x7a,
    "native PharaohGodFormation layout");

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
    /* Curses and plagues (0x004C47A0 subtree). */
    PharaohLifecycleContext *lifecycle;       /* destroy-by-fire, sound, routing, message flag */
    PharaohGodFormation *formations;          /* 0x00BCB9C8 */
    PharaohCrtRandom *crt_random;
    const int32_t *building_count_total;      /* buildingCountTotal */
    const int32_t *industry_active_count;     /* 0x0078D64C */
    const PharaohCityUndoStorageContext *storage_deliver;
    const uint8_t *storage_slots;             /* 0x007900C0, stride 0xC4; WORD capacity at +0x2C+2*resource */
    PharaohDigitalSoundDeviceState *sound_device;
    const PharaohDigitalSoundStreamCloseOperations *sound_stream_operations;
    int32_t *ambient_override;                /* 0x00F55B94 */
    int32_t *hail_ticks;                      /* 0x0078D7A0 */
    int32_t *frog_plague_scratch;             /* 0x0078D7A8 */
    uint8_t *noncitizen_routing;
    const int32_t *map_origin;
    int32_t *plague_house, *plague_active;    /* 0x0070E12C/0x0070E138 */
    uint32_t *tile_images;                    /* mapImageGrid */
    const uint32_t *pile_image_first, *extended_pile_image_first, *empty_pile_image; /* 0x00F566BC/0x00F57204/0x00F566B4 */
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
uint32_t pharaoh_city_start_plague(PharaohGodEffectContext *c, uint8_t force);              /* 0x0042FCF0 */
int32_t pharaoh_seth_storage_curse(PharaohGodEffectContext *c);                             /* 0x004C3950 */
uint32_t pharaoh_seth_destroy_strongest_fort(PharaohGodEffectContext *c);                   /* 0x004C41B0 */
void pharaoh_destroy_best_houses(PharaohGodEffectContext *c);                               /* 0x004C45E0 */
void pharaoh_hailstorm(PharaohGodEffectContext *c);                                         /* 0x004E6ED0 */
void pharaoh_frog_plague(PharaohGodEffectContext *c, int32_t strength);                     /* 0x004E70B0 */
uint32_t pharaoh_ptah_major_curse(PharaohGodEffectContext *c);                              /* 0x004C3ED0 */
void pharaoh_ptah_minor_curse(PharaohGodEffectContext *c, int32_t destroy);                 /* 0x004C4020 */
void pharaoh_storage_remove_loads(PharaohGodEffectContext *c, int32_t building_id, int32_t loads); /* 0x0045B700 */

#endif
