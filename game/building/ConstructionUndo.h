#pragma once
#include "map/SurfaceTiles.h"

typedef struct ConstructionUndoContext {
    MapBuildingUndo *buildingUndo; /* live 4000, backup 525, ids 525 */
    const int32_t *currentTool;   /* 0x006059E8 */
    int32_t *savedTool;           /* 0x00BC9690 */
    uint32_t *costs;               /* 0x00BC95F4, 36 DWORDs */
    uint32_t *undoCursor;         /* 0x00BC9684 */
    uint32_t *undoTicks;          /* 0x00BC9688 */
    uint32_t *undoReady;          /* 0x00BC968C */
    const uint32_t *liveImages;   /* 0x00B7482C */
    const uint32_t *liveTerrain;  /* 0x00AF598C */
    uint32_t *savedImages;        /* 0x00A1126C */
    uint32_t *savedTerrain;       /* 0x009DE62C */
    /* Native copy order: canal water, footprint, edge and the fourth byte
       grid, each to its undo owner. */
    const uint8_t *liveBytes[4];  /* 0x00AE8E7C, 0x00B285CC, 0x00B67D1C, 0x00ADC36C */
    uint8_t *savedBytes[4];       /* 0x009D1B1C, 0x009B84FC, 0x009AB9EC, 0x009C500C */
} ConstructionUndoContext;

/* Complete00484F60. Actual aligned native buffers required. State2 aborts
   after clearing; state6 disables availability but still copies/returns1. */
uint32_t ConstructionBackupMap(const ConstructionUndoContext *);
