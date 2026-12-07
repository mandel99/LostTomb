#ifndef PHARAOH_MONUMENTS_STAGES_H
#define PHARAOH_MONUMENTS_STAGES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/monuments/pyramid_work_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/monuments/pyramid_tile_query.h"

typedef struct PharaohPyramidCompletionOperations {
    void *user_data;
    uint8_t (*has_complex_temple)(void *user_data, int32_t size);
    int32_t (*complex_temple_free_tile)(void *user_data,
        const PharaohBuildingTypeRecord *main, int32_t size);
} PharaohPyramidCompletionOperations;

bool pharaoh_pyramid_is_complete(const PharaohBuildingTypeRecord *buildings,
    int32_t building_id, const PharaohPyramidCompletionOperations *operations);

typedef struct PharaohMonumentCoordinateTables {
    const int32_t *style_one_heights;
    const int32_t *regular_orientations;
    const int32_t *style_five_orientations;
    const int32_t *regular_offsets;
    const int32_t *style_three_offsets;
    const int32_t *main_part_offsets;
} PharaohMonumentCoordinateTables;


typedef struct PharaohMonumentLayoutPair {
    int32_t left_part;
    int32_t right_part;
} PharaohMonumentLayoutPair;

typedef struct PharaohPyramidWorkSegment {
    int32_t low;
    int32_t descending_end;
    int32_t ascending_start;
    int32_t high;
} PharaohPyramidWorkSegment;





void pharaoh_monument_part_coordinates(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t step,
    int32_t pyramid_style, int32_t tile_pixel_width,
    int32_t tile_pixel_height, int32_t view_orientation,
    const PharaohMonumentCoordinateTables *tables, int32_t *x, int32_t *y);

typedef struct PharaohMonumentBuilding {
    int32_t x;
    int32_t y;
    int16_t type;
    int16_t subtype;
    int16_t road_access_x;
    int16_t road_access_y;
    uint16_t created_sequence;
    int32_t stage;
    int32_t city_slot;
    int32_t work_flags;
    uint8_t is_main_part;
    uint8_t completion_shown;
    uint8_t built_parts[16];
    int32_t tomb_stage;
    int32_t tomb_remaining_work[4];
    int32_t tomb_worker_id;
    int32_t tomb_chamber_kind;
    int32_t tomb_neighbour_offsets[6];
    uint8_t tomb_can_take_workers;
    uint8_t tomb_completed;
    int32_t tomb_stock;
} PharaohMonumentBuilding;

/* The native building record (0x007999D8, stride 0x108) as the monument
   stage owners read it. Different monuments reuse the same offsets: the
   library and lighthouse main-part mark and the royal tomb stage at +0x60,
   the work flags and the tomb worker gate at +0x64, and the Abu Simbel
   built-part bytes from +0x61. A completed royal tomb sets its stage +0x58. */
typedef struct PharaohMonumentStageBuilding {
    uint8_t reserved_00[0x10];
    int16_t type;                          /* +0x10 */
    int16_t subtype;                       /* +0x12 */
    uint8_t reserved_14[2];
    uint16_t created_sequence;             /* +0x16 */
    uint8_t reserved_18[0x26 - 0x18];
    int16_t road_access_x;                 /* +0x26 */
    int16_t road_access_y;                 /* +0x28 */
    uint8_t reserved_2a[0x54 - 0x2a];
    int32_t city_slot;                     /* +0x54, the Abu Simbel stage */
    union { int32_t stage; int32_t tomb_completed; }; /* +0x58 */
    int32_t tomb_worker_id;                /* +0x5C */
    union {
        struct {
            union { int32_t is_main_part; int32_t tomb_stage; };   /* +0x60 */
            union { int32_t work_flags; int32_t tomb_can_take_workers; };
            union { int32_t tomb_chamber_kind; uint8_t completion_shown; };
            int32_t tomb_neighbour_offsets[6]; /* +0x6C */
        };
        struct { uint8_t built_parts_native_60; uint8_t built_parts[12]; };
    };
    int32_t tomb_remaining_work[4];        /* +0x84, stages 1..4 */
    uint8_t reserved_94[4];
    int32_t tomb_stock;                    /* +0x98 */
    uint8_t reserved_9c;
    uint8_t tomb_completion_shown;         /* +0x9D */
    uint8_t reserved_9e[0x108 - 0x9e];
} PharaohMonumentStageBuilding;
_Static_assert(sizeof(PharaohMonumentStageBuilding) == 0x108 &&
    offsetof(PharaohMonumentStageBuilding, stage) == 0x58 &&
    offsetof(PharaohMonumentStageBuilding, work_flags) == 0x64 &&
    offsetof(PharaohMonumentStageBuilding, completion_shown) == 0x68 &&
    offsetof(PharaohMonumentStageBuilding, built_parts) == 0x61 &&
    offsetof(PharaohMonumentStageBuilding, tomb_neighbour_offsets) == 0x6C &&
    offsetof(PharaohMonumentStageBuilding, tomb_remaining_work) == 0x84,
    "native monument building record offsets");

