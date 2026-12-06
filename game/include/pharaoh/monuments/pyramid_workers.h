#ifndef PHARAOH_MONUMENTS_PYRAMID_WORKERS_H
#define PHARAOH_MONUMENTS_PYRAMID_WORKERS_H

#include <stdint.h>

#include "pharaoh/building/construction_support.h"
#include "pharaoh/monuments/image_updates.h"
#include "pharaoh/rendering/monument_spot_animation.h"
#include "pharaoh/monuments/monument_work_spots.h"
#include "pharaoh/monuments/pyramid_construction.h"
#include "pharaoh/walker/tile_chain.h"

typedef struct PharaohMonumentWorkerMotionContext {
    PharaohWalkerQueryRecord *walkers;
    PharaohBuildingTypeRecord *buildings;
    const int32_t *current_walker_id;    /* 0x00D056F8 */
    PharaohWalkerTileChainContext *tile_chains;
    const uint32_t *map_origin;          /* 0x00BCA2D8 */
    const uint32_t *view_orientation;    /* 0x00BCA2E0 */
    const uint32_t *pyramid_style;       /* 0x005E4EF4 */
    const int16_t *building_id_grid;     /* 0x00B4E6FC */
    const int32_t *neighbor_offsets;     /* 0x005700F4, four rows of three DWORDs */
    const uint32_t *pyramid_part_counts; /* 0x0056F7D8 */
    const uint32_t *mastaba_part_counts; /* 0x0056F7EC */
    const int32_t *pyramid_shapes;       /* 0x005E4EF8, two DWORDs per entry */
    const int32_t *mastaba_shapes;       /* 0x005E6578, two DWORDs per entry */
} PharaohMonumentWorkerMotionContext;

typedef struct PharaohMonumentLayoutPair PharaohMonumentLayoutPair;

typedef struct PharaohPyramidWorkSelectionEntry {
    int32_t part_offset;
    int32_t position;
} PharaohPyramidWorkSelectionEntry;

typedef struct PharaohPyramidWorkerSelectionContext {
    PharaohMonumentWorkerMotionContext *motion;
    PharaohPyramidSummaryContext *summary;
    PharaohPyramidFrontierSortState *frontier_sort;
    const PharaohMonumentLayoutPair *pyramid_pairs; /* 0x005F5F38, 78 per size */
    const PharaohMonumentLayoutPair *mastaba_pairs; /* 0x005F5D58, 20 per size */
    const PharaohPyramidWorkSegment *work_segments; /* 0x005F5CA8, six rows read by 0x004F2190 */
    const PharaohPyramidWorkSelectionEntry *pyramid_selection; /* 0x005F4B38 */
    const PharaohPyramidWorkSelectionEntry *mastaba_selection; /* 0x005F5498 */
} PharaohPyramidWorkerSelectionContext;

/* Complete verified PascalCase transfers of native entries. */
void pharaoh_monument_worker_begin_travel(
    PharaohMonumentWorkerMotionContext *context, int32_t walker_id,
    int32_t building_id, uint16_t position, uint8_t select_action); /* 0x004F02F0 */
void pharaoh_pyramid_worker_select_piece(
    PharaohPyramidWorkerSelectionContext *context, int32_t walker_id,
    uint8_t refresh_position, uint8_t failed_state,
    uint8_t ready_state, uint8_t travelling_state);                /* 0x004F0EF0 */
int32_t pharaoh_pyramid_find_waiting_mason(
    PharaohPyramidWorkerSelectionContext *context, int32_t building_id,
    uint8_t detach_waiting);                                       /* 0x004F29E0 */
void pharaoh_pyramid_stonemason_arrive_part(
    PharaohPyramidWorkerSelectionContext *context, int32_t walker_id); /* 0x004F2230 */
void pharaoh_pyramid_laborer_deliver_block(
    PharaohPyramidWorkerSelectionContext *context, int32_t walker_id); /* 0x004F2960 */
void pharaoh_pyramid_laborer_pair_with_mason(
    PharaohPyramidWorkerSelectionContext *context, int32_t walker_id); /* 0x004F2CF0 */
void pharaoh_pyramid_walker_walk_on_ramp(
    PharaohPyramidWorkerSelectionContext *context, int32_t walker_id, int32_t mode,
    uint8_t failed_state, uint8_t ready_state);                    /* 0x004F04D0 */

/* Complete verified PascalCase transfer of native 0x004F1D10. */
uint8_t pharaoh_monument_worker_advance_travel(
    PharaohMonumentWorkerMotionContext *context, int32_t walker_id, int16_t amount);

/* Complete verified PascalCase transfer of native 0x004F2410. */
void pharaoh_monument_worker_snap_to_target(
    PharaohMonumentWorkerMotionContext *context, int32_t walker_id);

/* Complete typed C translation of Pharaoh.exe 0x004EF3A0: a carpenter on a
   ramp slot waits 30 ticks, then builds the ramp and leaves (action 0x0B). */
void pharaoh_pyramid_carpenter_work_tick(PharaohPyramidConstructionContext *c,
    PharaohWalkerQueryRecord *walkers, int32_t part, int32_t walker_id);

typedef struct PharaohSunTempleWorkContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    const int32_t *part_kinds;             /* 0x00601DE4, 13 DWORDs per part, 100 parts */
    PharaohMonumentWorkSpotContext *spots; /* 0x00420240 */
    PharaohMonumentImageContext *images;   /* 0x00541920 */
} PharaohSunTempleWorkContext;

/* Complete typed C translation of Pharaoh.exe 0x00541DE0: one work tick of a
   sun temple part; completed stage groups set flags in the root DWORD +0x64. */
void pharaoh_sun_temple_walker_work_tick(PharaohSunTempleWorkContext *c, int32_t building_id,
    int32_t walker_id, uint8_t done_action);

/* Native obelisk work spot entry (0x00586B08 for type 0xCF, else 0x0058FE48). */
typedef struct PharaohObeliskWorkEntry {
    int32_t part;
    int32_t walker_type;
    PharaohMonumentSpotAnimation *spot;
    int32_t reserved;
} PharaohObeliskWorkEntry;

typedef struct PharaohObeliskWorkContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    PharaohObeliskWorkEntry *small_entries;   /* 0x00586B08, 10 rows (type 0xCF) */
    PharaohObeliskWorkEntry *large_entries;   /* 0x0058FE48, 18 rows */
    const PharaohMonumentAnimScript *scripts; /* 0x0041FCA0 */
    int32_t script_count;
    PharaohCrtRandom *random; /* 0x00604950 */
    PharaohConstructionSupportContext *support; /* 0x004E5840 */
} PharaohObeliskWorkContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t pharaoh_obelisk_add_progress(PharaohObeliskWorkContext *c, int32_t building_id); /* 0x004E5B20 */
void pharaoh_obelisk_walker_work_tick(PharaohObeliskWorkContext *c, int32_t building_id,
    int32_t walker_id, uint8_t done_action);                                              /* 0x004E5D10 */

#endif
