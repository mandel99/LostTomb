#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "map/SceneGrid.h"
#include "map/TileAdjacency.h"
#include "map/SurfaceQueries.h"
#include "map/Moisture.h"
#include "map/WaterBuildingImages.h"
#include "map/BuildingAccessQueries.h"

typedef struct FloodTile FloodTile;



typedef uint32_t (*MapTerrainPredicate)(
    uint32_t terrain, void *userData);
typedef int32_t (*MapRoadAccessQuery)(
    void *userData, int32_t x, int32_t y, uint32_t orientation);

typedef struct RoadAccessContext RoadAccessContext;

int32_t MapHasRoadAccessGranary(
    RoadAccessContext *context, int32_t x, int32_t y);

int32_t MapRegionMatchesPredicate(
    const MapTerrainView *map, int32_t x, int32_t y,
    int32_t size, int32_t radius, MapTerrainPredicate predicate,
    void *userData, int32_t *resultX, int32_t *resultY);
uint8_t MapGeneralDirection(
    int32_t fromX, int32_t fromY, int32_t toX, int32_t toY);



typedef struct MapRingActorSearchContext {
    const uint32_t *tileFlags;     /* 0x00AF598C */
    const int16_t *tileActorIds;  /* 0x00B350DC */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8; next WORD+8, type BYTE+0xA */
    uint32_t *searchTile;          /* 0x00BC9768 */
    int32_t gridStart;             /* 0x00BCA2D8 */
    int32_t width;                  /* 0x00BCA2D0 */
    int32_t height;                 /* 0x00BCA2D4 */
} MapRingActorSearchContext;

typedef int32_t (*MapRingTileCallback)(
    uint32_t tile, uint32_t context);

int32_t MapRingActorSearch(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t kindCount, const uint32_t *kinds, uint32_t flagMask,
    int32_t *foundX, int32_t *foundY, int32_t remainingRings,
    int32_t excludedActor);
int32_t MapRingActorStateSearch(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t kindCount, const uint32_t *kinds, uint32_t flagMask,
    int32_t *foundX, int32_t *foundY, int32_t remainingRings,
    int32_t excludedActor, uint32_t actionState,
    int32_t *globalResultY);
int32_t MapSpiralCallbackSearch(
    const MapRingActorSearchContext *state, int32_t x, int32_t y,
    int32_t *foundX, int32_t *foundY, int32_t remainingRings,
    uint32_t callbackContext, MapRingTileCallback callback);

typedef struct MapWaterSearch { /* as 0x004467A0 reads it */
    const int8_t *water;        /* 0x00ED4140 water routing grid */
    const int16_t *walkerIds;  /* 0x00B350DC */
    int32_t origin;             /* 0x00BCA2D8 */
    int32_t minimumX;          /* 0x00BCA2E8 */
    int32_t minimumY;          /* 0x00BCA2EC */
    int32_t maximumX;          /* 0x00BCA2F0 */
    int32_t maximumY;          /* 0x00BCA2F4 */
} MapWaterSearch;

typedef uint32_t (*MapRingVisitor)(
    uint32_t tile, int32_t x, int32_t y, void *context);

void MapVisitDiamondRings(
    const MapGridGeometry *geometry, int32_t centerTile,
    int32_t radius, MapRingVisitor visitor, void *context);
bool MapFindNearestFreeLandTile(
    const MapGridGeometry *geometry, int32_t mapOrigin,
    const int8_t *landRouting, const int16_t *buildingIds,
    int32_t *x, int32_t *y);

/* The native generator globals 0x0046FC80 drives: the DWORD history ring
   0x00D3B1C8 with its index 0x00D3B1C4, the two shift registers 0x00D3B384
   and 0x00D3B380 (saved chunks 41 and 42), and the six derived cells
   0x00D3B378/74/70 from the first and 0x00D3B36C/68/64 from the second.
   RandomGeneratorContext binds the same cells. */
typedef struct MapRandomState {
    uint32_t pool[100];     /* 0x00D3B1C8 */
    int32_t poolIndex;     /* 0x00D3B1C4 */
    uint32_t iv1;           /* 0x00D3B384 */
    uint32_t iv2;           /* 0x00D3B380 */
    uint32_t random13bit;   /* 0x00D3B378 */
    uint32_t random17bit;   /* 0x00D3B374 */
    uint32_t random115bit;  /* 0x00D3B370 */
    uint32_t random23bit;   /* 0x00D3B36C */
    uint32_t random27bit;   /* 0x00D3B368 */
    uint32_t random215bit;  /* 0x00D3B364 */
} MapRandomState;

/* Four primary and four secondary scenario entry points. */
typedef struct ConstructionEntryPoints {
    const int16_t *primaryX; /* 0x00784B64 */
    const int16_t *primaryY; /* 0x00784B6C */
    const int32_t *secondaryX; /* 0x00784CC0 */
    const int32_t *secondaryY; /* 0x00784CD0 */
} ConstructionEntryPoints;



/* A non-floodplain flood tile (+0x18 == 0) blocks a dry footprint cell. */
typedef struct WaterOrientationMap {
    const uint32_t *terrain;                 /* 0x00AF598C */
    const struct FloodTile *const *floodTiles; /* 0x00D05720 */
    const int32_t *origin;                   /* 0x00BCA2D8 */
    const int32_t *width;                    /* 0x00BCA2D0 */
    const int32_t *height;                   /* 0x00BCA2D4 */
    const int32_t *viewOrientation;         /* 0x00BCA2E0 */
    const int32_t *footprintOffsets;        /* 0x005CCCEC */
    const int32_t (*orientationMasks)[9];   /* 0x005DBE48 */
    const int32_t (*accessOffsets)[2];      /* 0x005DBED8 */
    int32_t *rawOrientation;                /* 0x00BC96D8 */
    int32_t *adjustedOrientation;           /* 0x00BC96DC */
} WaterOrientationMap;
extern const int32_t waterSize3FootprintOffsets[9];    /* 0x005CCCEC */
extern const int32_t waterSize3OrientationMasks[4][9]; /* 0x005DBE48 */
extern const int32_t waterSize3AccessOffsets[4][2];    /* 0x005DBED8 */

