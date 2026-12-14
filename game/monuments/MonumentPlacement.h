#pragma once

#include <stdint.h>

#include "building/ConstructionSupport.h"
#include "monuments/MausoleumImages.h"
#include "monuments/MausoleumProjection.h"
#include "monuments/PyramidConstruction.h"
#include "monuments/TileRemoval.h"

typedef struct PyramidEntryContext {
    PyramidConstructionContext *pyramid; /* buildings, style, allocation, add-to-map */
    MapBuildingUndo *undo;               /* 0x00485100 */
    const int32_t *diamondXMin, *diamondYMin; /* 0x00BCA2E8/0x00BCA2EC */
    const int32_t *entryOffsets;               /* 0x005700D4, by size variant */
    const int32_t *mastabaEntryOffsets;       /* 0x005700E8, pyramid style 5 */
    const int32_t *entrySize;                  /* 0x005D17A8 */
} PyramidEntryContext;

typedef struct MausoleumPlacementContext {
    BuildingTypeRecord *buildings;
    BuildingAllocationContext *allocation;
    ConstructionSupportContext *support;  /* 0x004F4F80 */
    const MausoleumProjectionContext *projection; /* 0x004DED50 */
    MausoleumImageContext *images;        /* 0x004DFBB0 */
    MapBuildingUndo *undo;                /* 0x00485100 */
    const uint32_t *currentPlayer;              /* 0x00EAAC28 */
    const int32_t *viewOrientation;             /* 0x00BCA2E0 */
    const uint32_t *previewRotation;            /* 0x00702798, WORD >> 13 */
    const int32_t *gridStart;                   /* 0x00BCA2D8 */
} MausoleumPlacementContext;

/* Native corner list of a size variant (0x005F6CD0, style 5: 0x005F6D58):
   `count` part offsets in 8-byte entries. */
typedef struct PyramidCornerList {
    const int32_t (*entries)[2];
    int32_t count;
} PyramidCornerList;

typedef struct PyramidPartsContext {
    PyramidEntryContext *entry;
    ConstructionSupportContext *support;     /* 0x004F4F80 */
    const int32_t *variant;                         /* 0x005E6970 */
    const int32_t (*partOffsets)[2];               /* 0x0056F898, dx/dy per part */
    const int32_t (*mastabaPartOffsets)[2];       /* 0x0056FD18 */
    const PyramidCornerList *cornerLists;   /* 0x005F6CD0 */
    const PyramidCornerList *mastabaCornerLists; /* 0x005F6D58 */
    const int32_t *farmDisplayTileOffsets;       /* footprint stamp 0x004EE6C0 */
    uint32_t *terrain;
    int16_t *buildingIds;
    int32_t *markCursor;                           /* 0x00BC9768 */
} PyramidPartsContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void PyramidMarkCorners(PyramidPartsContext *c, int32_t root);           /* 0x004F3C90 */
void PyramidCreateParts(PyramidPartsContext *c, uint32_t owner, int32_t x,
    int32_t y, int32_t unused, int32_t root);                                                 /* 0x004EE780 */
void PyramidCreateEntryTile(PyramidEntryContext *c, int32_t buildingId); /* 0x004F5F10 */
void MausoleumPlace(MausoleumPlacementContext *c, int32_t x, int32_t y,
    int32_t buildingId, uint8_t preview);                                                   /* 0x004DF9D0 */
