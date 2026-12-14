#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "walker/RecordQueries.h"
#include "building/ModelTypes.h"

enum { BuildingRecordSize = 0x108 };
enum { BuildingRecordCount = 4000 };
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

typedef struct BuildingTypeRecord {
    uint8_t state;
    uint8_t player;
    uint8_t reservedId;
    uint8_t size;
    uint8_t houseIsMerged;
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved[2];
    int32_t gridOffset;
    int16_t buildingType;
    int16_t subtype;
    union {
        int16_t loadsStored;
        uint8_t roadNetworkId;
    };
    int16_t serialNumber;
    int16_t housesCovered;
    int16_t laborShare; /* workers the labor pass assigns; below 1 the overlay flags no labor */
    int16_t housePopulation;
    int16_t housePopulationRoom;
    int16_t distanceFromEntry;
    union {
        uint8_t reserved2[0x26 - 0x22];
        struct { uint8_t accessReserved[2]; uint16_t accessFailureTicks; };
    };
    int16_t roadAccessX;
    int16_t roadAccessY;
    int16_t walkerId;
    int16_t walkerId2;
    int16_t immigrantWalkerId;
    int16_t walkerId4;
    uint8_t walkerSpawnDelay; /* cleared when a guild may spawn a walker */
    uint8_t reserved3;
    uint8_t walkerRoamDirection; /* random first direction: 0, 2, 4 or 6 */
    union { uint8_t farmWaterAccess;
        uint8_t waterAccessState; /* lifts: 2 source found, 1 propagated; wells: 1 */ };
    uint8_t reserved4[2];
    int16_t prevPartBuildingId;
    union { int16_t nextStorageBuildingId, nextPartBuildingId; };
    union { int16_t storageLinkAmount, loadsStoredRender; };
    uint8_t reserved5;
    uint8_t hasWellAccess; /* set by the well coverage pass */
    int16_t numWorkers;
    uint8_t laborCategory;
    uint8_t resourceId;
    union {
        uint8_t reserved6[0x4e - 0x44];
        struct {
            uint8_t hasRoadAccess;
            uint8_t reserved7[0x4e - 0x45];
        };
        /* Signed WORDs reduced by the nearby service walkers and the burning
           ruin timer that a fireman resets to 32. */
        struct {
            uint8_t riskReserved[2];
            int16_t damageRisk, fireRisk, ruinTimer;
            uint8_t isFireProof;
            uint8_t spawnWaitRandom; /* low nibble + 10 is a new criminal's wait */
        };
    };
    uint8_t taxCollectorService;
    uint8_t reserved8;
    int16_t formationId;
    int16_t houseStockBeforeInventory; /* slot -1 of the house food lookup */
    union {
        int16_t houseFood[8];
        int16_t houseInventory[12]; /* the house stock slots merged and split with it */
        int16_t guildMaterialStock; /* construction guilds; gates 004612C0 at 400 */
        struct { int16_t foodReserved; int16_t granaryFood[9]; };
        /* Stock WORDs from +0x56: granary food by resource id, bazaar supplies
           by market slot; slot -1 reads the WORD before them. */
        struct { int16_t stockSlotNone; int16_t stockSlots[36]; };
        int32_t abuSimbelStage;
        int32_t sunTempleVariant; /* native DWORD54 */
        int32_t monumentRegistration; /* the monument a placed part belongs to */
        /* 0x00401F70 draws each Abu Simbel part whose byte at +0x61 is set. */
        /* The bazaar's luxury supplies (pottery, jewelry, linen, beer) as one array. */
        /* Completion message flags by monument kind (0x0046F200 sets, 0x004D3DA0 clears). */
        struct { uint8_t monumentReserved[0x60 - 0x54]; uint8_t abuSimbelCompletionShown;
            uint8_t monumentReserved2[0x68 - 0x61]; uint8_t complexCompletionShown;
            uint8_t monumentReserved3[0x74 - 0x69]; uint8_t mausoleumCompletionShown;
            uint8_t monumentReserved4[0x80 - 0x75]; uint8_t pyramidCompletionShown;
            uint8_t monumentReserved5[0x9d - 0x81]; uint8_t royalTombCompletionShown; };
        struct { uint8_t bazaarReserved[0x9e - 0x54]; int16_t bazaarSupply[4];
            uint8_t bazaarReserved2[0xac - 0xa6];
            uint8_t bazaarFetchSlot; /* market slot the bazaar buyer fetches */ };
        struct { uint8_t abuSimbelReserved[0x61 - 0x54];
            uint8_t abuSimbelBuiltParts[12]; };
        struct {
        uint8_t pyramidSizeVariant;
        uint8_t pyramidWorkPhase;
        union { struct { uint8_t pyramidWorkColumn,pyramidWorkRow; }; uint16_t granaryFreeSpace; };
        union {
            int32_t monumentStage;
            struct {
                uint8_t pyramidTargetLayers;
                uint8_t pyramidRamp1Height, pyramidRamp2Height;
                uint8_t pyramidPrepMask;
            };
        };
        union { int32_t monumentWorkerId;
            int32_t guildActiveTask; /* cleared when a tomb artisan dies */
            struct { int16_t pyramidWorkerXA, pyramidWorkerYA; }; };
        union { uint8_t reserved9[4]; int32_t royalTombProgress;
            int32_t monumentIsRoot; /* 1 on the part that anchors the monument */
            struct { int16_t pyramidWorkerXB, pyramidWorkerYB; }; };
        union {
            struct { union { int16_t pyramidWorkerId;
                int16_t wharfCatches; /* catches waiting to be unloaded */ };
                uint8_t reserved10[2]; };
            uint32_t complexProgressFlags;
        };
        union { int32_t originX, royalTombChamberKind;
            uint32_t pyramidWorkerImage; };
        /* Royal tomb parts: 0x00545C30, 0x0054FBA0, 0x00556480 and 0x00559130
           copy six neighbour offsets to +0x6C and three remaining-work counts
           to +0x84 from the tomb object. 0x00547870 opens the neighbours; the
           work ticks from 0x004233F0 and 0x004223F0 read the remaining work
           of stage s at +0x80 + 4*s. */
        union { struct { int32_t royalTombNeighbourOffsets[6];
                int32_t royalTombRemainingWork[3]; };
        struct {
        union { int32_t originY; uint32_t pyramidTransientImage;
            /* House access levels the service overlays and tooltips read. */
            struct { uint8_t houseBoothAccess, houseBandstandAccess, housePhysicianAccess,
                housePavilionAccess; }; };
        union {
            uint8_t reserved11[0x84 - 0x70];
            struct { uint32_t mausoleumOrientation; uint8_t mausoleumReserved[0x10]; };
            /* House service coverage the overlays 0x00433ED0 and 0x00434400 read. */
            struct { uint8_t houseCourthouseAccess, houseSenetAccess, houseSchoolAccess,
                    houseLibraryAccess, houseReserved, houseDentistAccess, /* housePhysicianAccess is the other health input */
                    houseApothecaryAccess;
                uint8_t houseWaterService; /* water coverage the tooltip grades at 80/16/0 */
                uint8_t houseMortuaryAccess;
                uint8_t houseGodAccess[5]; /* temple access per god */
                uint8_t houseReserved2;
                uint8_t houseFoodVariety; /* food types eaten this month */ int8_t houseEntertainment;
                uint8_t houseEducationLevel; /* 1..3 */ uint8_t houseHealthLevel; int8_t houseGodCount; };
        };
        union { int16_t houseEvolveWord; /* house evolve WORD; the boat id is boatWalkerId */
            struct { uint8_t houseReserved3; uint8_t houseEvolveText; /* set by the evolve text update */ }; };
        union { uint8_t reserved12[0x8c - 0x86]; struct { uint8_t houseZooAccess; uint8_t houseDiseaseState, houseReserved4[4]; }; };
        int32_t houseTaxIncome;
        }; };
        union {
            uint8_t reserved13[8];
            struct { uint32_t royalTombView; uint8_t royalTombCompletedImage,royalReserved[3]; };
        };
        int32_t royalTombStock;
        union { uint8_t reserved14[2]; struct { uint8_t royalTombClosedImage,royalReserved2; }; };
        int16_t bazaarPotterySupply;
        int16_t bazaarJewelrySupply;
        int16_t bazaarLinenSupply;
        int16_t bazaarBeerSupply;
        union { uint8_t assignedWalkerCount; uint8_t activeShowCount; };
        union { uint8_t jugglerShowDays; uint8_t farmLaborDays; uint8_t dockBusyTicks; };
        union { uint8_t musicianShowDays; uint8_t monumentLaborDays; };
        union { uint8_t templeUpgrade;
            uint8_t industryPauseDays; /* counted down by the production update */
            uint8_t bazaarLinenBuyerEnabled; /* lets a bazaar send its linen buyer */
            uint8_t dancerShowDays; /* 32 after a walker of type 0x11 performs */ };
        union { uint8_t orientation;
            uint8_t statueOrientation; /* 0..3, upgrade 004D4180 rotates it */
            struct { uint8_t industryOrientation, industryReserved[2];
                uint8_t industryCurseDays; /* blocks production while nonzero */ };
        };
        int16_t dockWalkerIds[3];
        union { int16_t boatWalkerId; int16_t farmLaborerId; int16_t traderWalkerId;
            int16_t boatOrder; /* shipwright: boat type with the order bits */ };
        int16_t shipwrightBoatId;
        };
        struct {
            uint8_t granaryReserved[2];
            union { int16_t granaryResourceStored[36];
                int16_t resourceStock[36]; /* per resource in a granary or bazaar */ };
            uint8_t granaryReserved2[0xb6 - 0x9e];
            int16_t thirdStorageWalkerId; /* third warehouseman of a yard or granary */
        };
        struct {
            union { int16_t farmProgress;
                int16_t nativeCropsVariant; /* native crops: tile variant bit */
                int16_t industryProgress; /* production progress, capped at 200 or 400 */ };
            uint8_t farmReserved[0xb8 - 0x56];
        };
    };
    uint32_t moneyValue;
    uint8_t houseHungerMonths; /* months without food, up to 3 */
    uint8_t ruinHasPlague;
    union { uint8_t reserved15[0xc1 - 0xbe];
        struct { union { uint8_t houseDesirabilityByte; int8_t houseDesirability; }; uint8_t demolitionMarked, hasWaterNearby; };
    };
    uint8_t storageId;
    union { uint8_t reserved16[2];
        struct { int8_t houseSentiment; /* signed BYTE, 50 when allocated */ uint8_t problemFlag; }; };
    int32_t linkedFerryBuildingId;
    int16_t monumentRemainingBlocks;
    uint8_t ferryQueueId;
    uint8_t repairQueueId;
    int16_t secondaryInputStock;
    int16_t secondaryResourceModel;
    union {
        uint8_t reserved17[0x0c];
        struct { uint32_t venueGridOffset; int32_t venueOrientation, venueHasPlaza; };
    };
    int32_t ordersView;
    union { uint8_t reserved18[0xfc - 0xe0];
        struct { int32_t firstResourceRow; int32_t houseCrimeRisk; int32_t houseMalariaRisk,housePlagueDistance,houseDiseaseCountdown,waterDistance,marshDistance; };
    };
    int32_t housePlagueRisk;
    int32_t problemOverlayFlags; /* bits the problems overlay draws as status icons */
    int16_t destinationWalkerCount;
    int16_t destinationPayloadTotal;
} BuildingTypeRecord;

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
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t *anchorX, int32_t *anchorY);
void BuildingsResetRuntimeFields(
    BuildingTypeRecord buildings[BuildingRecordCount]);
