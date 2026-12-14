#pragma once

#include <stdint.h>

#include "building/Allocation.h"
#include "building/ConstructionLoad.h"
#include "map/SurfaceTiles.h"
#include "monuments/ProgressReports.h"
#include "monuments/PyramidDemolition.h"
#include "monuments/PyramidFrontierSort.h"
#include "monuments/PyramidImages.h"
#include "scenario/SceneRouting.h"

/* Native ramp table 0x005F3878: 48 entries of five DWORDs per size variant. */
typedef struct PyramidRampEntry {
    int32_t part;
    int32_t firstHeight, secondHeight;
    int32_t firstLink, secondLink;
} PyramidRampEntry;
_Static_assert(sizeof(PyramidRampEntry) == 0x14, "native ramp entry");

typedef struct PyramidConstructionContext {
    PyramidSummaryContext *summary;     /* buildings, style (5E4EF4), frontier, part counts */
    PyramidImageContext *images;
    const PyramidDemolitionContext *demolition;
    PyramidFrontierSortState *frontierSort;
    MapSurfaceContext *surface;
    BuildingAllocationContext *allocation;
    ConstructionLoadContext *construction;
    SceneRouting *routing;
    const uint32_t *currentPlayer;            /* 0x00EAAC28 */
    const int32_t *viewOrientation;           /* 0x00BCA2E0 */
    const int32_t *gridStart, *mapWidth, *mapHeight; /* 0x00BCA2D8/D0/D4 */
    uint32_t *terrain;                         /* 0x00AF598C, mapTerrainGrid */
    uint32_t *tileImages;                     /* 0x00B7482C, mapImageGrid */
    const uint8_t *tileRandom;                /* 0x00ACF85C */
    const int32_t *groundImageBase;          /* 0x00F56B54 */
    const int32_t *complexTempleByVariant;  /* 0x005F5D08, read by 0x004ECEA0 */
    const int32_t *variantEntryOffsets;      /* 0x005F5D08 */
    const int32_t *segmentBlocked, *segmentKind; /* 0x00EAAE90/0x00EAAE8C */
    const int32_t *farPartOffsets;           /* 0x005F6B94 */
    const int32_t *stageDistanceMode;        /* 0x005F6B68 */
    const int32_t *cornerDx, *cornerDy;      /* 0x005F6BBC/0x005F6BCC, 4 each */
    const int32_t *cornerOffsets;             /* 0x005F6BDC, 4 tile offsets */
    const uint8_t *stepFlags;                 /* 0x005E68D8, [variant * 6 + row] */
    const int32_t *rampCounts;                /* 0x00570070 */
    const PyramidRampEntry (*ramps)[48]; /* 0x005F3878, 960-byte rows read by 0x004EF200 */
} PyramidConstructionContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void PyramidStartBlockPhase(PyramidConstructionContext *c, int32_t root);   /* 0x004EE5D0 */
void PyramidCheckSitePrepared(PyramidConstructionContext *c, int32_t root); /* 0x004EE630 */
void PyramidBuildRamp(PyramidConstructionContext *c, int32_t part);          /* 0x004EF200 */
void PyramidAddBlock(PyramidConstructionContext *c, int32_t part);           /* 0x004F31F0 */
uint8_t PyramidFindLevelTile(PyramidConstructionContext *c, int32_t root,
    int32_t *x, int32_t *y, uint8_t checkWorkers);                                         /* 0x004F3370 */
int32_t PyramidLevelTile(PyramidConstructionContext *c, int32_t x, int32_t y); /* 0x004F3690 */
uint8_t PyramidLevelOneTile(PyramidConstructionContext *c, int32_t root);   /* 0x004F3850 */
void PyramidConstructionTick(PyramidConstructionContext *c);                 /* 0x004F3890 */
