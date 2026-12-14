#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "building/BuildingRecord.h"
#include "walker/RecordQueries.h"
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"

enum { DockRegistryCapacity = 10 };

typedef struct SunTemplePartDefinition {
    int32_t size;
    uint8_t reserved[0x30];
} SunTemplePartDefinition;

typedef struct ConstructionCancelState {
    uint8_t currentWindow; /* 0x00E38DDA */
    int32_t editorConstructionTool; /* 0x006059E8 */
    int32_t canalConnectorDragStarted; /* 0x006059E4 */
    int32_t footprintEndX; /* 0x006059DC */
    int32_t footprintStartX; /* 0x006059E0 */
    int32_t monumentSelections; /* 0x006059D4 */
    int32_t footprintStartY; /* 0x006059D8 */
    int32_t ferryState; /* 0x00BCA310 */
    int32_t ferryFirstBuilding; /* 0x00BC9800 */
    uint8_t redrawRequested; /* 0x00E38DCA */
} ConstructionCancelState;

typedef struct HouseExpansionRecord {
    uint8_t state;
    uint8_t reserved[2];
    uint8_t size;
    uint8_t houseIsMerged;
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved2[2];
    int32_t gridOffset;
    int16_t buildingType;
    int16_t subtype;
    uint8_t reserved3[8];
    int16_t housePopulation;
    uint8_t reserved4[0x54 - 0x1e];
    int16_t inventory[12];
    uint8_t reserved5[0x7e - 0x6c];
    uint8_t noSpaceToExpand;
    uint8_t reserved6[BuildingRecordSize - 0x7f];
} HouseExpansionRecord;

typedef struct WorkshopInputState {
    int32_t *treasury;
    int32_t *goldDelivered;
    int32_t *goldDeliveryTotal;
    int32_t scenarioMode;
    uint32_t tutorialScenario;
    uint8_t missionId;
    uint8_t *tutorialGoldComplete;
    void (*setTutorialFlag)(void *userData, int32_t flag);
    void *userData;
} WorkshopInputState;

/* Complete typed translation of native 0x004D5BC0. The native scans the
 * records at 0x007999D8 and stores the anchor
 * at 0x00EA6010/14 of the current player. */
void CityFindTypeD1Anchor(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t *anchorX, int32_t *anchorY);
void BuildingsResetRuntimeFields(
    BuildingRecord buildings[BuildingRecordCount]);
void BuildingsMigrateRecordLayout(
    BuildingRecord buildings[BuildingRecordCount]);
void MonumentsResetRuntimeFields(
    BuildingRecord buildings[BuildingRecordCount],
    int32_t pyramidStyle, const int32_t *pyramidPartCounts,
    const int32_t *mastabaPartCounts, int32_t *sphinxCompleted);

typedef void (*BuildingConstructionAddToMapContext)(void *userData,
    int32_t player, int32_t buildingType, int32_t buildingId,
    int32_t x, int32_t y, int32_t size, int32_t updateImage,
    int32_t reserved);

void CityRebuildBuildingTilesAndWalkerChains(
    const BuildingRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    const int32_t *buildingProperties, const int32_t *currentPlayer,
    int32_t *constructionSize,
    BuildingConstructionAddToMapContext addToMap, void *userData);

struct BuildingStorageRecord;

typedef struct ShipwrightOrderRecord {
    int32_t rank;
    uint8_t reserved[0x18];
} ShipwrightOrderRecord;


typedef struct BuildingRepairQueueEntry {
    uint8_t active;
    uint8_t reserved[0x17];
    int32_t buildingId;
} BuildingRepairQueueEntry;

typedef struct FireSearchState {
    int32_t bestUnassignedDistance; /* 0x0078D7F8 */
    int32_t searchRemaining; /* 0x0078D800 */
    int32_t distanceX; /* 0x00D3B4FC */
    int32_t distanceY; /* 0x00D3B4F8 */
} FireSearchState;

int32_t BuildingIsMansion(
    const BuildingRecord *buildings, int32_t buildingId);