void BuildingsMigrateRecordLayout(
    BuildingTypeRecord buildings[BuildingRecordCount]);
void MonumentsResetRuntimeFields(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t pyramidStyle, const int32_t *pyramidPartCounts,
    const int32_t *mastabaPartCounts, int32_t *sphinxCompleted);

typedef void (*BuildingConstructionAddToMapContext)(void *userData,
    int32_t player, int32_t buildingType, int32_t buildingId,
    int32_t x, int32_t y, int32_t size, int32_t updateImage,
    int32_t reserved);

void CityRebuildBuildingTilesAndWalkerChains(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    const int32_t *buildingProperties, const int32_t *currentPlayer,
    int32_t *constructionSize,
    BuildingConstructionAddToMapContext addToMap, void *userData);

struct BuildingStorageRecord;

typedef struct ShipwrightOrderRecord {
    int32_t rank;
    uint8_t reserved[0x18];
} ShipwrightOrderRecord;

typedef struct HousePopulationPlayerMetrics {
    uint8_t reserved[0x2708];
    int32_t peopleInHutsAndShanties;
    int32_t peopleInManorsAndUp;
    uint8_t reserved2[8];
    int32_t lastUsedHouseAdd;
    int16_t lastUsedHouseRemove;
    uint8_t reserved3[0x463c - 0x271e];
    int32_t peopleInHuts;
    int32_t peopleInResidencesAndUp;
} HousePopulationPlayerMetrics;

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
    const BuildingTypeRecord *buildings, int32_t buildingId);