typedef struct PharaohMonumentWalker {
    int32_t type;
    int32_t action_state;
    int32_t wait_ticks;
    uint8_t is_ghost;
} PharaohMonumentWalker;

typedef struct PharaohMonumentMenuOption {
    uint32_t words[4];
} PharaohMonumentMenuOption;

typedef uint8_t (*PharaohMonumentCheckBuildingWork)(
    void *object, int32_t building_id, int32_t walker_id, uint8_t assign);
typedef int32_t (*PharaohMonumentExistingProgress)(
    void *object, int32_t building_id, int32_t mode);
typedef int32_t (*PharaohRoyalTombChamberCount)(void *object);
typedef uint8_t (*PharaohRoyalTombHasWorker)(
    void *object, int32_t building_id);

uint8_t pharaoh_monument_menu_option_allowed(
    uint32_t phase, PharaohMonumentMenuOption option);

typedef struct PharaohTombWorkSpot {
    int32_t stage;
    int32_t walker_type;
    int32_t walker_id;
} PharaohTombWorkSpot;

typedef struct PharaohMonumentSpotAssignment {
    uint8_t reserved_00[0x12];
    int16_t walker_id;
    uint8_t action_state;
} PharaohMonumentSpotAssignment;

/* Native obelisk work spot tables: 0x00586B08 (small, 10 spots) and
   0x0058FE48 (large, 18 spots), 0x10 bytes per spot. */
typedef struct PharaohObeliskWorkSpot {
    int32_t reserved_00;
    int32_t walker_type;
    const PharaohMonumentSpotAssignment *assignment;
    int32_t initial_work_remaining;
} PharaohObeliskWorkSpot;

/* One 0x34-byte part definition of a monument object; the library object
   0x006FD5D8 keeps them from +0x54. */
typedef struct PharaohLibraryEntranceDefinition {
    int32_t width;
    uint8_t reserved_04[0x30];
} PharaohLibraryEntranceDefinition;
_Static_assert(sizeof(PharaohLibraryEntranceDefinition) == 0x34,
    "native monument part definition stride");

typedef void (*PharaohMonumentImageFunction)(
    void *user_data, void *object, int32_t building_id);
typedef void (*PharaohMonumentSpotTickFunction)(
    void *user_data, int32_t building_id, int32_t walker_id, uint8_t done_action);
typedef void (*PharaohMonumentWorkTileFunction)(void *user_data, void *object,
    int32_t building_id, int32_t *x, int32_t *y);
typedef bool (*PharaohTombSpotWorkFunction)(void *user_data,
    const PharaohTombWorkSpot *spot, const PharaohMonumentStageBuilding *building,
    int32_t stage);
typedef int32_t (*PharaohTombTableFunction)(void *user_data, int32_t chamber_kind);
typedef void (*PharaohSpotAnimationFunction)(
    void *user_data, PharaohTombWorkSpot *spot);
