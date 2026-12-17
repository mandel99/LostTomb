#pragma once
#include "building/TypeQueries.h"
#include "building/WorkCamp.h"
#include "monuments/GuildSpawners.h"
#include "military/RecruiterSpawn.h"
#include "building/FarmHarvest.h"
#include "map/WaterBuildingImages.h"
#include "map/NativeLeafQueries.h"
#include "runtime/RandomGenerator.h"
#include "scenario/PlayerRecord.h"

/* Complete target routine 00462180, with explicit bindings for the live
 * state and original helper owners. */
typedef struct WalkerGenerationLiveState {
    BuildingRecord *buildings; /* 0x007999D8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const int32_t *highestBuilding; /* 0x0078D790 */
    int32_t *soldiersAvailable; /* 0x00BCB9AC */
    int32_t *specialSpawned; /* 0x0078D584 */
    uint8_t *resetPlayerFlag; /* 0x00BCA348 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    RoadAccessContext *road; /* shared D3B4E4/D3B4E0 result */
    WalkerCreateContext *create;
    WorkCampContext *camp;
    GodEffectContext *patrol;
    GuildSpawnContext *guild;
    FarmHarvestContext *farm;
    WaterSupplyImageContext *waterSupply;
    RecruiterSpawnContext *recruiter;
    const WaterTargetContext *water;
    MapSurfaceContext *surface;
    const TutorialCompletionContext *tutorial;
    const int8_t *desirability; /* 0x00AC2D4C */
    const uint8_t *waterImageFlags; /* 0x00ACF85C */
    uint32_t *imageGrid; /* 0x00B7482C */
    const int32_t *waterImageBase; /* 0x00F569D4 */
    const int32_t *tutorialOverride; /* 0x00E38EBC */
    const int8_t *missionId; /* 0x00E38EA8 */
    const int32_t *tutorialMission; /* 0x00579600 */
    const uint8_t *tutorialBlocked; /* 0x007027C4 */
    const uint8_t *tutorialReady; /* 0x007027C3 */
    int32_t *tutorialCounter; /* 0x0078D828 */
    const uint8_t *treesFound; /* 0x00978D98 */
    const uint8_t *reedsFound; /* 0x00978D9A */
    RandomGeneratorContext *random; /* 00D3B364,00D3B1C8,00D3B1C4 */
    /* Shipwright and ferry owners: adapters share the live road result. */
    const int32_t *freeBoats; /* 0x00605A0C */
    const WalkerTypeProperties *walkerTypes; /* 0x007090CC */
    int32_t *ferryPathWords; /* 0x009784DC, 11 DWORD stride */
    int32_t (*boatDestination)(void *,uint32_t); /* 0x00460EA0 */
    uint8_t (*boatNeeded)(void *,int32_t *); /* 0x00460FB0 */
    uint8_t (*boatOrderPop)(void *,int32_t,int32_t *); /* 0x00460F70 */
    uint32_t (*waterNext)(void *,int32_t,int32_t,uint32_t); /* 0x004806C0 */
    void (*boatInitTransport)(void *,int32_t); /* 0x004620C0 */
    void (*boatInitCombat)(void *,int32_t); /* 0x00461F90 */
    int32_t (*ferryAllocate)(void *); /* 0x0046F140 */
    int32_t *priestNameCounters[5]; /* 0x00D056A0 to 0x00D056B0 by god; native order is reversed */
    int32_t (*templeRoad)(void *,int32_t,int32_t,int32_t); /* 0x00480460 */
    const int32_t *marketFoodCount; /* 0x00F53DD8 */
    const int32_t *marketFoods; /* 0x00F53DDC */
    const int32_t *marketTick; /* 0x0078D7C4 */
    uint8_t (*marketImage)(void *,int32_t); /* 0x004673C0 */
    void (*marketSupply)(void *,int32_t,int32_t); /* 0x00455CC0 */
    int32_t (*marketDestination)(void *,int32_t,uint8_t,int32_t *,uint8_t *); /* 0x00456FC0 */
    const BuildingStorageRecord *storages; /* 0x007900B8 */
    int32_t (*granaryRoad)(void *,int32_t,int32_t); /* 0x004806A0 */
    /* 0045B880 lies outside the 439-function pack: explicit native owner
       adapter, with six independent DWORD output cells in native order. */
    void (*storageRequests)(void *,int32_t,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *,int32_t *); /* 0x0045B880 */
    int32_t (*storageSend)(void *,int32_t,int32_t,bool); /* 0045BF00 / 0045CE90 */
    int32_t (*yardAmount)(void *,int32_t,int32_t); /* 0x0045D510 */
    void (*storageRemove)(void *,int32_t,int32_t,int32_t,int32_t,bool); /* 0045B570 / 0045E360 */
    int32_t (*storageCount)(void *,int32_t,int32_t); /* 0x0045BB30 */
    void (*storageChoose)(void *,int32_t,int32_t,int32_t,uint8_t *,uint8_t *,uint32_t *); /* 0x004611D0 */
    void *user;
    uint32_t (*timeGetTime)(void *); /* IAT 0x0056F22C */
    void (*afterBuilding)(void *, int32_t id); /* diagnostics only; may be NULL */
    /* Existing industry clean owner uses a separate compact view; integration
       adapters bind 00455BF0/00455C30 with native building IDs. */
    int32_t (*produced)(void *,int32_t); /* 0x00455BF0 */
    void (*startProduction)(void *,int32_t); /* 0x00455C30 */
    /* Additional owners with state outside this module's reconstructed fields. */
    void (*nativeCrops)(void *,int32_t); /* 0x0047C260 */
    void (*recruitType)(void *,int32_t); /* 0x004B76B0 */
    void (*recruitSoldier)(void *,int32_t); /* 0x004B70C0, prior batch owner */
} WalkerGenerationLiveState;
/* Native logical void return. Original incidental EAX is not modeled. */
void WalkerGenerationLive(WalkerGenerationLiveState *c);
