#pragma once
#include "building/TypeQueries.h"
#include "map/RoadNetworkTypes.h"
#include "map/GridGeometry.h"

typedef struct RoadAccessMap {
    const uint32_t *terrain;                    /* 0x00AF598C */
    const int32_t *routingDistance;            /* 0x00EED760 */
    const uint8_t *regionColor;                /* 0x00A76AEC */
    const RoadNetworkRank *preferredRegions; /* player record +0x46AC */
    const int32_t (*perimeterOffsets)[24];     /* 0x005CC9E0 */
    const int32_t (*coordinateOffsets)[24][2]; /* 0x005CCE98 */
    int32_t origin;                             /* 0x00BCA2D8 */
    int32_t *resultX;                          /* 0x00D3B4E4 */
    int32_t *resultY;                          /* 0x00D3B4E0 */
    int32_t width;                              /* 0x00BCA2D0 */
    int32_t height;                             /* 0x00BCA2D4 */
    int32_t *lastTile;                         /* 0x00BC9768 */
} RoadAccessMap;

typedef struct MastabaEntranceRow {
    int32_t entry;
    uint8_t reserved04[124];
} MastabaEntranceRow;
typedef struct PyramidEntranceRow {
    int32_t entry;
    uint8_t reserved04[956];
} PyramidEntranceRow;
typedef struct PyramidEntranceDirection {
    int32_t direction;
    int32_t native04;
} PyramidEntranceDirection;
typedef struct SpecialEntryMap {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const MastabaEntranceRow *mastabaEntries; /* 0x005F5498 */
    const PyramidEntranceRow *pyramidEntries; /* 0x005F3878 */
    const PyramidEntranceDirection *layoutDirections; /* 0x005E4EF8 */
    const int32_t *pyramidStyle; /* 0x005E4EF4 */
    const int32_t *origin; /* 0x00BCA2D8 */
} SpecialEntryMap;

uint32_t BuildingFindAccess(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size);
uint32_t BuildingFindWideAccess(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size);
uint32_t BuildingHasAccessNeighbor(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size);
uint32_t MapClosestRoadWithinRadius(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size,int32_t radius,uint32_t skip);
uint32_t MapRoadExistsWithinDistance(const RoadAccessMap *map,
    int32_t x,int32_t y,uint32_t size,int32_t distance);
uint8_t BuildingSpecialEntry(const SpecialEntryMap *map,
    int32_t buildingId,uint32_t *tile,int32_t *x,int32_t *y);
int32_t MapSphinxAccessTile(int32_t mapGridStart,
    int32_t x,int32_t y,int32_t *resultX,int32_t *resultY);