typedef bool (*PharaohVictoryFunction)(void *user_data);
typedef int32_t (*PharaohTombProgressFunction)(
    void *user_data, int32_t building_id, int16_t building_type);
typedef void (*PharaohTombFinalImageFunction)(
    void *user_data, int32_t building_id, int16_t building_type);
typedef int32_t (*PharaohObjectCountFunction)(void *user_data, void *object);

typedef struct PharaohMonumentStageContext {
    PharaohMonumentStageBuilding *buildings; /* 0x007999D8 */
    PharaohMonumentWalker *walkers;
    const int32_t *caesareum_part_kinds;
    const int32_t *lighthouse_part_kinds;
    const uint8_t *abu_simbel_stage_table; /* 0x0056F348 */
    PharaohTombWorkSpot *tomb_work_spots;
    void *small_tomb_object;
    void *medium_tomb_object;
    void *large_tomb_object;
    void *grand_tomb_object;
    PharaohMonumentImageFunction update_image;
    PharaohMonumentSpotTickFunction caesareum_spot_tick;
    PharaohMonumentSpotTickFunction library_spot_tick;
    PharaohMonumentSpotTickFunction lighthouse_spot_tick;
    PharaohMonumentWorkTileFunction get_work_tile;
    PharaohTombSpotWorkFunction tomb_spot_has_work;
    PharaohTombTableFunction tomb_spot_table;
    PharaohSpotAnimationFunction start_spot_animation;
    PharaohVictoryFunction victory_goals_reached; /* 0x004EA930 */
    PharaohTombProgressFunction tomb_progress;
    PharaohTombFinalImageFunction update_tomb_final_image;
    PharaohObjectCountFunction object_part_count;
    PharaohObjectCountFunction object_chamber_count;
    void *user_data;
} PharaohMonumentStageContext;

/* The native stage owners compute the main part inline from the subtype. */
static inline int32_t pharaoh_monument_stage_main_part(
    const PharaohMonumentStageContext *context, int32_t building_id)
{ return building_id - context->buildings[building_id].subtype; }

void pharaoh_royal_tomb_work_table_tick(PharaohMonumentStageContext *context,
    int32_t table, int32_t building_id, int32_t walker_id,
    uint8_t next_action);

#define PHARAOH_DECLARE_TOMB_WORK_TICK(suffix) \
    void pharaoh_royal_tomb_work_table_##suffix##_tick( \
        PharaohMonumentStageContext *context, int32_t building_id, \
        int32_t walker_id, uint8_t next_action)
PHARAOH_DECLARE_TOMB_WORK_TICK(00);
PHARAOH_DECLARE_TOMB_WORK_TICK(01);
PHARAOH_DECLARE_TOMB_WORK_TICK(02);
PHARAOH_DECLARE_TOMB_WORK_TICK(03);
PHARAOH_DECLARE_TOMB_WORK_TICK(04);
PHARAOH_DECLARE_TOMB_WORK_TICK(05);
PHARAOH_DECLARE_TOMB_WORK_TICK(06);
PHARAOH_DECLARE_TOMB_WORK_TICK(07);
PHARAOH_DECLARE_TOMB_WORK_TICK(08);
PHARAOH_DECLARE_TOMB_WORK_TICK(09);
PHARAOH_DECLARE_TOMB_WORK_TICK(10);
PHARAOH_DECLARE_TOMB_WORK_TICK(11);
PHARAOH_DECLARE_TOMB_WORK_TICK(12);
PHARAOH_DECLARE_TOMB_WORK_TICK(13);
PHARAOH_DECLARE_TOMB_WORK_TICK(14);
PHARAOH_DECLARE_TOMB_WORK_TICK(15);
PHARAOH_DECLARE_TOMB_WORK_TICK(16);
PHARAOH_DECLARE_TOMB_WORK_TICK(17);
PHARAOH_DECLARE_TOMB_WORK_TICK(18);
PHARAOH_DECLARE_TOMB_WORK_TICK(19);
PHARAOH_DECLARE_TOMB_WORK_TICK(20);
PHARAOH_DECLARE_TOMB_WORK_TICK(21);
PHARAOH_DECLARE_TOMB_WORK_TICK(22);
PHARAOH_DECLARE_TOMB_WORK_TICK(23);
PHARAOH_DECLARE_TOMB_WORK_TICK(24);
#undef PHARAOH_DECLARE_TOMB_WORK_TICK

