#ifndef PHARAOH_BUILDING_CONSTRUCTION_UNDO_H
#define PHARAOH_BUILDING_CONSTRUCTION_UNDO_H
#include "pharaoh/map/surface_tiles.h"

typedef struct PharaohConstructionUndoContext {
    PharaohMapBuildingUndo *building_undo; /* live 4000, backup 525, ids 525 */
    const int32_t *current_tool;   /* 0x006059E8 */
    int32_t *saved_tool;           /* 0x00BC9690 */
    uint32_t *costs;               /* 0x00BC95F4, 36 DWORDs */
    uint32_t *undo_cursor;         /* 0x00BC9684 */
    uint32_t *undo_ticks;          /* 0x00BC9688 */
    uint32_t *undo_ready;          /* 0x00BC968C */
    const uint32_t *live_images;   /* 0x00B7482C */
    const uint32_t *live_terrain;  /* 0x00AF598C */
    uint32_t *saved_images;        /* 0x00A1126C */
    uint32_t *saved_terrain;       /* 0x009DE62C */
    /* Native copy order: canal water, footprint, edge and the fourth byte
       grid, each to its undo owner. */
    const uint8_t *live_bytes[4];  /* 0x00AE8E7C, 0x00B285CC, 0x00B67D1C, 0x00ADC36C */
    uint8_t *saved_bytes[4];       /* 0x009D1B1C, 0x009B84FC, 0x009AB9EC, 0x009C500C */
} PharaohConstructionUndoContext;

/* Complete00484F60. Actual aligned native buffers required. State2 aborts
   after clearing; state6 disables availability but still copies/returns1. */
uint32_t pharaoh_construction_backup_map(const PharaohConstructionUndoContext *);
#endif
