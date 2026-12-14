#pragma once
#include "commerce/StorageQueries.h"
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "commerce/StorageSource.h"
#include "scenario/PlayerRecord.h"

/* Warehouseman walker (Pharaoh.exe 0x0048CE30, type 9) of storage yards and
   granaries with its granary, storage and request searches. Destination
   searches leave their road tile in resultX/resultY. */
typedef struct WarehousemanLive {
    void *userData;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*cartImage)(void *,int32_t); /* 0x0048B4A0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*followLink)(void *,int32_t); /* 0x00475B50, result unused */
    uint8_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    void (*gatheringRank)(void *,int32_t,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *); /* 0x0045B880 */
    int32_t (*findSource)(void *,int32_t,int32_t,int32_t); /* 0x0045BB50 */
    uint32_t (*monumentDestination)(void *,int32_t,int32_t,uint32_t,uint32_t); /* 0x0045F7B0 */
    uint32_t (*industryDestination)(void *,uint32_t,uint32_t,uint32_t); /* 0x0045EAB0 */
    uint32_t (*foodDestination)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045D9E0 */
    int32_t (*gettingDestination)(void *,int32_t,int32_t,int32_t); /* 0x0045DCC0 */
    uint32_t (*storageDestination)(void *,uint32_t,uint32_t,uint32_t,uint32_t); /* 0x0045ACF0 */
    int32_t (*requestDestination)(void *,int32_t,int32_t,int32_t); /* 0x0045F450 */
    int32_t (*gettingSource)(void *,int32_t); /* 0x0045DE80 */
    int32_t (*storageDeliver)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B2A0 */
    int32_t (*granaryAdd)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045E220 */
    int32_t (*workshopAdd)(void *,int32_t,int32_t,int32_t); /* 0x0045FE20 */
    int32_t (*recruiterAdd)(void *,int32_t,int32_t,int32_t); /* 0x00460890 */
    void (*unload)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0048CAA0 */
    int32_t (*takeFood)(void *,int32_t,int32_t); /* 0x0045E150 */
    int32_t (*granaryRemove)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045E360 */
    int32_t (*storageWithdraw)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B570 */
    uint32_t (*chooseDestination)(void *,int32_t,int32_t); /* 0x0048AE50 */
    int32_t (*nearest)(void *,int32_t,const int32_t *,int32_t); /* 0x004B28F0, 1-based */
    int32_t (*distance)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x0045DC50 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
    const uint8_t *roadNetworks; /* 0x00A76AEC, per tile */
    const CityRecord *players; /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *editorActive; /* 0x00784BBC */
    const int32_t *highestBuilding; /* 0x0078D790 */
    const BuildingModelRecord *buildingModels; /* 0x00705EA4 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    int32_t *candidateCount; /* 0x0096E6B0 */
    int32_t *candidateTiles; /* 0x0096E6B4 */
    int32_t *candidateBuildings; /* 0x00972534 */
    const int16_t *granaryList; /* 0x0078D8D4 */
    const int32_t *granaryCount; /* 0x0078D9A0 */
    uint32_t *pickedFood; /* 0x0078D99C */
    const BuildingStorageRecord *slots; /* 0x007900B8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int8_t (*cartOffsets)[2]; /* 0x005DC23C, 8 pairs */
    const WalkerTypeProperties *walkerTypes; /* 0x007090CC */
    BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} WarehousemanLive;

int32_t GranaryTakeFoodLive(const WarehousemanLive *c, int32_t getter, int32_t source); /* 0x0045E150 */
int32_t GranaryGettingDestinationLive(const WarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network); /* 0x0045DCC0 */
int32_t GranaryGettingSourceLive(const WarehousemanLive *c, int32_t getter); /* 0x0045DE80 */
int32_t BuildingRequestDestinationLive(const WarehousemanLive *c, int32_t walker,
    int32_t resource, int32_t network); /* 0x0045F450 */
void WalkerWarehousemanUnloadLive(const WarehousemanLive *c, int32_t amount,
    int32_t walker, int32_t network, int32_t finish); /* 0x0048CAA0 */
void WalkerWarehousemanActionLive(const WarehousemanLive *c); /* 0x0048CE30 */