int32_t DockRegistryIndex(int32_t dockCount,
    const int16_t dockIds[DockRegistryCapacity],
    int32_t buildingId);
void BuildingUpdateHighestIds(
    const BuildingRecord buildings[BuildingRecordCount],
    const struct BuildingStorageRecord storages[200],
    int32_t *highestId, int32_t *highestIdEver,
    int32_t *highestStorage);
void BuildingsDecayHousesCovered(
    BuildingRecord buildings[BuildingRecordCount],
    int32_t highestId);
void BazaarUpdateSupply(
    BuildingRecord buildings[BuildingRecordCount],
    int32_t highestId, const HouseModel *houseModels,
    int32_t bazaarId, int32_t radius,
    int32_t *distanceX, int32_t *distanceY); /* 0x00D3B4FC/0x00D3B4F8 */
void CityRatingsProsperityCap(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t highestId, const HouseModel *houseModels,
    int32_t *prosperityCap);
uint32_t BuildingHouseCanExpand(
    HouseExpansionRecord buildings[BuildingRecordCount],
    const uint32_t *terrain, const int16_t *buildingIds,
    const int32_t directionOffsets[4], const int32_t *tileOffsets,
    const int32_t expansionDeltas[8], int32_t buildingId,
    int32_t tileCount, int32_t *expansionX, int32_t *expansionY);
int32_t BuildingHouseCollectExpansionStock(
    HouseExpansionRecord buildings[BuildingRecordCount],
    const uint32_t *terrain, const int16_t *buildingIds,
    const int32_t *tileOffsets, int32_t mapOrigin,
    int32_t expansionX, int32_t expansionY,
    int32_t buildingId, int32_t tileCount,
    uint32_t stockTotals[12]);
void BuildingHouseRepairMapPosition(
    HouseExpansionRecord buildings[BuildingRecordCount],
    const int16_t *buildingIds, int32_t buildingId,
    int32_t gridStart, int32_t gridWidth, int32_t gridHeight,
    int32_t gridBorderSize, uint32_t *repairAttempts,
    uint32_t *repairFailures);
int32_t BuildingMaintenanceGetClosestBurningRuin(
    const BuildingRecord buildings[BuildingRecordCount],
    const int16_t *burningBuildingIds, int32_t burningBuildingCount,
    int32_t x, int32_t y, FireSearchState *search);
uint32_t BuildingAdvisorOptionCategory(uint32_t buildingType);
int32_t LaborerPyramidSetLayoutTarget(
    WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t walkerId, int32_t buildingId, int32_t pyramidStyle,
    const int32_t *mastabaFirstPartBySize,
    const int32_t *pyramidFirstPartBySize);
int32_t BuildingIsWaterLiftFootprint(
    const int16_t *buildingIds,
    const BuildingRecord *buildings,
    const int32_t footprintOffsets[4], int32_t gridOffset);
uint8_t LibraryMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t CaesareumMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t MausoleumMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t SunTempleMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t LighthouseMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t AbuSimbelMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId); /* 0x00401B40 */
void BuildingDestinationCountersRebuild(
    BuildingRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount]);
int32_t BuildingStoresTreasuryFunds(
    const BuildingRecord *buildings, int32_t buildingId);
int32_t BuildingWorkshopAddInput(
    BuildingRecord *buildings, int32_t buildingId,
    int32_t amount, int32_t resource,
    WorkshopInputState *state);
int32_t BuildingHasSpecialServiceKind(
    const BuildingRecord *buildings, int32_t buildingId);
bool TempleUpgradePresent(
    const BuildingRecord *buildings, int32_t buildingId,
    uint32_t upgrade);
bool FarmHasWaterAccess(
    const BuildingRecord *buildings, int32_t buildingId);
int32_t QuarryImageGroup(int32_t resource);
uint8_t BuildingTypeIsMonument(int32_t buildingType);
int32_t BuildingSubtype(
    const BuildingRecord *buildings, int32_t buildingId);
