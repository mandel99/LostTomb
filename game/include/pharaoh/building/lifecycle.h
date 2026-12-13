#ifndef PHARAOH_BUILDING_LIFECYCLE_H
#define PHARAOH_BUILDING_LIFECYCLE_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/allocation.h"
#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/runtime/sound_effect_request.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/ui/city_message_publish.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/core/ring_queue.h"
#include "pharaoh/map/building_tiles.h"
#include "pharaoh/map/ferry_routing.h"
#include "pharaoh/map/native_leaf_queries.h"
#include "pharaoh/map/surface_queries.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/map/road_access.h"
#include "pharaoh/monuments/tile_removal.h"
#include "pharaoh/population/house_consumption.h"
#include "pharaoh/scenario/scene_assets.h"
#include "pharaoh/scenario/scene_routing.h"
#include "pharaoh/simulation/industry_queries.h"
#include "pharaoh/ui/city_undo_live.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/tile_chain.h"

/* Typed views of native records (generated from verified instruction offsets). */
typedef struct PharaohLifecycleBuilding {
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
    uint8_t reserved_014[0x8];
    int16_t house_population;
    uint8_t reserved_01e[0x2];
    int16_t distance_from_entry;
    uint8_t reserved_022[0x8];
    int16_t walker_id;
    int16_t walker_id2;
    int16_t immigrant_walker_id;
    int16_t walker_id4;
    uint8_t reserved_032[0x3];
    uint8_t has_water_access;
    uint8_t reserved_036[0x2];
    int16_t monument_link;
    int16_t next_part;
    int16_t stock;
    uint8_t reserved_03e[0x1];
    uint8_t has_well_access;
    uint8_t reserved_040[0x3];
    uint8_t native_43;
    uint8_t has_road_access;
    uint8_t reserved_045[0x1];
    int16_t damage_risk;
    int16_t fire_risk;
    uint16_t ruin_timer;
    uint8_t fire_proof;
    uint8_t ruin_seed;
    uint8_t reserved_04e[0x2];
    int16_t formation_id;
    uint8_t reserved_052[0x25];
    uint8_t has_fountain;
    uint8_t reserved_078[0xc];
    uint8_t reserved_084[0x1a];
    int16_t supply_9e[3];
    uint8_t reserved_0a4[0x2];
    uint8_t recruit_count;
    uint8_t reserved_0a7[0x3];
    uint8_t orientation;
    uint8_t reserved_0ab[0x3];
    int16_t worker_slots[3];
    int16_t runtime_value_b4; /* boat or farm laborer id */
    int16_t walker_id_b6;
    uint8_t reserved_0b8[0x5];
    uint8_t fire_origin;
    uint8_t reserved_0be[0x3];
    uint8_t storage_slot;
    uint8_t reserved_0c2[0x2];
    int32_t linked_ferry;
    uint8_t reserved_0c8[0x2];
    uint8_t ferry_slot;
    uint8_t dock_queue_id;
    int16_t second_stock;
    int16_t second_resource;
    uint8_t reserved_0d0[0x34];
    int16_t carts_pending;
    int16_t carts_matching;
} PharaohLifecycleBuilding;
_Static_assert(sizeof(PharaohLifecycleBuilding) == 0x108 &&
    offsetof(PharaohLifecycleBuilding, state) == 0x0 &&
    offsetof(PharaohLifecycleBuilding, size) == 0x3 &&
    offsetof(PharaohLifecycleBuilding, house_size) == 0x5 &&
    offsetof(PharaohLifecycleBuilding, x) == 0x6 &&
    offsetof(PharaohLifecycleBuilding, y) == 0x8 &&
    offsetof(PharaohLifecycleBuilding, grid_offset) == 0xc &&
    offsetof(PharaohLifecycleBuilding, type) == 0x10 &&
    offsetof(PharaohLifecycleBuilding, subtype) == 0x12 &&
    offsetof(PharaohLifecycleBuilding, house_population) == 0x1c &&
    offsetof(PharaohLifecycleBuilding, distance_from_entry) == 0x20 &&
    offsetof(PharaohLifecycleBuilding, walker_id) == 0x2a &&
    offsetof(PharaohLifecycleBuilding, walker_id2) == 0x2c &&
    offsetof(PharaohLifecycleBuilding, immigrant_walker_id) == 0x2e &&
    offsetof(PharaohLifecycleBuilding, walker_id4) == 0x30 &&
    offsetof(PharaohLifecycleBuilding, has_water_access) == 0x35 &&
    offsetof(PharaohLifecycleBuilding, monument_link) == 0x38 &&
    offsetof(PharaohLifecycleBuilding, next_part) == 0x3a &&
    offsetof(PharaohLifecycleBuilding, stock) == 0x3c &&
    offsetof(PharaohLifecycleBuilding, has_well_access) == 0x3f &&
    offsetof(PharaohLifecycleBuilding, native_43) == 0x43 &&
    offsetof(PharaohLifecycleBuilding, has_road_access) == 0x44 &&
    offsetof(PharaohLifecycleBuilding, damage_risk) == 0x46 &&
    offsetof(PharaohLifecycleBuilding, fire_risk) == 0x48 &&
    offsetof(PharaohLifecycleBuilding, ruin_timer) == 0x4a &&
    offsetof(PharaohLifecycleBuilding, fire_proof) == 0x4c &&
    offsetof(PharaohLifecycleBuilding, ruin_seed) == 0x4d &&
    offsetof(PharaohLifecycleBuilding, formation_id) == 0x50 &&
    offsetof(PharaohLifecycleBuilding, has_fountain) == 0x77 &&
    offsetof(PharaohLifecycleBuilding, runtime_value_b4) == 0xb4 &&
    offsetof(PharaohLifecycleBuilding, supply_9e) == 0x9e &&
    offsetof(PharaohLifecycleBuilding, recruit_count) == 0xa6 &&
    offsetof(PharaohLifecycleBuilding, orientation) == 0xaa &&
    offsetof(PharaohLifecycleBuilding, worker_slots) == 0xae &&
    offsetof(PharaohLifecycleBuilding, walker_id_b6) == 0xb6 &&
    offsetof(PharaohLifecycleBuilding, fire_origin) == 0xbd &&
    offsetof(PharaohLifecycleBuilding, storage_slot) == 0xc1 &&
    offsetof(PharaohLifecycleBuilding, linked_ferry) == 0xc4 &&
    offsetof(PharaohLifecycleBuilding, ferry_slot) == 0xca &&
    offsetof(PharaohLifecycleBuilding, dock_queue_id) == 0xcb &&
    offsetof(PharaohLifecycleBuilding, second_stock) == 0xcc &&
    offsetof(PharaohLifecycleBuilding, second_resource) == 0xce &&
    offsetof(PharaohLifecycleBuilding, carts_pending) == 0x104 &&
    offsetof(PharaohLifecycleBuilding, carts_matching) == 0x106,
    "native PharaohLifecycleBuilding layout");

