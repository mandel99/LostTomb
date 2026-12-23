#pragma once

#include "assets/SpriteLibraries.h"
#include "map/ImageContext.h"
#include "map/TileAdjacency.h"
#include "map/GridGeometry.h"
#include "map/RingTypes.h"
#include "monuments/PyramidTileQuery.h"
#include "simulation/FloodSimulation.h"

typedef struct PyramidTilePlacement {
    uint8_t found;
    uint8_t reserved[3];
    uint32_t targetBuilding, missingType, missingTile, size;
    uint32_t span, terminalTile, step, anchorTile;
} PyramidTilePlacement;

_Static_assert(sizeof(PyramidTilePlacement)==36 &&
    offsetof(PyramidTilePlacement,anchorTile)==32,
    "native pyramid placement controls EAAE84..EAAEA4");

enum { BuildingUndoCapacity = 525 }; /* records the undo pools hold */

typedef struct MapBuildingUndo {
    const BuildingRecord *live; /* 0x007999D8 */
    BuildingRecord *backup; /* 0x00BA7888 */
    int16_t *ids; /* 0x00BA746C, 525 WORDs */
    uint32_t *count; /* 0x00BC95F0 */
    uint32_t *available; /* 0x00BC9694 */
} MapBuildingUndo;

typedef struct MapSurfaceRenderOperations {
    void *userData;
    void (*projectTile)(void *userData,int32_t x,int32_t y,
        int32_t *screenX,int32_t *screenY); /* 0x004F0BA0 */
    int32_t (*drawMaskedSprite)(void *userData,int32_t image,
        int32_t x,int32_t y,uint32_t mask); /* 0x0053F4F0, receiver 0x00F55BB0 */
} MapSurfaceRenderOperations;

typedef struct MapSurfaceContext {
    MapTerrainView *map;
    const MapGridGeometry *geometry; /* C copy: size BCA2D0/BCA2D4, diamond BCA2E8..BCA2FC */
    const int32_t *borderSize; /* 0x00BCA2DC */
    int32_t *orientation; /* 0x00BCA2E0 */
    const uint32_t *buildingOrientation; /* 0x00E94E04 */
    const uint32_t *editorActive, *forcePavedRoads; /* 0x00605A3C 0x00978D74 */
    const int16_t *scenarioEntryX, *scenarioEntryY, *scenarioExitX, *scenarioExitY;  /* 0x00784C64 0x00784C66 0x00784C68 0x00784C6A */
    int32_t *entryX, *entryY, *exitX, *exitY, *entryTile, *exitTile; /* 0x00BCA318 0x00BCA31C 0x00BCA320 0x00BCA324 0x00BC96C4 0x00BC96C0 */
    MapImageContextRecord *waterContext; /* 0x005CA658, 48 rows */
    MapImageContextRecord *bankContext; /* 0x005CAC58, 8 groups of 24 rows */
    MapImageContextRecord *pavedRoadContext; /* 0x005CC378, 48 rows */
    MapImageContextRecord *dirtRoadContext; /* 0x005CC268, 17 rows */
    const int32_t *rowXStart, *rowXEnd, *rowStartOffset; /* 0x00BC9F24 0x00BC9B94 0x00BC9804 */
    const int8_t *heightValues; /* 0x00AC2D4C */
    int32_t *areaX, *areaY; /* 0x00D3B4E4 0x00D3B4E0 */
    int32_t *areaOffset; /* 0x00BC9768 */
    uint32_t *channelsRefreshPending; /* 0x00BCA328 */
    MapImageContextRecord *faultContext; /* 0x005CBEA8, 17 rows */
    /* Native terrain0x4000 wall tables; retain the earlier field aliases. */
    union { MapImageContextRecord *canalContext, *wallContext; }; /* 0x005CB9D8, 48 rows */
    union { MapImageContextRecord *floodCanalContext, *wallGatehouseContext; }; /* 0x005CBCD8, 15 rows */
    MapImageContextRecord *channelContext; /* 0x005CC678, 16 rows */
    uint32_t *currentTile, *adjacent; /* 0x00BC9768 0x00BC97C0 */
    int32_t *scanX, *scanY; /* 0x00BC9764 0x00BC9760 */
    uint32_t *imageIds; /* 0x00B7482C */
    uint8_t *propertyFlags, *edgeFlags, *canalWater; /* 0x00B285CC 0x00B67D1C 0x00AE8E7C */
    uint8_t *fertility; /* 0x00A509BC */
    const uint8_t *variationTag, *meadowValue, *random; /* 0x00A43EAC 0x00A5D4CC 0x00ACF85C */
    const int16_t *climate; /* 0x00784CB0, low BYTE */
    uint8_t *waterRevalidationPending; /* 0x00BCA30C */
    int16_t *buildingIds; /* 0x00B4E6FC */
    const int16_t *blockedGrid; /* 0x00B350DC native WORD grid, zero test only */
    BuildingRecord *buildings; /* 0x007999D8 */
    FloodTile *const *floodTiles; /* 0x00D05720 */
    const SpriteGroupRecord *groups; /* 0x00F55BB0 */
    const MapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0 */
    uint32_t *placementFailed; /* 0x00BC9734 */
    MapImageContextRecord *floodplainEdges; /* 0x005CBFB8, 26 mutable 16-byte records */
    MapImageSelection *selection; /* 0x00BC9740 */
    const RingOffsetTables *rings; /* 0x0070BAAC */
    const int16_t *distanceOffsets; /* 0x0070C8EC, 624 native WORD offsets */
    const int32_t *sweepCountdown, *sweepStart; /* 0x0078D7B0 0x0078D7AC */
    const uint32_t *pyramidStyle; /* 0x005E4EF4 */
    const PyramidSpecialStageTable *pyramidRegular, *pyramidStyleFive; /* 0x005F6CD0 0x005F6D58 */
    uint32_t *pyramidQueueCount;  /* 0x00EAAF64 */
    uint32_t *pyramidQueue;        /* 0x00EAAC30, four roots */
    const uint32_t *pyramidStage3Offset; /* 0x00EAAF60 */
    const int32_t *pyramidComplexOffsets; /* 0x005F5D08 */
    PyramidTilePlacement *pyramidPlacement; /* 0x00EAAE84 */
    MapBuildingUndo *undo;
    uint32_t *snapshotCalls; /* 0x00BC971C */
    const int32_t *previewCount; /* 0x005CFCDC */
    const int32_t (*previewOffsets)[2]; /* 0x005CFCF0 */
    const MapSurfaceRenderOperations *render; /*required for mode1 */
} MapSurfaceContext;