typedef struct FerryLandingQueries {
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t origin; /* 0x00BCA2D8 */
    int32_t width; /* 0x00BCA2D0 */
    int32_t height; /* 0x00BCA2D4 */
    int32_t viewOrientation; /* 0x00BCA2E0 */
} FerryLandingQueries;



int32_t MapCanPlaceRoadUnderCanal(
    const uint32_t *terrain, const int32_t *imageIds,
    int32_t canalGroupFirstImage, int32_t viewOrientation,
    int32_t tile);
void EditorTileSetFloodplain(uint32_t *terrain,
    const uint8_t *blockedTiles, int32_t mapOrigin,
    int32_t x, int32_t y, int32_t *lastTile, int32_t *terrainChanged);
int32_t MapTerrainHasAdjacentX(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
int32_t MapTerrainHasAdjacentY(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint8_t MapTileIsBuildableForEditorAt(
    const uint32_t *terrain, const int8_t *heightValues, int32_t offset);
int32_t MapWaterCornerAt(
    const uint32_t *terrain, int32_t offset);
int32_t MapDiagonalPairHasMask(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint8_t MapCardinalNeighborCount(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
uint8_t MapDiagonalNeighborCount(
    const uint32_t *terrain, int32_t offset, uint32_t mask);
int32_t MapPatternHasWater(
    const uint32_t *terrain, int32_t mapOrigin, int32_t x, int32_t y,
    const int32_t patternOffsets[][24], int32_t pattern);
int32_t MapPatternHasMask4000(
    const uint32_t *terrain, int32_t mapOrigin, int32_t x, int32_t y,
    const int32_t patternOffsets[][24], int32_t pattern);
uint8_t ConstructionVenuePattern(
    int32_t x, int32_t y, int32_t size,
    const uint8_t *const patternsBySize[4]);

int32_t MapTerrainCountNeighboursMatching(
    const uint32_t *terrain, uint32_t requiredMask,
    uint32_t forbiddenMask, int32_t offset);
void MapTerrainOrArea(MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor);
void MapTerrainAndArea(MapTerrainView *map,
    int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t mask,
    MapAreaCursor *cursor);
void MapTerrainInitializeOutside(
    const MapGridGeometry *geometry, uint32_t *terrain);
int32_t MapFerryLandingAt(
    const FerryLandingQueries *map, int32_t x, int32_t y);
int32_t MapIsFerryLandingAtOffset(
    const FerryLandingQueries *map, int32_t gridOffset);
int32_t MapFindUnmarkedTile(
    const uint8_t *marks, int32_t origin, int32_t width, int32_t height,
    int32_t x, int32_t y, int32_t size, int32_t radius,
    int32_t *resultTile, int32_t *resultX, int32_t *resultY);
int32_t MapFindUnmarkedTileWithinRadius(
    const uint8_t *marks, int32_t origin, int32_t width, int32_t height,
    int32_t x, int32_t y, int32_t size, int32_t maximumRadius,
    int32_t *resultTile, int32_t *resultX, int32_t *resultY);
void MapWaterSupplyClearCanals(
    const uint32_t *terrain, uint8_t *propertyFlags,
    uint8_t *canalWater, uint32_t *imageIds,
    const int16_t *buildingIds,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t gridStart, int32_t gridWidth, int32_t gridHeight,
    int32_t gridBorderSize, int32_t firstDryCanalImage);
void MapPropertyInitAlternateTerrain(
    const uint8_t *randomValues, uint8_t *propertyFlags,
    uint32_t *imageIds, int32_t rowCount,
    const int32_t *rowXStart, const int32_t *rowXEnd,
    const int32_t *rowStartOffset, int32_t firstGrassImage);
void EditorTileClear(uint32_t *terrain,
    uint8_t *overlayValues, uint8_t *propertyFlags,
    int16_t *buildingIds, int16_t *secondaryIds,
    uint8_t *secondaryValues, uint8_t *tileStates,
    int32_t gridStart, int32_t x, int32_t y,
    int32_t *selectedTile, int32_t *changed, int32_t *blocked);
uint32_t EditorTileDeepWaterEdge(
    const uint32_t *terrain, int32_t gridStart, int32_t x, int32_t y);

void MapRandomInit(
    uint8_t randomValues[MapGridWidth * MapGridWidth],
    MapRandomState *random);
uint8_t ConstructionAreaHasEntryPoint(
    const ConstructionEntryPoints *points,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void ConstructionMarkCurrentSquare(
    uint8_t *propertyFlags, int32_t cursorOffset,
    int32_t footprintWidth, int32_t footprintHeight,
    const int32_t squareOffsets[6][6], int32_t *constructionPlaceOk);


int32_t MapWaterDetermineOrientationSize3(
    WaterOrientationMap *map, int32_t x, int32_t y,
    uint8_t rotateWithView);
bool MapWaterFindFreeTile(
    const MapWaterSearch *map, int32_t *x, int32_t *y);

uint32_t MapRegionTerrainCountReached(
    const MapTerrainView *map,int32_t x,int32_t y,int32_t size,
    int32_t radius,uint32_t bits,int32_t required,
    int32_t *resultX,int32_t *resultY);