typedef struct PharaohLifecycleWalker {
    uint8_t reserved_000[0xa];
    uint8_t type;
    uint8_t resource;
    uint8_t reserved_00c[0x18];
    int16_t destination_x;
    int16_t destination_y;
    uint8_t reserved_028[0x22];
    int16_t cross_x;
    int16_t cross_y;
    uint8_t reserved_04e[0xb];
    uint8_t cross_axis;
    int16_t home_building;
    int16_t immigrant_home;
    int16_t destination_building;
    uint8_t reserved_060[0xe];
    uint8_t route_slot;
    uint8_t reserved_06f[0x5];
    int16_t cargo;
    uint8_t reserved_076[0x1c];
    uint8_t formation_slot;
    uint8_t reserved_093[0x89];
    int32_t boat_slot;
    uint8_t reserved_120[0x3c];
    uint32_t cross_short;
    uint8_t reserved_160[0x24];
} PharaohLifecycleWalker;
_Static_assert(sizeof(PharaohLifecycleWalker) == 0x184 &&
    offsetof(PharaohLifecycleWalker, type) == 0xa &&
    offsetof(PharaohLifecycleWalker, resource) == 0xb &&
    offsetof(PharaohLifecycleWalker, destination_x) == 0x24 &&
    offsetof(PharaohLifecycleWalker, destination_y) == 0x26 &&
    offsetof(PharaohLifecycleWalker, cross_x) == 0x4a &&
    offsetof(PharaohLifecycleWalker, cross_y) == 0x4c &&
    offsetof(PharaohLifecycleWalker, cross_axis) == 0x59 &&
    offsetof(PharaohLifecycleWalker, home_building) == 0x5a &&
    offsetof(PharaohLifecycleWalker, immigrant_home) == 0x5c &&
    offsetof(PharaohLifecycleWalker, destination_building) == 0x5e &&
    offsetof(PharaohLifecycleWalker, route_slot) == 0x6e &&
    offsetof(PharaohLifecycleWalker, cargo) == 0x74 &&
    offsetof(PharaohLifecycleWalker, formation_slot) == 0x92 &&
    offsetof(PharaohLifecycleWalker, boat_slot) == 0x11c &&
    offsetof(PharaohLifecycleWalker, cross_short) == 0x15c,
    "native PharaohLifecycleWalker layout");

