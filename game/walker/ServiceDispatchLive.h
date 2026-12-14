#pragma once
#include "population/ServiceProvision.h"
#include "population/FoodSupplyQuery.h"
#include "simulation/Disease.h"
#include "map/TerrainUpdatesLive.h"
#include "building/NearbyService.h"
#include "scenario/PlayerRecord.h"

typedef struct WalkerServiceDispatch {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *physicianAmount; /* 0x00707EF8 */
    const int32_t *apothecaryAmount; /* 0x007065F8 */
    const int32_t *templeCrime1,*templeCrime3; /* 0x00706918,0x00706968 */
    const int32_t *crime58,*crime59; /* 0x00706760,0x00707B88 */
    const int32_t *wallMax,*taxMetric; /* 0x009AB9E0,0x009AB9E8 */
    const uint8_t *crimeMetric; /* 0x009AB9DC */
    const int32_t *serviceChannels; /* 0x005DBF70 */
    uint32_t *serviceGrid; /* 0x00978D9C, service visit grid */
    const HouseServiceContext *house;
    /* Native third argument is missing in the supplied clean owner prototypes.
       Bind mode-aware implementations; do not silently discard the mode. */
    int32_t (*musicianWithMode)(const HouseServiceContext *,int32_t,int32_t,int32_t); /* 0x004834D0 */
    int32_t (*dancerWithMode)(const HouseServiceContext *,int32_t,int32_t,int32_t); /* 0x004835E0 */
    DiseaseUpdateContext *disease;
    WallServiceLive *wall;
    const NearbyServiceContext *nearby;
} WalkerServiceDispatch;
int32_t WalkerDispatchServiceLive(const WalkerServiceDispatch *c,int32_t id); /* 0x004BAA10 */