typedef struct PharaohSphinxAssignment {
    int32_t monument_id;
    int32_t worker_type;
    const uint8_t *building;
    int32_t reserved;
} PharaohSphinxAssignment;

typedef struct PharaohMonumentWorkAssignment {
    int32_t monument_id;
    int32_t worker_type;
    const uint8_t *building;
    int32_t reserved;
} PharaohMonumentWorkAssignment;

int32_t pharaoh_pyramid_level_stage_next(int32_t stage);
int32_t pharaoh_library_spot_table_variant(int32_t animation_counter);
void pharaoh_library_spot_table_set_variant(int32_t building_variant,
    int32_t *active_variant, uint32_t destination[888],
    const uint32_t standard_source[888],
    const uint32_t alternate_source[888]);

int32_t pharaoh_monument_find_layout_pair(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs);
int32_t pharaoh_pyramid_next_work_piece(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, const PharaohPyramidWorkSegment segments[6]);
int32_t pharaoh_pyramid_find_paired_work_piece(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *frontier_parts, int32_t frontier_count,
    uint8_t *second_side);
uint8_t pharaoh_pyramid_part_is_pair_second(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *frontier_parts, int32_t frontier_count);
int32_t pharaoh_pyramid_pair_waiting_mason(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    int32_t building_id, uint32_t pyramid_style,
    const PharaohMonumentLayoutPair *regular_pairs,
    const PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *frontier_parts, int32_t frontier_count);

int32_t pharaoh_pyramid_tile_storage_capacity(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const int16_t *building_id_grid, uint32_t cell, uint32_t pyramid_style,
    const PharaohPyramidSpecialStageTable *regular_tables,
    const PharaohPyramidSpecialStageTable *style_five_tables);
void pharaoh_city_set_monument_building_id(
    int32_t *monument_building_ids, int32_t building_id, int32_t slot);
void pharaoh_city_clear_monument_building_id(
    int32_t *monument_building_ids, int32_t ignored_building_id, int32_t slot);
int32_t pharaoh_city_find_monument_slot(
    const int32_t monument_building_ids[3], int32_t building_id);
void pharaoh_monument_spot_attach_figure(
    PharaohMonumentSpotAssignment *spot,
    const PharaohWalkerQueryRecord *walkers, int32_t walker_id);
void pharaoh_obelisk_count_assigned_walkers(int32_t walker_type,
    int32_t *count, int32_t building_id, const PharaohBuildingTypeRecord *buildings,
    const PharaohObeliskWorkSpot *small_spots,
    const PharaohObeliskWorkSpot *large_spots);
uint8_t pharaoh_monument_entrance_offset_6_minus_8(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *x, int32_t *y);
uint8_t pharaoh_library_work_tile(
    const PharaohBuildingTypeRecord *buildings,
    const PharaohLibraryEntranceDefinition *definitions,
    int32_t building_id, int32_t *x, int32_t *y);
uint8_t pharaoh_lighthouse_work_tile(
    const PharaohBuildingTypeRecord *buildings,
    int32_t building_id, int32_t *x, int32_t *y);
uint8_t pharaoh_caesareum_work_tile(
    const PharaohBuildingTypeRecord *buildings,
    int32_t map_view_orientation, int32_t building_id,
    int32_t *x, int32_t *y);
void pharaoh_sphinx_count_assigned(
    const PharaohSphinxAssignment assignments[22], int32_t worker_type,
    int32_t *count);
uint8_t pharaoh_sphinx_has_free_spot_for_type(
    const PharaohSphinxAssignment assignments[22],
    int32_t current_monument_id, int32_t worker_type);