void MausoleumEntryTile(
    const BuildingRecord *buildings, int32_t buildingId,
    int32_t *x, int32_t *y);
int32_t SunTemplePartSize(
    const BuildingRecord *buildings, int32_t buildingId,
    const SunTemplePartDefinition *partDefinitions);
uint8_t SunTempleAccessTile(
    const BuildingRecord *buildings, int32_t buildingId,
    const SunTemplePartDefinition *partDefinitions,
    int32_t *x, int32_t *y);
bool ShipIsDocked(const WalkerQueryRecord *walkers,
    const BuildingRecord *buildings, int32_t walkerId);
void ConstructionFerryCancel(int32_t *constructionState,
    BuildingRecord *buildings, int32_t buildingId);
bool ConstructionCancel(ConstructionCancelState *state,
    BuildingRecord *buildings);
void BuildingRepairQueueRemove(
    const BuildingRecord *buildings, int32_t buildingId,
    BuildingRepairQueueEntry repairQueue[10]);
/* The native debug string at 0x005DBBA0. */
extern const char buildingRepairQueueFullMessage[];
typedef void (*BuildingRepairDebugOutput)(
    void *userData, const char *message);
void BuildingRepairQueueAdd(
    BuildingRecord *buildings, int32_t buildingId,
    BuildingRepairQueueEntry repairQueue[10],
    BuildingRepairDebugOutput outputDebug, void *userData);
int32_t ShipwrightOrderRank(
    const BuildingRecord *buildings, int32_t buildingId,
    const ShipwrightOrderRecord *orders);
int32_t ShipFindBestDock(
    const BuildingRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const ShipwrightOrderRecord *orders, int32_t walkerId);
typedef void (*BuildingTileResolver)(void *context, int32_t x,
    int32_t y, uint8_t size, int16_t *resultX, int16_t *resultY);
void TransportAssignDock(
    const BuildingRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    const ShipwrightOrderRecord *orders, int16_t *slotWalkers,
    int32_t selectedWalkerId, int32_t walkerId,
    BuildingTileResolver resolveTile, void *resolveContext);
int32_t ShipwrightBoatDestination(
    BuildingRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    uint32_t boatType);
void BuildingToggleOrdersView(BuildingRecord *buildings,
    int32_t buildingId, uint8_t *redrawRequested);
int32_t BuildingServiceNeedBooth(
    const BuildingRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled);
int32_t BuildingServiceNeedSenetHouse(
    const BuildingRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled);