int32_t DockRegistryIndex(int32_t dockCount,
    const int16_t dockIds[DockRegistryCapacity],
    int32_t buildingId);
void BuildingUpdateHighestIds(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const struct BuildingStorageRecord storages[200],
    int32_t *highestId, int32_t *highestIdEver,
    int32_t *highestStorage);
void BuildingsDecayHousesCovered(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId);
void BazaarUpdateSupply(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId, const HouseModel *houseModels,
    int32_t bazaarId, int32_t radius,
    int32_t *distanceX, int32_t *distanceY); /* 0x00D3B4FC/0x00D3B4F8 */
void CityRatingsProsperityCap(
    const BuildingTypeRecord buildings[BuildingRecordCount],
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
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int16_t *burningBuildingIds, int32_t burningBuildingCount,
    int32_t x, int32_t y, FireSearchState *search);
uint32_t BuildingAdvisorOptionCategory(uint32_t buildingType);
int32_t LaborerPyramidSetLayoutTarget(
    WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t walkerId, int32_t buildingId, int32_t pyramidStyle,
    const int32_t *mastabaFirstPartBySize,
    const int32_t *pyramidFirstPartBySize);
int32_t BuildingIsWaterLiftFootprint(
    const int16_t *buildingIds,
    const BuildingTypeRecord *buildings,
    const int32_t footprintOffsets[4], int32_t gridOffset);
