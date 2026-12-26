#pragma once

#include "building/ModelTypes.h"
#include "building/OccupancyQuery.h"
#include "building/TypeQueries.h"
#include "city/FoodRate.h"
#include "commerce/EmpireQueries.h"
#include "core/PercentageScale.h"
#include "map/TileAdjacency.h"
#include "scenario/PlayerRecord.h"



typedef struct FoodSupplyQueryContext {
    /* 4000 native 264-byte rows. */
    const BuildingRecord *buildings; /* 0x007999D8 */
    /* Laborers are the DWORD at +20. */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    /* Player records 0x49D8 bytes apart. */
    const CityRecord *players; /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *firstRatioPrice; /* 0x0078D66C */
    const uint32_t *secondRatioPrice; /* 0x0078D668 */
    /* 61 rows, 106 bytes apart. */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    /* 36 DWORDs per route. */
    const EmpireTradeAmounts *routeLimits; /* 0x0077646C, the yearly route limits */
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    uint32_t *currentTile; /* 0x00BC9768 */
    const uint8_t *soilValues; /* 0x00A5D4CC */
    /* 8-byte rows. */
    const MapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0 */
    OccupancyState *occupancy; /* Real terrain/object grids and offsets. */
} FoodSupplyQueryContext;

typedef struct FoodSupplyQueryResult {
    PercentageScaleStatus status;
    int32_t value;
} FoodSupplyQueryResult;

/* Native00447530. Defined return is full signed EAX. Initial signed IDIV
 * overflow is reported before later calls/stores; no native EAX is claimed on
 * that fault. All pointers bind the same live city/building/empire/map owners. */
FoodSupplyQueryResult CityFoodSupplyQuery(
    const FoodSupplyQueryContext *context);

/* Whole native00489050/00489110/00488140 C support, with actual x87 PC/RC
 * and FTOL conversion. configured consumes the native low BYTE only. Native
 * ECX was forwarded to helpers whose completed algorithms do not read it. */
int32_t FoodSupplyAreaQuality(const FoodSupplyQueryContext *,
    int32_t x, int32_t y, int32_t columns, int32_t rows);
int32_t FoodSupplyFarmQuality(const FoodSupplyQueryContext *,
    int32_t building);
int32_t FoodSupplyFarmCapacity(const FoodSupplyQueryContext *,
    int32_t building, uint8_t configured);