typedef struct PharaohLifecycleCity {
    uint8_t reserved_000[0x24];
    int32_t population;
    uint8_t reserved_028[0x259c];
    int16_t people_at_age[100];
    uint8_t reserved_268c[0x58];
    int32_t homeless_removed;
    uint8_t reserved_26e8[0xa0];
    int16_t palace_x;
    int16_t palace_y;
    int32_t palace_grid_offset;
    uint8_t reserved_2790[0x14d4];
    int32_t workshop_stock[27];
    uint8_t reserved_3cd0[0x34];
    int32_t workshop_space[27];
    uint8_t reserved_3d70[0x5ca];
    int16_t sphinx_stage;
    uint8_t reserved_433c[0xd8];
    int32_t fire_risk_total_4414;
    int32_t damage_risk_total_4418;
    uint8_t reserved_441c[0x5c];
    int16_t temple_complex_enabled;
    uint8_t reserved_447a[0xc];
    int16_t palace_placed;
    uint8_t reserved_4488[0x2];
    int16_t temple_complex_upgrades;
    uint8_t reserved_448c[0x18];
    int16_t mansion_x;
    int16_t mansion_y;
    int32_t mansion_grid;
    uint8_t reserved_44ac[0x4];
    int32_t mansion_id;
    uint8_t reserved_44b4[0x140];
    int16_t senate_x;
    int16_t senate_y;
    int32_t senate_grid;
    uint8_t reserved_45fc[0x4];
    int32_t senate_id;
    uint8_t reserved_4604[0x90];
    int32_t rescued_count;
    uint8_t reserved_4698[0x4];
    int32_t highest_population;
    uint8_t reserved_46a0[0x8c];
    int32_t palace_id;
    int32_t monument_state[3];
    int32_t monument_ids[3];
    uint8_t reserved_4748[0x58];
    int32_t festival_square_x;
    int32_t festival_square_y;
    uint8_t reserved_47a8[0x6c];
    int16_t festival_square_placed;
    uint8_t reserved_4816[0x16a];
    int32_t priests_out;
    uint8_t reserved_4984[0x18];
    int32_t dock_id;
    int32_t boats_out;
    uint8_t reserved_49a4[0x2c];
    int32_t shipyard_id;
    int32_t sphinx_stage_before_delete;
} PharaohLifecycleCity;
_Static_assert(sizeof(PharaohLifecycleCity) == 0x49d8 &&
    offsetof(PharaohLifecycleCity, population) == 0x24 &&
    offsetof(PharaohLifecycleCity, people_at_age) == 0x25c4 &&
    offsetof(PharaohLifecycleCity, homeless_removed) == 0x26e4 &&
    offsetof(PharaohLifecycleCity, palace_x) == 0x2788 &&
    offsetof(PharaohLifecycleCity, palace_y) == 0x278a &&
    offsetof(PharaohLifecycleCity, palace_grid_offset) == 0x278c &&
    offsetof(PharaohLifecycleCity, workshop_stock) == 0x3c64 &&
    offsetof(PharaohLifecycleCity, workshop_space) == 0x3d04 &&
    offsetof(PharaohLifecycleCity, sphinx_stage) == 0x433a &&
    offsetof(PharaohLifecycleCity, fire_risk_total_4414) == 0x4414 &&
    offsetof(PharaohLifecycleCity, damage_risk_total_4418) == 0x4418 &&
    offsetof(PharaohLifecycleCity, temple_complex_enabled) == 0x4478 &&
    offsetof(PharaohLifecycleCity, palace_placed) == 0x4486 &&
    offsetof(PharaohLifecycleCity, temple_complex_upgrades) == 0x448a &&
    offsetof(PharaohLifecycleCity, mansion_x) == 0x44a4 &&
    offsetof(PharaohLifecycleCity, mansion_y) == 0x44a6 &&
    offsetof(PharaohLifecycleCity, mansion_grid) == 0x44a8 &&
    offsetof(PharaohLifecycleCity, mansion_id) == 0x44b0 &&
    offsetof(PharaohLifecycleCity, senate_x) == 0x45f4 &&
    offsetof(PharaohLifecycleCity, senate_y) == 0x45f6 &&
    offsetof(PharaohLifecycleCity, senate_grid) == 0x45f8 &&
    offsetof(PharaohLifecycleCity, senate_id) == 0x4600 &&
    offsetof(PharaohLifecycleCity, rescued_count) == 0x4694 &&
    offsetof(PharaohLifecycleCity, highest_population) == 0x469c &&
    offsetof(PharaohLifecycleCity, palace_id) == 0x472c &&
    offsetof(PharaohLifecycleCity, monument_state) == 0x4730 &&
    offsetof(PharaohLifecycleCity, monument_ids) == 0x473c &&
    offsetof(PharaohLifecycleCity, festival_square_x) == 0x47a0 &&
    offsetof(PharaohLifecycleCity, festival_square_y) == 0x47a4 &&
    offsetof(PharaohLifecycleCity, festival_square_placed) == 0x4814 &&
    offsetof(PharaohLifecycleCity, priests_out) == 0x4980 &&
    offsetof(PharaohLifecycleCity, dock_id) == 0x499c &&
    offsetof(PharaohLifecycleCity, boats_out) == 0x49a0 &&
    offsetof(PharaohLifecycleCity, shipyard_id) == 0x49d0 &&
    offsetof(PharaohLifecycleCity, sphinx_stage_before_delete) == 0x49d4,
    "native PharaohLifecycleCity layout");