uint8_t LibraryMonumentWorkerActive(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t CaesareumMonumentWorkerActive(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t MausoleumMonumentWorkerActive(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t SunTempleMonumentWorkerActive(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t LighthouseMonumentWorkerActive(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId);
uint8_t AbuSimbelMonumentWorkerActive(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId); /* 0x00401B40 */
void BuildingDestinationCountersRebuild(
    BuildingTypeRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount]);
int32_t BuildingStoresTreasuryFunds(
    const BuildingTypeRecord *buildings, int32_t buildingId);
int32_t BuildingWorkshopAddInput(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t amount, int32_t resource,
    WorkshopInputState *state);
int32_t BuildingHasSpecialServiceKind(
    const BuildingTypeRecord *buildings, int32_t buildingId);
bool TempleUpgradePresent(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    uint32_t upgrade);
bool FarmHasWaterAccess(
    const BuildingTypeRecord *buildings, int32_t buildingId);
int32_t QuarryImageGroup(int32_t resource);
uint8_t BuildingTypeIsMonument(int32_t buildingType);
int32_t BuildingSubtype(
    const BuildingTypeRecord *buildings, int32_t buildingId);
void MausoleumEntryTile(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *x, int32_t *y);
int32_t SunTemplePartSize(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const SunTemplePartDefinition *partDefinitions);
uint8_t SunTempleAccessTile(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const SunTemplePartDefinition *partDefinitions,
    int32_t *x, int32_t *y);
bool ShipIsDocked(const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId);
void ConstructionFerryCancel(int32_t *constructionState,
    BuildingTypeRecord *buildings, int32_t buildingId);
bool ConstructionCancel(ConstructionCancelState *state,
    BuildingTypeRecord *buildings);
void BuildingRepairQueueRemove(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    BuildingRepairQueueEntry repairQueue[10]);
/* The native debug string at 0x005DBBA0. */
extern const char buildingRepairQueueFullMessage[];
typedef void (*BuildingRepairDebugOutput)(
    void *userData, const char *message);
void BuildingRepairQueueAdd(
    BuildingTypeRecord *buildings, int32_t buildingId,
    BuildingRepairQueueEntry repairQueue[10],
    BuildingRepairDebugOutput outputDebug, void *userData);
int32_t ShipwrightOrderRank(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const ShipwrightOrderRecord *orders);
int32_t ShipFindBestDock(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const ShipwrightOrderRecord *orders, int32_t walkerId);
typedef void (*BuildingTileResolver)(void *context, int32_t x,
    int32_t y, uint8_t size, int16_t *resultX, int16_t *resultY);
void TransportAssignDock(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    const ShipwrightOrderRecord *orders, int16_t *slotWalkers,
    int32_t selectedWalkerId, int32_t walkerId,
    BuildingTileResolver resolveTile, void *resolveContext);
int32_t ShipwrightBoatDestination(
    BuildingTypeRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    uint32_t boatType);
void BuildingToggleOrdersView(BuildingTypeRecord *buildings,
    int32_t buildingId, uint8_t *redrawRequested);
int32_t BuildingServiceNeedBooth(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled);
int32_t BuildingServiceNeedSenetHouse(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled);
int32_t BuildingServiceNeedWater(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedSchool(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedLibrary(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedDentist(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedPhysician(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedApothecary(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedMortuary(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingServiceNeedCourthouse(
    const BuildingTypeRecord *buildings, int32_t id, int32_t enabled);
int32_t BuildingObeliskPartNumber(
    const BuildingTypeRecord *buildings, int32_t id);
int32_t BuildingHouseTaxIncome(
    const BuildingTypeRecord *buildings, int32_t id);
int32_t BuildingTypeGroupIndex(int32_t type);
int32_t BuildingGroupIndex(
    const BuildingTypeRecord *buildings, int32_t id);
int32_t BuildingTypeInList(
    const BuildingTypeRecord *buildings, int32_t id,
    const int32_t *zeroTerminatedTypes);
int32_t BuildingFollowLink(
    const BuildingTypeRecord *buildings, int32_t id);
int32_t BuildingMainPartId(
    const BuildingTypeRecord *buildings, int32_t id);
uint8_t CityBuildingsHasTreasury(
    const BuildingTypeRecord *buildings, int32_t highestId);
uint8_t BuildingIsFoodFarm(
    const BuildingTypeRecord *buildings, int32_t id);
uint8_t BuildingIsCropFarm(
    const BuildingTypeRecord *buildings, int32_t id);
uint8_t BuildingTypeIsFarm(int32_t type);
uint8_t BuildingIsFarm(
    const BuildingTypeRecord *buildings, int32_t buildingId);
uint32_t BuildingResourceIsPermitted(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const int16_t *resourcePermissions);
uint8_t WalkerTypeIsDangerousAnimal(int32_t type);
uint8_t WalkerTypeIsBoat(int32_t type);
uint8_t BuildingTypeAllowedOnFloodplain(int32_t type);
int32_t BuildingServiceNeedEducation(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled);
int32_t BuildingServiceNeedBandstand(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled, int32_t thirdEnabled);
int32_t BuildingServiceNeedPavilion(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled, int32_t thirdEnabled);
uint8_t BuildingIsNotMonument(
    const BuildingTypeRecord *buildings, int32_t id);
int32_t BuildingCountActiveTypeB6(
    const BuildingTypeRecord *buildings, int32_t highestId);
/* Native 0x00443080 scans records 1..highest id 0x0078D790 at 0x007999D8. */
int32_t BuildingCountWorkshopsUsingResource(
    const BuildingTypeRecord *buildings, int32_t highestId,
    uint32_t resource);
void BuildingAdjustHouseSentiment(
    BuildingTypeRecord *buildings, int8_t delta);
int32_t LevelMapGetHouseCountForLevel(
    const BuildingTypeRecord *buildings, int32_t threshold);
void BuildingClearAll(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t *highestIdEver, int32_t *extraSequence);
void CityLocustsStart(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t *countdown);
void VictoryUpdateWinHouseCount(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int32_t *winHouseLevel /* 0x00784C38 */,
    int32_t *winHouseCount /* 0x00EADB28 */);
int32_t BuildingLiftHasWater(
    const BuildingTypeRecord *buildings, int32_t id,
    const uint32_t *terrain, const int32_t firstOffsets[4],
    const int32_t secondOffsets[4]);
int32_t HouseCheckDesirability(
    const BuildingTypeRecord *buildings,
    const HouseModel *houseModels, int32_t id);
void EntertainerUpdateShowDays(
    const WalkerQueryRecord *walkers,
    BuildingTypeRecord *buildings, int32_t walkerId);
int32_t FormationLegionAtBuilding(
    const int16_t *buildingIdGrid,
    const BuildingTypeRecord *buildings, int32_t gridOffset);
void GameTickUpdateTombMaterialRequests(
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingTypeRecord buildings[BuildingRecordCount],
    uint8_t *smallRoyalTombRequest, uint8_t *mediumRoyalTombRequest,
    uint8_t *largeRoyalTombRequest, uint8_t *grandRoyalTombRequest);
int32_t BuildingMarketMaxFoodStock(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const int32_t *resourceIds, int32_t resourceCount);
int32_t BuildingMarketMaxGoodsStock(
    const BuildingTypeRecord *buildings, int32_t buildingId);
void HouseServiceDecayTaxCollector(
    BuildingTypeRecord *buildings, int32_t highestId);
void HousePopulationRebuildList(
    const BuildingTypeRecord *buildings, int32_t highestId,
    int16_t *houseIds, int32_t *houseCount);
void BuildingRefreshMoneyValues(
    BuildingTypeRecord *buildings,
    const volatile int32_t *highestId,
    uint32_t (*moneyValueForBuilding)(void *userData, int32_t buildingId),
    void *userData);
int32_t HousePopulationClosestWithRoom(
    const BuildingTypeRecord *buildings, int32_t highestId,
    int32_t x, int32_t y,
    int32_t *distanceX, int32_t *distanceY); /* 0x00D3B4FC/0x00D3B4F8 */
int32_t HousePopulationAdd(
    BuildingTypeRecord *buildings,
    const HouseModel *houseModels,
    HousePopulationPlayerMetrics *player, int32_t requested);
int32_t HousePopulationRemove(
    BuildingTypeRecord *buildings,
    HousePopulationPlayerMetrics *player, int32_t requested);
int32_t HousePopulationCalculateTypes(
    const BuildingTypeRecord *buildings, int32_t highestId,
    HousePopulationPlayerMetrics *player);
