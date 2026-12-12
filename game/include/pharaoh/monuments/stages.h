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
#include "pharaoh/rendering/monument_spot_animation.h"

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
    int32_t tomb_remaining_work[3];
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
    uint8_t reserved_00[6];
    int16_t x;                             /* +0x06 */
    int16_t y;                             /* +0x08 */
    uint8_t reserved_0a[6];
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
    /* +0x84, stages 1..3: the tomb work tables from 0x005BE508 list only
       stages 1..3, the readers (0x004223F0, work ticks from 0x004233F0)
       index it after matching such a stage, and the constructors and the
       preview defaults write three words. +0x90 is the part view. */
    int32_t tomb_remaining_work[3];
    uint8_t reserved_90[4];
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

/* One 0x34-byte part record of a monument object, kept from object +0x54
   (library 0x006FD62C, caesareum 0x006FD3BC, lighthouse 0x006DE59C, Abu
   Simbel 0x006DE6A4): the square part size and its kind. */
typedef struct PharaohMonumentPartDesc {
    int32_t size;
    int32_t kind;
    uint8_t reserved_08[0x2c];
} PharaohMonumentPartDesc;
_Static_assert(sizeof(PharaohMonumentPartDesc) == 0x34,
    "native monument part record stride");

/* One 0x34-byte part record of a royal tomb object, kept from object
   +0x1E5C; the square part size is at +8. */
typedef struct PharaohRoyalTombPartDesc {
    int32_t reserved_00[2];
    int32_t size;
    uint8_t reserved_0c[0x28];
} PharaohRoyalTombPartDesc;
_Static_assert(sizeof(PharaohRoyalTombPartDesc) == 0x34,
    "native royal tomb part record stride");

/* One 16-byte native monument work spot row (royal tombs from 0x005BE508,
   three rows per chamber table). */
typedef struct PharaohMonumentWorkEntry {
    int32_t stage;
    int32_t walker_type;
    PharaohMonumentSpotAnimation *spot;
    int32_t reserved;
} PharaohMonumentWorkEntry;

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
typedef uint8_t (*PharaohVictoryFunction)(void *user_data);
typedef int32_t (*PharaohTombProgressFunction)(
    void *user_data, void *object, int32_t building_id, int32_t mode);
typedef int32_t (*PharaohObjectCountFunction)(void *user_data, void *object);

/* The monument objects' virtual methods (update_image +0x18, get_work_tile
   +0x20, object_chamber_count +0x38, object_part_count +0x3C) take the
   object as their receiver; the royal tomb owners call the 0x005468D0 image
   update and the four progress getters directly. */
typedef struct PharaohMonumentStageContext {
    PharaohMonumentStageBuilding *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohMonumentPartDesc *caesareum_parts; /* 0x006FD3BC */
    const PharaohMonumentPartDesc *lighthouse_parts; /* 0x006DE59C */
    const uint8_t *abu_simbel_stage_table; /* 0x0056F348 */
    PharaohMonumentWorkEntry *tomb_work_entries; /* 0x005BE508 */
    const PharaohMonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t script_count;
    PharaohCrtRandom *random; /* 0x00604950 */
    void *small_tomb_object; /* 0x006F9320 */
    void *medium_tomb_object; /* 0x006F5648 */
    void *large_tomb_object; /* 0x006DE9E0 */
    void *grand_tomb_object; /* 0x006E9188 */
    PharaohMonumentImageFunction update_image;
    PharaohMonumentSpotTickFunction caesareum_spot_tick; /* 0x00420E20 */
    PharaohMonumentSpotTickFunction library_spot_tick; /* 0x004207E0 */
    PharaohMonumentSpotTickFunction lighthouse_spot_tick; /* 0x00421120 */
    PharaohMonumentWorkTileFunction get_work_tile;
    PharaohVictoryFunction victory_goals_reached; /* 0x004EA930 */
    PharaohTombProgressFunction small_tomb_progress; /* 0x00545740 */
    PharaohTombProgressFunction medium_tomb_progress; /* 0x00558BE0 */
    PharaohTombProgressFunction large_tomb_progress; /* 0x00555E80 */
    PharaohTombProgressFunction grand_tomb_progress; /* 0x0054F470 */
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

void pharaoh_royal_tomb_work_table_00_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_01_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_02_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_03_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_04_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_05_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_06_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_07_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_08_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_09_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_10_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_11_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_12_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_13_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_14_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_15_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_16_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_17_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_18_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_19_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_20_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_21_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_22_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_23_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);
void pharaoh_royal_tomb_work_table_24_tick(
    PharaohMonumentStageContext *context, int32_t building_id,
    int32_t walker_id, uint8_t next_action);

/* The state an assignment row's pointer reaches: a spot is free while no
   walker holds it and work remains. */
typedef struct PharaohMonumentWorkSpot {
    uint8_t reserved_00[12];
    int32_t work_remaining;
    uint8_t reserved_10[2];
    int16_t walker_id;
} PharaohMonumentWorkSpot;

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