void MapPlaceRegionImages(MapSurfaceContext *c,
    int32_t building,int32_t x,int32_t y,int32_t width,int32_t height,
    uint32_t image,uint32_t flags);
int32_t MapEmptyRectangleFits(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t width,int32_t height,int32_t mask,
    int32_t requiredImage,uint8_t allowFloodplain);
void MapRefreshEmptyRegion(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,
    uint8_t preserveClear,uint8_t exactRectangle);
void MapRefreshTrees(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapRefreshMeadow(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapSetTreeImage(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t set);
void MapSetMeadowImage(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t set);
void MapSetVegetationImage(MapSurfaceContext *c,uint32_t tile);
uint8_t MapRingIsWooded(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t ring);
void PyramidQueueSurfaceRefresh(MapSurfaceContext *c,int32_t building);
void PyramidPublishSurfaceQueue(MapSurfaceContext *c);
uint8_t PyramidSetConstructionTileImage(MapSurfaceContext *c,
    int32_t building,uint32_t tile,int32_t stage,uint8_t action);
void PyramidMapSegmentUpdate(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t mode,uint32_t mask);
uint32_t MapBuildingUndoCapture(MapBuildingUndo *c,int32_t building);


void MapRefreshSurroundingEmpty(MapSurfaceContext *c,int32_t x,int32_t y,int32_t size);
void MapPlaceSurfaceSquare(MapSurfaceContext *c,uint16_t building,
    int32_t x,int32_t y,int32_t width,int32_t height,uint32_t image,uint32_t flags);
void MapRefreshGardens(MapSurfaceContext *c);
void MapRefreshRocks(MapSurfaceContext *c);
void MapRefreshDunes(MapSurfaceContext *c);
void MapRefreshCanals(MapSurfaceContext *c);
void MapRefreshPavedRegion(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t clear);
void MapRefreshChannelRegion(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t refresh);
void MapAdjacentChannelFlags(MapSurfaceContext *c);
void MapAdjacentAddChannelSide(MapSurfaceContext *c,
    int32_t direction,uint32_t *count);
void MapSetFaultImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void MapRefreshFaults(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapSetRubbleImage(MapSurfaceContext *c,int32_t x,int32_t y);
void MapRefreshRubble(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapSetChannelImage(MapSurfaceContext *c,int32_t full);
void MapUpdateChannelImages(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);


void MapUpdateEntryExitFlags(MapSurfaceContext *c,int32_t remove);
void MapRefreshFloodplain(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapSetFloodplainImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void MapRefreshMarshland(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapSetMarshlandImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void MapRefreshWater(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t expand);
void MapSetWaterImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set);
void MapUpdateDeepwater(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapShrinkDeepwaterAround(MapSurfaceContext *c,int32_t x,int32_t y);
void MapRefreshRoads(MapSurfaceContext *c);
void MapRefreshRoadRegion(MapSurfaceContext *c,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void MapSetRoadImage(MapSurfaceContext *c);
void MapAdjacentAddGatehouseFlags(MapSurfaceContext *c);
void MapRefreshAllTiles(MapSurfaceContext *c);