typedef struct PharaohLifecycleRoute { /* 0x0077DE00, stride 0x6A */
    uint8_t reserved_00[0x54];
    int16_t trader_active;
    uint8_t reserved_56[4];
    int16_t trader_walkers[3];
    uint8_t reserved_60[0x6a - 0x60];
} PharaohLifecycleRoute;
_Static_assert(sizeof(PharaohLifecycleRoute) == 0x6a &&
    offsetof(PharaohLifecycleRoute, trader_walkers) == 0x5a, "native route layout");

typedef struct PharaohLifecycleFormation { /* 0x00BCB9C8, stride 0x90 */
    uint8_t in_use;
    uint8_t reserved_01[0x3f];
    int16_t walker_slot_40;
    uint8_t reserved_42[0x84 - 0x42];
    int32_t mounted_walker;
    uint8_t reserved_88[8];
} PharaohLifecycleFormation;
_Static_assert(sizeof(PharaohLifecycleFormation) == 0x90 &&
    offsetof(PharaohLifecycleFormation, walker_slot_40) == 0x40 &&
    offsetof(PharaohLifecycleFormation, mounted_walker) == 0x84, "native formation layout");

typedef struct PharaohLifecycleSlot2c { uint8_t active; uint8_t reserved[0x2b]; } PharaohLifecycleSlot2c;
typedef struct PharaohLifecycleSlotC4 { uint8_t active; uint8_t reserved[0xc3]; } PharaohLifecycleSlotC4;
typedef struct PharaohLifecycleSlotE0 { int32_t active; uint8_t reserved[0xdc]; } PharaohLifecycleSlotE0;