uint8_t pharaoh_sun_temple_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[13],
    int32_t current_monument_id, int32_t worker_type);
uint8_t pharaoh_library_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[27],
    int32_t current_monument_id, int32_t worker_type);
uint8_t pharaoh_abu_simbel_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[56],
    int32_t current_monument_id, int32_t worker_type);
uint8_t pharaoh_caesareum_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[27],
    int32_t current_monument_id, int32_t worker_type);
uint8_t pharaoh_lighthouse_has_free_spot_for_type(
    const PharaohMonumentWorkAssignment assignments[15],
    int32_t current_monument_id, int32_t worker_type);
int32_t pharaoh_sun_temple_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[13],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id);
int32_t pharaoh_library_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[27],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id);
int32_t pharaoh_abu_simbel_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[56],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id);
int32_t pharaoh_caesareum_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[27],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id);
int32_t pharaoh_lighthouse_find_work_for_walker(
    const PharaohMonumentWorkAssignment assignments[15],
    const PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t building_id,
    int32_t walker_id);
int32_t pharaoh_library_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t x, int32_t y, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work);
int32_t pharaoh_caesareum_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t x, int32_t y, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work);
int32_t pharaoh_lighthouse_find_building_for_walker(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t x, int32_t y, int32_t walker_id,
    PharaohMonumentCheckBuildingWork check_work);
uint8_t pharaoh_monument_object_has_incomplete(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_type, int32_t building_count,
    PharaohMonumentExistingProgress progress);
uint8_t pharaoh_royal_tomb_is_idle(
    void *object,
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, PharaohRoyalTombChamberCount chamber_count,
    PharaohRoyalTombHasWorker has_worker);
uint8_t pharaoh_monument_resource_unavailable(
    const int32_t *available_amounts, const int32_t *blocked_resources,
    int32_t resource, int32_t required_amount);
uint8_t pharaoh_monument_resources_complete(
    const int32_t *stored_amounts, const int32_t *required_amounts);
uint8_t pharaoh_monument_resources_complete_thunk(
    const int32_t *stored_amounts, const int32_t *required_amounts);

void pharaoh_caesareum_walker_work_tick(PharaohMonumentStageContext *context,
    void *object, int32_t building_id, int32_t walker_id, uint8_t done_action);
void pharaoh_library_walker_work_tick(PharaohMonumentStageContext *context,
    void *object, int32_t building_id, int32_t walker_id, uint8_t done_action);
void pharaoh_lighthouse_walker_work_tick(PharaohMonumentStageContext *context,
    void *object, int32_t building_id, int32_t walker_id, uint8_t done_action);
void pharaoh_library_set_completed(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_lighthouse_complete_instant(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_library_advance_stage(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_sun_temple_advance_stage(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_abu_simbel_advance_stage(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_caesareum_advance_stage(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_lighthouse_advance_stage(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_royal_tomb_part_check_stage_done(
    PharaohMonumentStageContext *context, int32_t building_id);
void pharaoh_royal_tomb_walker_work_tick(PharaohMonumentStageContext *context,
    void *object, int32_t building_id, int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_part_advance_stage(PharaohMonumentStageContext *context,
    void *object, int32_t building_id, int32_t part_count);
void pharaoh_royal_tomb_set_completed(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_royal_tomb_update_part_images(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_small_royal_tomb_part_advance(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_medium_royal_tomb_part_advance(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_large_royal_tomb_part_advance(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);
void pharaoh_grand_royal_tomb_part_advance(PharaohMonumentStageContext *context,
    void *object, int32_t building_id);

/* Shared4E6070 loop, with the actual selected type WORD passed directly.
 * Immutable metadata views retain pointers into the real mutable slots. */
void pharaoh_obelisk_count_assigned_for_type(int32_t walker_type,
    int32_t *count,int32_t building_type,
    const PharaohObeliskWorkSpot *small_spots,const PharaohObeliskWorkSpot *large_spots);

#endif
