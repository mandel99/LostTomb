#ifndef PHARAOH_MONUMENTS_PYRAMID_WORKERS_H
#define PHARAOH_MONUMENTS_PYRAMID_WORKERS_H

#include <stdint.h>

#include "pharaoh/building/construction_support.h"
#include "pharaoh/monuments/image_updates.h"
#include "pharaoh/rendering/monument_spot_animation.h"
#include "pharaoh/monuments/monument_work_spots.h"
#include "pharaoh/monuments/pyramid_construction.h"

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
    PharaohCrtRandom *random;
    PharaohConstructionSupportContext *support; /* 0x004E5840 */
} PharaohObeliskWorkContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t pharaoh_obelisk_add_progress(PharaohObeliskWorkContext *c, int32_t building_id); /* 0x004E5B20 */
void pharaoh_obelisk_walker_work_tick(PharaohObeliskWorkContext *c, int32_t building_id,
    int32_t walker_id, uint8_t done_action);                                              /* 0x004E5D10 */

#endif