/* One 13x13 footprint mask cell of the 0x005DF9B0 table (stride 20). */
typedef struct PharaohLifecycleMaskCell { int32_t used; uint8_t reserved[16]; } PharaohLifecycleMaskCell;

typedef struct PharaohLifecycleGrids {
    uint32_t *terrain;          /* 0x00AF598C */
    int16_t *building_ids;      /* 0x00B4E6FC */
    uint8_t *footprint;         /* 0x00B285CC */
    uint8_t *edge;              /* 0x00B67D1C */
    uint32_t *images;           /* 0x00B7482C */
    uint8_t *building_types;    /* 0x00A9010C */
    int16_t *grid_a9cc1c;       /* 0x00A9CC1C */
    uint8_t *grid_adc36c;       /* 0x00ADC36C */
    uint8_t *grid_ae8e7c;       /* 0x00AE8E7C */
    const uint8_t *random;      /* 0x00ACF85C */
    const int32_t *grid_start;  /* 0x00BCA2D8 */
    const uint32_t *land_image_base; /* 0x00F56B54 */
    const int32_t (*corner_offsets)[2]; /* 0x005E00CC, by orientation / 2 */
    const PharaohLifecycleMaskCell *mask; /* 0x005DF9B0, 13x13 */
} PharaohLifecycleGrids;

typedef void (*PharaohHouseEvolveFunction)(void *user_data);

typedef struct PharaohLifecyclePartRect { int32_t size, offset_a, offset_b, reserved; } PharaohLifecyclePartRect;
typedef struct PharaohLifecycleTileRow { int32_t offsets[6][2]; } PharaohLifecycleTileRow;
typedef struct PharaohLifecycleDustOffset { int16_t dx, reserved_2, dy, reserved_6; } PharaohLifecycleDustOffset;
typedef struct PharaohLifecycleDustFlag { uint8_t direction, reserved[3]; } PharaohLifecycleDustFlag;

/* The part records 0x004525F0 reaches through the monument objects' +0x54. */
typedef struct PharaohLifecycleMonumentParts {
    const PharaohMonumentPartDesc *library;    /* 0x006FD62C */
    const PharaohMonumentPartDesc *abu_simbel; /* 0x006DE6A4 */
    const PharaohMonumentPartDesc *caesareum;  /* 0x006FD3BC */
    const PharaohMonumentPartDesc *lighthouse; /* 0x006DE59C */
} PharaohLifecycleMonumentParts;