int32_t BuildingServiceNeedWater(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedSchool(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedLibrary(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedDentist(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedPhysician(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedApothecary(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedMortuary(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedCourthouse(
    const BuildingRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingObeliskPartNumber(
    const BuildingRecord *buildings, int32_t id);
int32_t BuildingHouseTaxIncome(
    const BuildingRecord *buildings, int32_t id);
int32_t BuildingTypeGroupIndex(int32_t type);
int32_t BuildingGroupIndex(
    const BuildingRecord *buildings, int32_t id);
int32_t BuildingTypeInList(
    const BuildingRecord *buildings, int32_t id,
    const int32_t *zeroTerminatedTypes);
int32_t BuildingFollowLink(
    const BuildingRecord *buildings, int32_t id);
int32_t BuildingMainPartId(
    const BuildingRecord *buildings, int32_t id);
uint8_t CityBuildingsHasTreasury(
    const BuildingRecord *buildings, int32_t highestId);
uint8_t BuildingIsFoodFarm(
    const BuildingRecord *buildings, int32_t id);
uint8_t BuildingIsCropFarm(
    const BuildingRecord *buildings, int32_t id);
uint8_t BuildingTypeIsFarm(int32_t type);
uint8_t BuildingIsFarm(
    const BuildingRecord *buildings, int32_t buildingId);
uint32_t BuildingResourceIsPermitted(
    const BuildingRecord *buildings, int32_t buildingId,
    const int16_t *resourcePermissions);
uint8_t WalkerTypeIsDangerousAnimal(int32_t type);
uint8_t WalkerTypeIsBoat(int32_t type);
uint8_t BuildingTypeAllowedOnFloodplain(int32_t type);
int32_t BuildingServiceNeedEducation(
    const BuildingRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled);
int32_t BuildingServiceNeedBandstand(
    const BuildingRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled, int32_t thirdEnabled);
int32_t BuildingServiceNeedPavilion(
    const BuildingRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled, int32_t thirdEnabled);
uint8_t BuildingIsNotMonument(
    const BuildingRecord *buildings, int32_t id);
int32_t BuildingCountActiveTypeB6(
    const BuildingRecord *buildings, int32_t highestId);
/* Native 0x00443080 scans records 1..highest id 0x0078D790 at 0x007999D8. */
int32_t BuildingCountWorkshopsUsingResource(
    const BuildingRecord *buildings, int32_t highestId,
    uint32_t resource);
void BuildingAdjustHouseSentiment(
    BuildingRecord *buildings, int8_t delta);
int32_t LevelMapGetHouseCountForLevel(
    const BuildingRecord *buildings, int32_t threshold);
void BuildingClearAll(
    BuildingRecord buildings[BuildingRecordCount],
    int32_t *highestIdEver, int32_t *extraSequence);
void CityLocustsStart(
    BuildingRecord buildings[BuildingRecordCount],
    int32_t *countdown);
void VictoryUpdateWinHouseCount(
    const BuildingRecord buildings[BuildingRecordCount],
    const int32_t *winHouseLevel /* 0x00784C38 */,
    int32_t *winHouseCount /* 0x00EADB28 */);
int32_t BuildingLiftHasWater(
    const BuildingRecord *buildings, int32_t id,
    const uint32_t *terrain, const int32_t firstOffsets[4],
    const int32_t secondOffsets[4]);
int32_t HouseCheckDesirability(
    const BuildingRecord *buildings,
    const HouseModel *houseModels, int32_t id);
void EntertainerUpdateShowDays(
    const WalkerQueryRecord *walkers,
    BuildingRecord *buildings, int32_t walkerId);
int32_t FormationLegionAtBuilding(
    const int16_t *buildingIdGrid,
    const BuildingRecord *buildings, int32_t gridOffset);
void GameTickUpdateTombMaterialRequests(
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingRecord buildings[BuildingRecordCount],
    uint8_t *smallRoyalTombRequest, uint8_t *mediumRoyalTombRequest,
    uint8_t *largeRoyalTombRequest, uint8_t *grandRoyalTombRequest);
int32_t BuildingMarketMaxFoodStock(
    const BuildingRecord *buildings, int32_t buildingId,
    const int32_t *resourceIds, int32_t resourceCount);
int32_t BuildingMarketMaxGoodsStock(
    const BuildingRecord *buildings, int32_t buildingId);
void HouseServiceDecayTaxCollector(
    BuildingRecord *buildings, int32_t highestId);
void HousePopulationRebuildList(
    const BuildingRecord *buildings, int32_t highestId,
    int16_t *houseIds, int32_t *houseCount);
void BuildingRefreshMoneyValues(
    BuildingRecord *buildings,
    const volatile int32_t *highestId,
    uint32_t (*moneyValueForBuilding)(void *userData, int32_t buildingId),
    void *userData);
int32_t HousePopulationClosestWithRoom(
    const BuildingRecord *buildings, int32_t highestId,
    int32_t x, int32_t y,
    int32_t *distanceX, int32_t *distanceY); /* 0x00D3B4FC/0x00D3B4F8 */
int32_t HousePopulationAdd(
    BuildingRecord *buildings,
    const HouseModel *houseModels,
    CityRecord *player, int32_t requested);
int32_t HousePopulationRemove(
    BuildingRecord *buildings,
    CityRecord *player, int32_t requested);
int32_t HousePopulationCalculateTypes(
    const BuildingRecord *buildings, int32_t highestId,
    CityRecord *player);
