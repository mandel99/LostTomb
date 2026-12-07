#ifndef PHARAOH_WALKER_SERVICE_DISPATCH_LIVE_H
#define PHARAOH_WALKER_SERVICE_DISPATCH_LIVE_H
#include "pharaoh/population/service_provision.h"
#include "pharaoh/population/food_supply_query.h"
#include "pharaoh/simulation/disease.h"
#include "pharaoh/map/terrain_updates_live.h"
#include "pharaoh/building/nearby_service.h"

typedef struct PharaohWalkerServiceDispatch {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohFoodSupplyPlayer *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *physician_amount; /* 0x00707EF8 */
    const int32_t *apothecary_amount; /* 0x007065F8 */
    const int32_t *temple_crime_1,*temple_crime_3; /* 0x00706918,0x00706968 */
    const int32_t *crime_58,*crime_59; /* 0x00706760,0x00707B88 */
    const int32_t *wall_max,*tax_metric; /* 0x009AB9E0,0x009AB9E8 */
    const uint8_t *crime_metric; /* 0x009AB9DC */
    const int32_t *service_channels; /* 0x005DBF70 */
    uint32_t *service_grid; /* 0x00978D9C, service visit grid */
    const PharaohHouseServiceContext *house;
    /* Native third argument is missing in the supplied clean owner prototypes.
       Bind mode-aware implementations; do not silently discard the mode. */
    int32_t (*musician_with_mode)(const PharaohHouseServiceContext *,int32_t,int32_t,int32_t); /* 0x004834D0 */
    int32_t (*dancer_with_mode)(const PharaohHouseServiceContext *,int32_t,int32_t,int32_t); /* 0x004835E0 */
    PharaohDiseaseUpdateContext *disease;
    PharaohWallServiceLive *wall;
    const PharaohNearbyServiceContext *nearby;
} PharaohWalkerServiceDispatch;
int32_t pharaoh_walker_dispatch_service_live(const PharaohWalkerServiceDispatch *c,int32_t id); /* 0x004BAA10 */
#endif