typedef struct PharaohLifecycleContext {
    PharaohLifecycleBuilding *buildings;
    const int32_t *highest_building_id;   /* 0x0078D790 */
    PharaohLifecycleWalker *walkers;
    const int32_t *current_walker_id;      /* 0x00D056F8 */
    PharaohLifecycleCity *cities;          /* 0x00EA1870 */
    const uint32_t *current_player;
    PharaohLifecycleFormation *formations; /* 0x00BCB9C8 */
    int32_t *legion_count, *last_legion_id; /* 0x00BCB9B4, 0x00BCB9B8 */
    int32_t *kind13_count;                /* current player record + 4698h */
    PharaohDynamicQueueSlot *dock_queues; /* 0x009783A4 */
    PharaohLifecycleRoute *routes;         /* 0x0077DE00 */
    PharaohLifecycleSlot2c *boat_slots;  /* 0x009784D8 */
    PharaohLifecycleSlotC4 *storage_slots; /* 0x007900C0 */
    PharaohLifecycleSlotE0 *ferry_slots; /* 0x00EAAF68 */
    const PharaohIndustryQueryContext *industry;
    int16_t *slot_walkers;
    PharaohWalkerTileChainContext *tile_chain;
    PharaohBuildingRepairQueueEntry *repair_queue; /* 0x009783C0 */
    const PharaohSceneMonumentAssets *monument_assets;
    PharaohMapSurfaceContext *surface;
    PharaohFerryContext *ferry;
    const PharaohCityUndoLiveContext *undo;
    PharaohMapBuildingTilesContext *tiles;
    PharaohMonumentTileContext *monument_tiles;
    const PharaohLifecycleMonumentParts *monument_parts;
    PharaohSceneRouting *routing;
    PharaohRoadAccessContext *road_access;
    const PharaohMapTerrainView *terrain;
    const PharaohNativeMapLeafContext *map_leaf;
    const PharaohHouseConsumptionContext *consumption;
    PharaohLifecycleGrids grids;
    const uint32_t *random_pool;          /* 0x00D3B1C8 */
    const int32_t *random_pool_index;     /* 0x00D3B1C4 */
    /* Native globals. */
    int32_t *dock_count;            /* 0x00BCB9B0 */
    int32_t *obelisk_state;         /* 0x00775678 */
    const int32_t *building_tool;   /* 0x00BC9690 */
    int32_t *building_tool_pending; /* 0x00BC9694 */
    uint8_t *flood_revalidation;    /* 0x00BCA30C */
    const uint32_t *placement_cursor; /* 0x00BC9728 */
    uint32_t *undo_cursor;          /* 0x00BC9684 */
    int32_t *undo_ticks;            /* 0x00BC9688 */
    int32_t *undo_ready;            /* 0x00BC968C */
    uint8_t *redraw_requested;      /* 0x00E38DCA */
    int16_t *well_list;             /* 0x0078D9A8 */
    int32_t *well_count;            /* 0x0078D7F0 */
    int32_t *well_index;            /* 0x0078D7F4 */
    /* House tick 0x004528B0. */
    int32_t *house_cursor;          /* 0x0078D838 */
    int32_t *house_tick_scratch;    /* 0x0078D7E4 */
    int32_t *routing_dirty;         /* 0x0078D588 */
    const int32_t *game_day;              /* 0x0078D7C4 */
    const PharaohHouseEvolveFunction *evolve_by_type; /* 0x005DA3D4, indexed by type */
    void *evolve_user_data;
    PharaohHouseExpansionRecord *expansion; /* 0x007999D8, the building records */
    int32_t grid_width, grid_height, grid_border; /* 0x00BCA2D0, 0x00BCA2D4, 0x00BCA2DC */
    uint32_t *repair_attempts, *repair_failures; /* 0x0078D5C4, 0x0078D5C0 */
    /* Fire, collapse and rubble (0x00468B70 branch). */
    PharaohBuildingAllocationContext *allocation;
    const PharaohRandomGeneratorContext *random;
    const PharaohBuildingModelRecord *models; /* 0x00705EA4 */
    PharaohSoundEffectRequestState *sound;
    const PharaohSoundEffectRequestOperations *sound_operations;
    const PharaohTutorialCompletionContext *tutorial;
    const PharaohCityMessagePublishContext *messages;
    PharaohWalkerCreateContext *walker_create;
    const int32_t *view_orientation;          /* 0x00BCA2E0 */
    const int32_t (*complex_parts)[4];        /* 0x005DF78C, per orientation */
    const PharaohLifecyclePartRect *part_rects; /* 0x005DF814 */
    const int32_t (*square_offsets)[2];       /* 0x005CCD10, (dx, dy) */
    const PharaohLifecycleTileRow *tile_rows; /* 0x005CC8C0 */
    const int32_t *map_width, *map_height;    /* 0x00BCA2D0, 0x00BCA2D4 */
    int32_t *tiles_out_of_range;              /* 0x00BC9734 */
    const uint32_t *rubble_image_base;        /* 0x00F56C5C */
    const uint32_t *house_rubble_image_base;  /* 0x00F56C54 */
    const uint32_t *cleared_image_base;       /* 0x00F56C4C */
    const int32_t *neighbour_offsets;         /* 0x005F80FC, 8 directions */
    const int32_t *spread_direction;          /* 0x0078D808 */
    int16_t *burning_list;          /* 0x0078DD90 */
    int32_t *burning_count, *burning_total, *burning_scratch; /* 0x0078D7FC, 0x0078D804, 0x0078D800 */
    const int32_t *dust_center;               /* 0x005DC5FC, by size */
    const int32_t *dust_pixel;                /* 0x005DC614, by size */
    const PharaohLifecycleDustOffset *dust_offsets; /* 0x005DC62C */
    const PharaohLifecycleDustFlag *dust_flags;     /* 0x005DC6AC */
    const int32_t *houses_frozen;             /* 0x00978D70 */
    const uint8_t *difficulty;                /* 0x00784CB0 */
    const int32_t *game_tick;                 /* 0x00E92E0C */
    int32_t *last_fire_message_tick, *last_collapse_message_tick, *message_flag; /* 0x00E950F0, 0x00E950EC, 0x00E950E0 */
    int32_t *fire_message_cooldown, *collapse_message_cooldown; /* 0x00E95128, 0x00E9512C */
    int32_t *fire_count, *collapse_count;     /* 0x00E95178, 0x00E9517C */
} PharaohLifecycleContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t pharaoh_dynamic_queue_remove_value(PharaohDynamicQueueHeader *queue, int32_t value); /* 0x004F6950 */
uint8_t pharaoh_walker_leave_dock_queue(PharaohLifecycleContext *c, int32_t walker_id);       /* 0x004A43A0 */
void pharaoh_walker_delete(PharaohLifecycleContext *c, int32_t walker_id);                    /* 0x004B4980 */
void pharaoh_monument_unlink(PharaohLifecycleContext *c, int32_t building_id);                /* 0x004F4AE0 */
void pharaoh_monument_unlink_thunk(PharaohLifecycleContext *c, int32_t building_id);          /* 0x004E5830 */
void pharaoh_formation_clear(PharaohLifecycleContext *c, int32_t formation_id);               /* 0x004B82E0 */
void pharaoh_monument_area_clear(PharaohLifecycleContext *c, int32_t building_id);            /* 0x004C0920 */
void pharaoh_building_release_links(PharaohLifecycleContext *c, int32_t building_id);         /* 0x0046AC50 */
void pharaoh_building_delete(PharaohLifecycleContext *c, int32_t building_id);                /* 0x0046AC10 */
void pharaoh_city_population_remove_people(PharaohLifecycleContext *c, int32_t player, int32_t people); /* 0x004E9170 */
void pharaoh_building_update_lifecycle(PharaohLifecycleContext *c);                            /* 0x004525F0 */
void pharaoh_house_tick_evolve(PharaohLifecycleContext *c);                                    /* 0x004528B0 */
void pharaoh_city_update_water_access(PharaohLifecycleContext *c);                             /* 0x00455430 */
void pharaoh_city_workshop_stock_update(PharaohLifecycleContext *c);                           /* 0x0045E6C0 */
void pharaoh_city_workshop_stock_rebuild(PharaohLifecycleContext *c, int32_t player);          /* 0x0045E6E0 */
void pharaoh_map_clear_building_rect(PharaohLifecycleContext *c, int32_t building_id,
    int32_t x, int32_t y, int32_t width, int32_t height);                                     /* 0x0047C2B0 */
void pharaoh_building_complex_to_rubble(PharaohLifecycleContext *c, int32_t building_id);      /* 0x004C04A0 */
void pharaoh_building_complex_clear_parts(PharaohLifecycleContext *c, int32_t building_id);    /* 0x004C03D0 */
void pharaoh_building_destroy_by_fire(PharaohLifecycleContext *c, int32_t building_id, uint8_t origin); /* 0x0046D100 */
void pharaoh_building_destroy_linked_parts(PharaohLifecycleContext *c, int32_t building_id, int32_t burn); /* 0x004695D0 */
void pharaoh_building_burn_complex(PharaohLifecycleContext *c, int32_t building_id);           /* 0x00468B20 */
void pharaoh_building_spawn_dust(PharaohLifecycleContext *c, int32_t x, int32_t y, int32_t size, uint8_t collapse); /* 0x0048C0E0 */
void BuildingUpdateRisks(PharaohLifecycleContext *c);                          /* 0x00468B70 */
void FireManagerProcessBurningBuildings(PharaohLifecycleContext *c);                            /* 0x00469730 */

#endif
