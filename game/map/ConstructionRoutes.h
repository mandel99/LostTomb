#pragma once
#include "map/TerrainQueries.h"
#include "simulation/FloodSimulation.h"

typedef struct ConstructionRouteQueries {
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *imageIds; /* 0x00B7482C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    FloodTile *const *floodTiles; /* 0x00D05720 */
    const int8_t *heightValues; /* 0x00AC2D4C */
    const uint8_t *propertyFlags; /* 0x00B285CC */
    const uint32_t *distances; /* 0x00EED760, the distance builder's storage */
    uint32_t *roadFlags; /* 0x00BC97C0, eight DWORDs; only cardinal slots change */
    const int32_t *canalImage; /* 0x00F56B84 */
    const int32_t *floodplainImage; /* 0x00F56C34 */
    const int32_t *floodplainRoadImage; /* 0x00F56CD4 */
    const int32_t *plazaRoadImage; /* 0x00F5695C */
    const int32_t *pavedRoadImage; /* 0x00F56C44 */
    const int32_t *dirtRoadImage; /* 0x00F56C94 */
} ConstructionRouteQueries;

typedef struct ConstructionRouteContext {
    const ConstructionRouteQueries *queries;
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    const uint8_t *routing; /* 0x00EE0C50, current native routing-cost grid */
    uint32_t *distances; /* 0x00EED760, 51984 cells */
    uint32_t *queue; /* 0x00F203A0, 51984 cells */
    uint8_t *marks; /* 0x00EAE010, 51984 bytes */
    uint32_t *start; /* 0x00EAE004 */
    uint32_t *head; /* 0x00EAE00C */
    uint32_t *tail; /* 0x00EAE008 */
    uint32_t *calls; /* 0x00EADFD4 */
} ConstructionRouteContext;

/* Complete0047E0D0/0047E090/0051C510/0051C630 and0051B680/0051C790.
   Real shared bordered maps, pointer objects, lookup groups, scratch and queue
   required. No invented border/ID/cycle limits. Crossing exposes logical AL. */
uint32_t MapAdjacentRoadCount(const ConstructionRouteQueries *,uint32_t);
uint8_t MapRoadHasCrossing(const uint32_t *terrain,int32_t tile);
uint32_t MapCanPlaceRoadOnCanalObject(
    const ConstructionRouteQueries *,uint32_t);
uint32_t MapCanPlaceCanalOnRoad(
    const ConstructionRouteQueries *,uint32_t);
uint32_t MapConstructionDistances(
    const ConstructionRouteContext *,int32_t x,int32_t y,int32_t mode);
uint32_t MapConstructionWallDistances(
    const ConstructionRouteContext *,int32_t x,int32_t y);

struct FerryMapContext;
/* Bind the same native EED760/F203A0/EAE004/008/00C and BC97C0 owners
   already used by ferries. Other world fields/marks/counter remain caller
   inputs; no replacement buffers are allocated or zero defaults installed. */
void ConstructionRoutesBindShared(ConstructionRouteContext *,
    ConstructionRouteQueries *,const struct FerryMapContext *);
/* First-image view of the actual loaded native eight-byte sprite groups. */
void ConstructionRoutesBindGroups(ConstructionRouteQueries *,
    const int32_t *imageGroupFirst);
