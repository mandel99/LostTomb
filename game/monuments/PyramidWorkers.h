#pragma once

#include <stdint.h>

#include "building/ConstructionSupport.h"
#include "monuments/ImageUpdates.h"
#include "rendering/MonumentSpotAnimation.h"
#include "monuments/MonumentWorkSpots.h"
#include "monuments/PyramidConstruction.h"
#include "walker/TileChain.h"

typedef struct MonumentWorkerMotionContext {
    WalkerQueryRecord *walkers;
    BuildingTypeRecord *buildings;
    const int32_t *currentWalkerId;    /* 0x00D056F8 */
    WalkerTileChainContext *tileChains;
    const uint32_t *mapOrigin;          /* 0x00BCA2D8 */
    const uint32_t *viewOrientation;    /* 0x00BCA2E0 */
    const uint32_t *pyramidStyle;       /* 0x005E4EF4 */
    const int16_t *buildingIdGrid;     /* 0x00B4E6FC */
    const int32_t *neighborOffsets;     /* 0x005700F4, four rows of three DWORDs */
    const uint32_t *pyramidPartCounts; /* 0x0056F7D8 */
    const uint32_t *mastabaPartCounts; /* 0x0056F7EC */
    const int32_t *pyramidShapes;       /* 0x005E4EF8, two DWORDs per entry */
    const int32_t *mastabaShapes;       /* 0x005E6578, two DWORDs per entry */
} MonumentWorkerMotionContext;

typedef struct MonumentLayoutPair MonumentLayoutPair;

typedef struct PyramidWorkSelectionEntry {
    int32_t partOffset;
    int32_t position;
} PyramidWorkSelectionEntry;

typedef struct PyramidWorkerSelectionContext {
    MonumentWorkerMotionContext *motion;
    PyramidSummaryContext *summary;
    PyramidFrontierSortState *frontierSort;
    const MonumentLayoutPair *pyramidPairs; /* 0x005F5F38, 78 per size */
    const MonumentLayoutPair *mastabaPairs; /* 0x005F5D58, 20 per size */
    const PyramidWorkSegment *workSegments; /* 0x005F5CA8, six rows read by 0x004F2190 */
    const PyramidWorkSelectionEntry *pyramidSelection; /* 0x005F4B38 */
    const PyramidWorkSelectionEntry *mastabaSelection; /* 0x005F5498 */
} PyramidWorkerSelectionContext;

/* Complete verified PascalCase transfers of native entries. */
void MonumentWorkerBeginTravel(
    MonumentWorkerMotionContext *context, int32_t walkerId,
    int32_t buildingId, uint16_t position, uint8_t selectAction); /* 0x004F02F0 */
void PyramidWorkerSelectPiece(
    PyramidWorkerSelectionContext *context, int32_t walkerId,
    uint8_t refreshPosition, uint8_t failedState,
    uint8_t readyState, uint8_t travellingState);                /* 0x004F0EF0 */
int32_t PyramidFindWaitingMason(
    PyramidWorkerSelectionContext *context, int32_t buildingId,
    uint8_t detachWaiting);                                       /* 0x004F29E0 */
void PyramidStonemasonArrivePart(
    PyramidWorkerSelectionContext *context, int32_t walkerId); /* 0x004F2230 */
void PyramidLaborerDeliverBlock(
    PyramidWorkerSelectionContext *context, int32_t walkerId); /* 0x004F2960 */
void PyramidLaborerPairWithMason(
    PyramidWorkerSelectionContext *context, int32_t walkerId); /* 0x004F2CF0 */
void PyramidWalkerWalkOnRamp(
    PyramidWorkerSelectionContext *context, int32_t walkerId, int32_t mode,
    uint8_t failedState, uint8_t readyState);                    /* 0x004F04D0 */

/* Complete verified PascalCase transfer of native 0x004F1D10. */
uint8_t MonumentWorkerAdvanceTravel(
    MonumentWorkerMotionContext *context, int32_t walkerId, int16_t amount);

/* Complete verified PascalCase transfer of native 0x004F2410. */
void MonumentWorkerSnapToTarget(
    MonumentWorkerMotionContext *context, int32_t walkerId);

/* Complete typed C translation of Pharaoh.exe 0x004EF3A0: a carpenter on a
   ramp slot waits 30 ticks, then builds the ramp and leaves (action 0x0B). */
void PyramidCarpenterWorkTick(PyramidConstructionContext *c,
    WalkerQueryRecord *walkers, int32_t part, int32_t walkerId);

typedef struct SunTempleWorkContext {
    BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    const int32_t *partKinds;             /* 0x00601DE4, 13 DWORDs per part, 100 parts */
    MonumentWorkSpotContext *spots; /* 0x00420240 */
    MonumentImageContext *images;   /* 0x00541920 */
} SunTempleWorkContext;

/* Complete typed C translation of Pharaoh.exe 0x00541DE0: one work tick of a
   sun temple part; completed stage groups set flags in the root DWORD +0x64. */
void SunTempleWalkerWorkTick(SunTempleWorkContext *c, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);

/* Native obelisk work spot entry (0x00586B08 for type 0xCF, else 0x0058FE48). */
typedef struct ObeliskWorkEntry {
    int32_t part;
    int32_t walkerType;
    MonumentSpotAnimation *spot;
    int32_t reserved;
} ObeliskWorkEntry;

typedef struct ObeliskWorkContext {
    BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    ObeliskWorkEntry *smallEntries;   /* 0x00586B08, 10 rows (type 0xCF) */
    ObeliskWorkEntry *largeEntries;   /* 0x0058FE48, 18 rows */
    const MonumentAnimScript *scripts; /* 0x0041FCA0 */
    int32_t scriptCount;
    CrtRandom *random; /* 0x00604950 */
    ConstructionSupportContext *support; /* 0x004E5840 */
} ObeliskWorkContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t ObeliskAddProgress(ObeliskWorkContext *c, int32_t buildingId); /* 0x004E5B20 */
void ObeliskWalkerWorkTick(ObeliskWorkContext *c, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);                                              /* 0x004E5D10 */
