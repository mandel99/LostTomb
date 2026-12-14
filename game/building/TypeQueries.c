#include "building/TypeQueries.h"
#include "building/FerryLinkIds.h"
#include "walker/WalkerActionIds.h"
#include "commerce/ResourceIds.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerMotionIds.h"
#include "building/BuildingTypeIds.h"
#include "ui/WindowIds.h"
#include "core/MemoryFill.h"
#include "commerce/WorkshopInputIds.h"
#include "religion/GodIds.h"

/* Complete one-callee C translation of Pharaoh.exe 0x0046A230. */
void BuildingClearAll(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t *highestIdEver, int32_t *extraSequence)
{
    MemoryFillBytes((uint32_t *)(void *)buildings,
        (uint32_t)(sizeof(*buildings) * BuildingRecordCount), 0);
    *highestIdEver = 0;
    *extraSequence = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E6EB0. */
void CityLocustsStart(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t *countdown)
{
    *countdown = -1;
    BuildingAdjustActiveRating004e8e80(buildings, -15);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004F6AD0. */
void VictoryUpdateWinHouseCount(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int32_t *winHouseLevel, int32_t *winHouseCount)
{
    *winHouseCount =
        LevelMapGetHouseCountForLevel(buildings, *winHouseLevel);
}

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord) == BuildingRecordSize &&
    offsetof(BuildingTypeRecord, state) == 0 &&
    offsetof(BuildingTypeRecord, x) == 0x06 &&
    offsetof(BuildingTypeRecord, y) == 0x08 &&
    offsetof(BuildingTypeRecord, gridOffset) == 0x0c &&
    offsetof(BuildingTypeRecord, buildingType) == 0x10 &&
    offsetof(BuildingTypeRecord, subtype) == 0x12 &&
    offsetof(BuildingTypeRecord, housePopulation) == 0x1c &&
    offsetof(BuildingTypeRecord, housePopulationRoom) == 0x1e &&
    offsetof(BuildingTypeRecord, distanceFromEntry) == 0x20 &&
    offsetof(BuildingTypeRecord, roadAccessX) == 0x26 &&
    offsetof(BuildingTypeRecord, roadAccessY) == 0x28 &&
    offsetof(BuildingTypeRecord, walkerId) == 0x2a &&
    offsetof(BuildingTypeRecord, walkerId2) == 0x2c &&
    offsetof(BuildingTypeRecord, immigrantWalkerId) == 0x2e &&
    offsetof(BuildingTypeRecord, walkerId4) == 0x30 &&
    offsetof(BuildingTypeRecord, farmWaterAccess) == 0x35 &&
    offsetof(BuildingTypeRecord, nextStorageBuildingId) == 0x3a &&
    offsetof(BuildingTypeRecord, storageLinkAmount) == 0x3c &&
    offsetof(BuildingTypeRecord, taxCollectorService) == 0x4e &&
    offsetof(BuildingTypeRecord, formationId) == 0x50 &&
    offsetof(BuildingTypeRecord, pyramidSizeVariant) == 0x54 &&
    offsetof(BuildingTypeRecord, pyramidWorkPhase) == 0x55 &&
    offsetof(BuildingTypeRecord, pyramidWorkColumn) == 0x56 &&
    offsetof(BuildingTypeRecord, pyramidWorkRow) == 0x57 &&
    offsetof(BuildingTypeRecord, monumentStage) == 0x58 &&
    offsetof(BuildingTypeRecord, monumentWorkerId) == 0x5c &&
    offsetof(BuildingTypeRecord, pyramidWorkerId64) == 0x64 &&
    offsetof(BuildingTypeRecord, destinationWalkerCount) == 0x104 &&
    offsetof(BuildingTypeRecord, destinationPayloadTotal) == 0x106 &&
    offsetof(BuildingTypeRecord, originX) == 0x68 &&
    offsetof(BuildingTypeRecord, originY) == 0x6c &&
    offsetof(BuildingTypeRecord, houseNative84) == 0x84 &&
    offsetof(BuildingTypeRecord, houseTaxIncome) == 0x8c &&
    offsetof(BuildingTypeRecord, bazaarPotterySupply) == 0x9e &&
    offsetof(BuildingTypeRecord, bazaarJewelrySupply) == 0xa0 &&
    offsetof(BuildingTypeRecord, bazaarLinenSupply) == 0xa2 &&
    offsetof(BuildingTypeRecord, bazaarBeerSupply) == 0xa4 &&
    offsetof(BuildingTypeRecord, runtimeValueA6) == 0xa6 &&
    offsetof(BuildingTypeRecord, runtimeValueA7) == 0xa7 &&
    offsetof(BuildingTypeRecord, runtimeValueA8) == 0xa8 &&
    offsetof(BuildingTypeRecord, templeUpgrade) == 0xa9 &&
    offsetof(BuildingTypeRecord, shipwrightBoatId) == 0xb6 &&
    offsetof(BuildingTypeRecord, moneyValue) == 0xb8 &&
    offsetof(BuildingTypeRecord, ruinHasPlague) == 0xbd &&
    offsetof(BuildingTypeRecord, runtimeValueC1) == 0xc1 &&
    offsetof(BuildingTypeRecord, linkedFerryBuildingId) == 0xc4 &&
    offsetof(BuildingTypeRecord, ferryQueueId) == 0xca &&
    offsetof(BuildingTypeRecord, repairQueueId) == 0xcb &&
    offsetof(BuildingTypeRecord, secondaryInputStock) == 0xcc &&
    offsetof(BuildingTypeRecord, secondaryResourceModel) == 0xce &&
    offsetof(BuildingTypeRecord, housePlagueRisk) == 0xfc,
    "native building record type layout");

/* Complete one-callee C translation of Pharaoh.exe 0x004684E0. */
void BuildingRefreshMoneyValues(
    BuildingTypeRecord *buildings,
    const volatile int32_t *highestId,
    uint32_t (*moneyValueForBuilding)(void *userData, int32_t buildingId),
    void *userData)
{
    int32_t buildingId = 1;
    if (*highestId < 1) return;
    do {
        BuildingTypeRecord *const building = &buildings[buildingId];
        if (building->state == BuildingStateInUse) {
            building->moneyValue = 0;
            if (building->houseSize == 0) {
                building->moneyValue =
                    moneyValueForBuilding(userData, buildingId);
            }
        }
        ++buildingId;
    } while (buildingId <= *highestId);
}

_Static_assert(sizeof(HouseExpansionRecord) == BuildingRecordSize &&
    offsetof(HouseExpansionRecord, gridOffset) == 0x0c &&
    offsetof(HouseExpansionRecord, subtype) == 0x12 &&
    offsetof(HouseExpansionRecord, housePopulation) == 0x1c &&
    offsetof(HouseExpansionRecord, inventory) == 0x54 &&
    offsetof(HouseExpansionRecord, noSpaceToExpand) == 0x7e,
    "native house expansion record layout");

/* Complete C translation of Pharaoh.exe 0x004D3F60. */
void BuildingsResetRuntimeFields(
    BuildingTypeRecord buildings[BuildingRecordCount])
{
    int32_t id;
    for (id = 1; id < BuildingRecordCount; ++id) {
        BuildingTypeRecord *building = &buildings[id];
        switch (building->buildingType) {
        case FerryLanding:
            building->ferryQueueId = building->runtimeValueC1;
            building->runtimeValueC1 = 0;
            building->repairQueueId = 0;
            break;
        case Shipwright:
            building->repairQueueId = building->runtimeValueC1;
            building->runtimeValueC1 = 0;
            building->ferryQueueId = 0;
            break;
        case Bazaar:
        case Granary:
        case StorageYard:
        case BazaarUp:
        case GranaryUp:
        case StorageYardUp:
            building->repairQueueId = 0;
            building->ferryQueueId = 0;
            break;
        default:
            building->runtimeValueC1 = 0;
            building->repairQueueId = 0;
            building->ferryQueueId = 0;
            break;
        }
    }
}

/* 0x004D2FA0 moves whole runs of fields: the older 0xF4-byte record lacked
   the twelve bytes before the bazaar supplies (non-house types only) and the
   eight-byte tail, so the later runs move up. Each run is named by the
   current fields it holds. */
typedef struct LegacyBuildingRegions {
    uint8_t unchanged[0x92];                 /* state .. royalTombView, kept in place */
    uint8_t suppliesToOrientation[0x0d];   /* bazaarSupply .. industryOrientation */
    uint8_t reserved9f;
    uint8_t fetchSlotToWalkers[0x0c];     /* bazaarFetchSlot .. storage_walker_id */
    uint8_t moneyToBlocks[0x12];           /* moneyValue .. monumentRemainingBlocks */
    uint8_t reservedBe[2];
    uint8_t inputsToPlagueRisk[0x34];     /* secondaryInputStock .. housePlagueRisk */
} LegacyBuildingRegions;

typedef struct BuildingRegions {
    uint8_t unchanged[0x92];
    uint8_t addedTypeData[0x0c];           /* cleared for non-house types */
    uint8_t suppliesToOrientation[0x0d];
    uint8_t reservedAb;
    uint8_t fetchSlotToWalkers[0x0c];
    uint8_t moneyToBlocks[0x12];
    uint8_t reservedCa[2];
    uint8_t inputsToPlagueRisk[0x34];
    uint8_t addedTail[8];                   /* problemOverlayFlags .. destination totals */
} BuildingRegions;

_Static_assert(sizeof(LegacyBuildingRegions) == 0xf4 &&
    sizeof(BuildingRegions) == BuildingRecordSize &&
    offsetof(BuildingRegions, suppliesToOrientation) ==
        offsetof(BuildingTypeRecord, bazaarSupply) &&
    offsetof(BuildingRegions, fetchSlotToWalkers) ==
        offsetof(BuildingTypeRecord, bazaarFetchSlot) &&
    offsetof(BuildingRegions, moneyToBlocks) ==
        offsetof(BuildingTypeRecord, moneyValue) &&
    offsetof(BuildingRegions, inputsToPlagueRisk) ==
        offsetof(BuildingTypeRecord, secondaryInputStock) &&
    offsetof(BuildingRegions, addedTail) ==
        offsetof(BuildingTypeRecord, problemOverlayFlags),
    "building migration runs end at the current fields");

/* Complete C translation of Pharaoh.exe 0x004D2FA0. */
void BuildingsMigrateRecordLayout(
    BuildingTypeRecord buildings[BuildingRecordCount])
{
    int32_t id;
    for (id = 0; id < BuildingRecordCount; ++id) {
        LegacyBuildingRegions old;
        BuildingRegions converted;
        int16_t buildingType;

        memcpy(&old, &buildings[id], sizeof old);
        memset(&converted, 0, sizeof converted);
        memcpy(&converted, &old, sizeof old);
        buildingType = buildings[id].buildingType;
        /* Houses (10..0x1D) and types 0xB7/0xD2 keep their type data in place. */
        if ((buildingType < HouseCrudeHut || buildingType > HousePalatialEstate) &&
                buildingType != Pyramid && buildingType != Sphinx) {
            memset(converted.addedTypeData, 0, sizeof converted.addedTypeData);
            memcpy(converted.suppliesToOrientation, old.suppliesToOrientation,
                sizeof converted.suppliesToOrientation);
            memcpy(converted.fetchSlotToWalkers, old.fetchSlotToWalkers,
                sizeof converted.fetchSlotToWalkers);
        }
        memcpy(converted.moneyToBlocks, old.moneyToBlocks, sizeof converted.moneyToBlocks);
        memcpy(converted.inputsToPlagueRisk, old.inputsToPlagueRisk,
            sizeof converted.inputsToPlagueRisk);
        memcpy(&buildings[id], &converted, sizeof converted);
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3DA0. */
void MonumentsResetRuntimeFields(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t pyramidStyle, const int32_t *pyramidPartCounts,
    const int32_t *mastabaPartCounts, int32_t *sphinxCompleted)
{
    int32_t id = 1;
    do {
        BuildingTypeRecord *building = &buildings[id];
        if (building->state == BuildingStateInUse) {
            switch (building->buildingType) {
            case Pyramid:
                building->pyramidCompletionShown = 0;
                id += -1 + (pyramidStyle == 5 ?
                    mastabaPartCounts[building->pyramidSizeVariant] :
                    pyramidPartCounts[building->pyramidSizeVariant]);
                break;
            case SmallObelisk:
            case LargeObelisk:
                building->pyramidCompletionShown = 0;
                break;
            case Sphinx:
                *sphinxCompleted = 0;
                break;
            case SunTemple:
                building->complexCompletionShown = 0;
                id += 99;
                break;
            case Mausoleum:
                building->mausoleumCompletionShown = 0;
                id += 0x73;
                break;
            case AlexandriaLibrary:
                building->complexCompletionShown = 0;
                id += 0x18;
                break;
            case Caesareum:
                building->complexCompletionShown = 0;
                id += 8;
                break;
            case Lighthouse:
                building->complexCompletionShown = 0;
                break;
            case SmallRoyalTomb:
                building->royalTombCompletionShown = 0;
                id += 0xa6;
                break;
            case AbuSimbel:
                building->abuSimbelCompletionShown = 0;
                id += 0x0f;
                break;
            case MediumRoyalTomb:
                building->royalTombCompletionShown = 0;
                id += 0x9d;
                break;
            case LargeRoyalTomb:
                building->royalTombCompletionShown = 0;
                id += 0x1b4;
                break;
            case GrandRoyalTomb:
                building->royalTombCompletionShown = 0;
                id += 0x200;
                break;
            default:
                break;
            }
        }
        ++id;
    } while (id < BuildingRecordCount);
}

/* Complete C translation of Pharaoh.exe 0x00460EA0. */
int32_t ShipwrightBoatDestination(
    BuildingTypeRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    uint32_t boatType)
{
    int32_t buildingType;
    int32_t id;

    if (boatType == FishingBoat) buildingType = FishingWharf;
    else buildingType = boatType == Transport ?
        TransportWharf : WarshipWharf;

    for (id = 1; id < BuildingRecordCount; ++id) {
        BuildingTypeRecord *building = &buildings[id];
        int32_t walkerId;

        if (building->state == BuildingStateUnused || building->buildingType != buildingType)
            continue;
        walkerId = building->shipwrightBoatId;
        if (walkerId < 1) return id;
        if (walkers[walkerId].state == WalkerStateUnused ||
            (walkers[walkerId].type != boatType &&
             walkers[walkerId].type != WalkerNone) ||
            walkers[walkerId].buildingId != id) {
            building->shipwrightBoatId = 0;
            return id;
        }
    }
    return 0;
}
_Static_assert(offsetof(BuildingTypeRecord, ordersView) == 0xdc &&
    sizeof(ShipwrightOrderRecord) == 0x1c,
    "native building orders layout");
_Static_assert(sizeof(HousePopulationPlayerMetrics) == 0x4644 &&
    offsetof(HousePopulationPlayerMetrics, peopleInHutsAndShanties) == 0x2708 &&
    offsetof(HousePopulationPlayerMetrics, peopleInManorsAndUp) == 0x270c &&
    offsetof(HousePopulationPlayerMetrics, lastUsedHouseAdd) == 0x2718 &&
    offsetof(HousePopulationPlayerMetrics, lastUsedHouseRemove) == 0x271c &&
    offsetof(HousePopulationPlayerMetrics, peopleInHuts) == 0x463c &&
    offsetof(HousePopulationPlayerMetrics, peopleInResidencesAndUp) == 0x4640,
    "native house-population player fields");
_Static_assert(sizeof(SunTemplePartDefinition) == 0x34,
    "native sun-temple part definition layout");
_Static_assert(sizeof(BuildingRepairQueueEntry) == 0x1c &&
    offsetof(BuildingRepairQueueEntry, buildingId) == 0x18,
    "native building repair queue layout");

/* Complete C translation of Pharaoh.exe 0x00480860. */
int32_t DockRegistryIndex(int32_t dockCount,
    const int16_t dockIds[DockRegistryCapacity],
    int32_t buildingId)
{
    int32_t index;
    if (dockCount <= 0) return -1;
    for (index = 0; index < DockRegistryCapacity; ++index)
        if (dockIds[index] == buildingId) return index;
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0047F190. */
int32_t BuildingIsWaterLiftFootprint(
    const int16_t *buildingIds,
    const BuildingTypeRecord *buildings,
    const int32_t footprintOffsets[4], int32_t gridOffset)
{
    const int32_t buildingId = buildingIds[gridOffset];
    int32_t index;
    if (buildingId == 0 || buildings[buildingId].buildingType != WaterLift) return 0;
    for (index = 0; index < 4; ++index)
        if (buildingIds[gridOffset + footprintOffsets[index]] != buildingId)
            return 0;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00459EC0. */
int32_t BuildingIsMansion(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    const int32_t type = buildings[buildingId].buildingType;
    return type >= 0x4d && type <= DynastyMansion;
}

/* Complete C translation of Pharaoh.exe 0x00459EF0. */
int32_t BuildingStoresTreasuryFunds(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    switch (buildings[buildingId].buildingType) {
        case VillagePalace:
        case TownPalace:
        case TaxCollector:
        case TaxCollectorUp:
        case Courthouse:
        case VillagePalaceUp:
        case TownPalaceUp:
        case CityPalace:
            return 1;
        default:
            return 0;
    }
}

static int32_t WorkshopTypeAcceptsInput(int32_t type)
{
    if (type >= 0x6e && type <= Potter) return 1;
    switch (type) {
    case SenetHouse: case Mortuary: case ScribalSchool: case Library: case Shipwright: case Jeweler:
    case CarpentersGuild: case BricklayersGuild: case VillagePalaceUp: case TownPalaceUp: case CityPalace: case CattleRanch:
    case PapyrusMaker: case Brickworks: case ChariotMaker: case Zoo: case ArtisansGuild: case LampMaker:
    case PaintMaker:
        return 1;
    default:
        return 0;
    }
}

static int16_t WorkshopResourceModel(int32_t resource)
{
    switch (resource) {
    case Meat: return WorkshopInputMeat;
    case GameMeat: return WorkshopInputGameMeat;
    case Straw: return WorkshopInputStraw;
    case Weapons: return WorkshopInputWeapons;
    case Clay: return WorkshopInputClay;
    case Bricks: return WorkshopInputBricks;
    case Pottery: return WorkshopInputPottery;
    case Barley: return WorkshopInputBarley;
    case Beer: return WorkshopInputBeer;
    case Flax: return WorkshopInputFlax;
    case Linen: return WorkshopInputLinen;
    case Gems: return WorkshopInputGems;
    case Wood: return WorkshopInputWood;
    case Gold: return WorkshopInputGold;
    case Reeds: return WorkshopInputReeds;
    case Papyrus: return WorkshopInputPapyrus;
    case PlainStone: return WorkshopInputPlainStone;
    case Limestone: return WorkshopInputLimestone;
    case Chariots: return WorkshopInputChariots;
    case Copper: return WorkshopInputCopper;
    case Sandstone: return WorkshopInputSandstone;
    case Oil: return WorkshopInputOil;
    case Henna: return WorkshopInputHenna;
    case Paint: return WorkshopInputPaint;
    case Lamps: return WorkshopInputLamps;
    default: return -1;
    }
}

static int32_t WorkshopCapacity(int32_t type)
{
    switch (type) {
    case SenetHouse: case ScribalSchool: return 300;
    case Mortuary: case Library: return 500;
    case VillagePalace: case TownPalace: case TaxCollector: case TaxCollectorUp:
    case Courthouse: case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        return 100000;
    default:
        return 200;
    }
}

static int32_t AddWorkshopStock(
    int16_t *stock, int32_t amount, int32_t capacity)
{
    const int32_t current = *stock;
    int32_t overflow = 0;
    if (current >= capacity) return 0;
    if (capacity <= current + amount)
        overflow = current - capacity + amount;
    *stock = (int16_t)(current - (int16_t)overflow + (int16_t)amount);
    return amount - overflow;
}

/* Complete two-callee C translation of Pharaoh.exe 0x0045FE20. */
int32_t BuildingWorkshopAddInput(
    BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t amount, int32_t resource,
    WorkshopInputState *state)
{
    BuildingTypeRecord *building;
    int16_t resourceModel;
    int32_t capacity;

    if (buildingId <= 0) return 0;
    building = &buildings[buildingId];
    if (!WorkshopTypeAcceptsInput(building->buildingType)) return 0;
    if (resource == Gold) {
        if (!BuildingStoresTreasuryFunds(buildings, buildingId))
            return 0;
        *state->treasury += amount;
        *state->goldDelivered += amount;
        *state->goldDeliveryTotal += amount;
        if (state->scenarioMode == 0 &&
            state->tutorialScenario == state->missionId &&
            *state->tutorialGoldComplete == 0 &&
            *state->goldDelivered > 499) {
            state->setTutorialFlag(state->userData, 4);
        }
        return amount;
    }
    resourceModel = WorkshopResourceModel(resource);
    capacity = WorkshopCapacity(building->buildingType);
    if (building->subtype == resourceModel) {
        return AddWorkshopStock(&building->loadsStored, amount, capacity);
    }
    if (building->secondaryResourceModel == resourceModel) {
        return AddWorkshopStock(
            &building->secondaryInputStock, amount, capacity);
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00459FA0. */
uint8_t CityBuildingsHasTreasury(
    const BuildingTypeRecord *buildings, int32_t highestId)
{
    int32_t id;
    for (id = 1; id <= highestId; ++id) {
        if (buildings[id].state == BuildingStateInUse &&
            BuildingStoresTreasuryFunds(buildings, id) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00459FF0. */
int32_t BuildingHasSpecialServiceKind(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    switch (buildings[buildingId].buildingType) {
        case PersonalMansion:
        case FamilyMansion:
        case DynastyMansion:
        case VillagePalace:
        case TownPalace:
        case TaxCollector:
        case TaxCollectorUp:
        case Courthouse:
        case VillagePalaceUp:
        case TownPalaceUp:
        case CityPalace:
            return 1;
        default:
            return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004C52D0. */
bool TempleUpgradePresent(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    uint32_t upgrade)
{
    const uint8_t current = buildings[buildingId].templeUpgrade;
    return current == 3u || current == upgrade;
}

/* Complete C translation of Pharaoh.exe 0x004890F0. */
bool FarmHasWaterAccess(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    return buildings[buildingId].farmWaterAccess != 0u;
}

/* Complete C translation of Pharaoh.exe 0x00451BC0. */
int32_t QuarryImageGroup(int32_t resource)
{
    return resource == Limestone ? 0x1b7 : 0x133;
}

/* Complete C translation of Pharaoh.exe 0x00474380. The result is AL: every
   native caller tests only AL, and EAX above it still holds the type. */
uint8_t BuildingTypeIsMonument(int32_t type)
{
    switch (type) {
        case Pyramid: case SmallObelisk: case LargeObelisk: case Sphinx: case SunTemple:
        case Mausoleum: case AlexandriaLibrary: case Caesareum: case Lighthouse: case SmallRoyalTomb:
        case AbuSimbel: case MediumRoyalTomb: case LargeRoyalTomb: case GrandRoyalTomb:
            return 1;
        default:
            return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004F6000. */
int32_t BuildingSubtype(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    return buildings[buildingId].subtype;
}

/* Complete C translation of Pharaoh.exe 0x004E0CC0. */
void MausoleumEntryTile(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *x, int32_t *y)
{
    *x = buildings[buildingId].originX + 22;
    *y = buildings[buildingId].originY + 4;
}

/* Complete C translation of Pharaoh.exe 0x00541AB0. */
int32_t SunTemplePartSize(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const SunTemplePartDefinition *partDefinitions)
{
    return partDefinitions[buildings[buildingId].subtype].size;
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x00542F40. */
uint8_t SunTempleAccessTile(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const SunTemplePartDefinition *partDefinitions,
    int32_t *x, int32_t *y)
{
    const BuildingTypeRecord *building = &buildings[buildingId];
    const int32_t subtype = building->subtype;
    switch (partDefinitions[subtype].size) {
        case 0: *x = building->x + 2; *y = building->y + 5; break;
        case 1: *x = building->x + 1; *y = building->y + 2; break;
        case 2: *x = building->x + 1; *y = building->y + 1; break;
        case 3: *x = building->x - 1; *y = building->y + 1; break;
        case 4: *x = building->x - 1; *y = building->y - 1; break;
        case 5: *x = building->x + 1; *y = building->y - 1; break;
        case 6:
            *x = building->x + (((uint16_t)subtype & 1u) == 0u ? 1 : -1);
            *y = building->y;
            break;
        case 12: *x = building->x + 1; *y = building->y + 1; break;
        default: *x = building->x; *y = building->y; break;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004A4300. */
bool ShipIsDocked(const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId)
{
    const int32_t buildingId = walkers[walkerId].buildingId;
    /* Native 0x004A431F reads the dock's WORD +0xB4 (the docked ship). */
    return buildingId != 0 &&
        buildings[buildingId].runtimeValueB4 == walkerId;
}

/* Complete C translation of Pharaoh.exe 0x00486060. */
void ConstructionFerryCancel(int32_t *constructionState,
    BuildingTypeRecord *buildings, int32_t buildingId)
{
    *constructionState = 0;
    buildings[buildingId].state = BuildingStateDeletedByPlayer;
}

/* Complete C translation of Pharaoh.exe 0x00405BA0. */
bool ConstructionCancel(ConstructionCancelState *state,
    BuildingTypeRecord *buildings)
{
    const bool changed = state->currentWindow != WindowCity ||
        state->editorConstructionTool != BuildingNone;

    state->currentWindow = WindowCity;
    state->editorConstructionTool = BuildingNone;
    state->canalConnectorDragStarted = 0;
    state->field6059dc = 0;
    state->field6059e0 = 0;
    state->monumentSelections = 0;
    state->field6059d8 = 0;
    if (state->ferryState == FerryLinkFirstPlaced) {
        ConstructionFerryCancel(&state->ferryState, buildings,
            state->ferryFirstBuilding);
    }
    if (state->ferryState == FerryLinkExistingFirst) {
        state->ferryState = FerryLinkNone;
    }
    state->redrawRequested = 1;
    return changed;
}

/* Complete C translation of Pharaoh.exe 0x0046A2E0. */
void BuildingRepairQueueRemove(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    BuildingRepairQueueEntry repairQueue[10])
{
    const int32_t index = (int32_t)buildings[buildingId].repairQueueId - 1;
    if (index >= 0 && index < 10) {
        repairQueue[index].active = 0;
        repairQueue[index].buildingId = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x0046A280. */
const char buildingRepairQueueFullMessage[] =
    "unable to find a repair queue for this shipyard!\n";

void BuildingRepairQueueAdd(
    BuildingTypeRecord *buildings, int32_t buildingId,
    BuildingRepairQueueEntry repairQueue[10],
    BuildingRepairDebugOutput outputDebug, void *userData)
{
    int32_t index;
    for (index = 0; index < 10; ++index) {
        if (repairQueue[index].active == 0u) {
            buildings[buildingId].repairQueueId = (uint8_t)(index + 1);
            repairQueue[index].active = 1;
            repairQueue[index].buildingId = buildingId;
            return;
        }
    }
    if (outputDebug != 0) {
        outputDebug(userData, buildingRepairQueueFullMessage);
    }
}

/* Complete C translation of Pharaoh.exe 0x004069E0. */
int32_t ShipwrightOrderRank(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const ShipwrightOrderRecord *orders)
{
    const BuildingTypeRecord *building = &buildings[buildingId];
    if (building->buildingType != Shipwright || building->state != BuildingStateInUse ||
        building->repairQueueId == 0u) return -1;
    return orders[building->repairQueueId].rank;
}

/* Complete C translation of Pharaoh.exe 0x00406A30. */
int32_t ShipFindBestDock(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const ShipwrightOrderRecord *orders, int32_t walkerId)
{
    int32_t bestId = 0;
    int32_t bestRank = 200;
    uint32_t bestDistance = 100000u;

    /* The native end-address comparison visits building ids 1..3998. */
    for (int32_t id = 1; id < BuildingRecordCount - 1; ++id) {
        const BuildingTypeRecord *building = &buildings[id];
        const int32_t rank = ShipwrightOrderRank(buildings, id,
            orders);
        uint32_t dx;
        uint32_t dy;
        uint32_t distance;

        if (building->state != BuildingStateInUse || building->buildingType != Shipwright ||
            building->numWorkers == 0 || rank < 0 || rank > bestRank)
            continue;
        dx = (uint32_t)(int32_t)building->x -
            (uint32_t)(int32_t)walkers[walkerId].x;
        dy = (uint32_t)(int32_t)building->y -
            (uint32_t)(int32_t)walkers[walkerId].y;
        distance = dx * dx + dy * dy;
        if (rank < bestRank || (int32_t)distance < (int32_t)bestDistance) {
            bestId = id;
            bestRank = rank;
            bestDistance = distance;
        }
    }
    return bestId;
}

/* Complete C translation of Pharaoh.exe 0x004A45D0. */
void TransportAssignDock(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    const ShipwrightOrderRecord *orders, int16_t *slotWalkers,
    int32_t selectedWalkerId, int32_t walkerId,
    BuildingTileResolver resolveTile, void *resolveContext)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    const int32_t buildingId = ShipFindBestDock(buildings,
        walkers, orders, selectedWalkerId);
    int16_t destinationX;
    int16_t destinationY;

    if (buildingId <= 0) {
        if (walker->type == Transport || walker->type == Warship)
            walker->actionState = TransportShipActionWaitingAtBuilding; /* WarshipActionWaitingAtWharf */
        return;
    }
    if (walker->type == Transport) walker->actionState = TransportShipActionSailingToDock;
    else if (walker->type == Warship) walker->actionState = WarshipActionReturningToDock;
    resolveTile(resolveContext, buildings[buildingId].x,
        buildings[buildingId].y, buildings[buildingId].size,
        &destinationX, &destinationY);
    walker->sourceX = walker->x;
    walker->sourceY = walker->y;
    walker->direction = walker->previousDirection;
    walker->entertainmentBuildingId = (int16_t)buildingId;
    walker->destinationX = destinationX;
    walker->destinationY = destinationY;
    WalkerDetachSlotLink(walkers, slotWalkers, walkerId);
}

/* Complete C translation of Pharaoh.exe 0x0040C630. */
void BuildingToggleOrdersView(BuildingTypeRecord *buildings,
    int32_t buildingId, uint8_t *redrawRequested)
{
    if (buildings[buildingId].ordersView == 1)
        buildings[buildingId].ordersView = 16;
    else if (buildings[buildingId].ordersView == 16)
        buildings[buildingId].ordersView = 1;
    *redrawRequested = 1;
}

#define DEFINE_SERVICE_NEED(name, excluded, field) \
int32_t name(const BuildingTypeRecord *buildings, int32_t id, \
    int32_t enabled) \
{ \
    const BuildingTypeRecord *building = &buildings[id]; \
    if (building->buildingType == (excluded) || building->houseSize == 0 || \
        enabled == 0) return 0; \
    return 10 - building->field / 10; \
}

/* Complete C translations of Pharaoh.exe 0x004343A0 and
 * 0x00434510..0x00434750. */
DEFINE_SERVICE_NEED(BuildingServiceNeed004343a0, 0xb4, houseWaterService)
DEFINE_SERVICE_NEED(BuildingServiceNeed00434510, 0x33, houseSchoolAccess)
DEFINE_SERVICE_NEED(BuildingServiceNeed00434570, 0x35, houseLibraryAccess)
DEFINE_SERVICE_NEED(BuildingServiceNeed004345d0, 0x31, houseDentistAccess)
DEFINE_SERVICE_NEED(BuildingServiceNeed00434630, 0x31, housePhysicianAccess)
DEFINE_SERVICE_NEED(BuildingServiceNeed00434690, 0x2e, houseApothecaryAccess)
DEFINE_SERVICE_NEED(BuildingServiceNeed004346f0, 0x2f, houseMortuaryAccess)
DEFINE_SERVICE_NEED(BuildingServiceNeed00434750, 0xb8, houseCourthouseAccess)

/* Complete C translations of Pharaoh.exe 0x004340E0 and 0x00434250. */
int32_t BuildingServiceNeed004340e0(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled)
{
    const BuildingTypeRecord *b = &buildings[id];
    if (b->buildingType == Booth || b->buildingType == JugglerSchool || b->houseSize == 0 ||
        firstEnabled + secondEnabled == 0) return 0;
    return 10 - b->houseBoothAccess / 10;
}

int32_t BuildingServiceNeed00434250(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled)
{
    const BuildingTypeRecord *b = &buildings[id];
    if (b->buildingType == SenetHouse || b->buildingType == BullfightSchool || b->houseSize == 0 ||
        firstEnabled + secondEnabled == 0) return 0;
    return 10 - b->houseSenetAccess / 10;
}

/* Complete C translation of Pharaoh.exe 0x004E5A30. */
int32_t BuildingObeliskPartNumber(
    const BuildingTypeRecord *buildings, int32_t id)
{
    const BuildingTypeRecord *b = &buildings[id];
    const int32_t parts = b->buildingType == SmallObelisk ? 10 : 18;
    int32_t result = (b->pyramidWorkPhase - 0x21) * parts / 0x42 + 1;
    return result < parts ? result : parts;
}

/* Complete C translation of Pharaoh.exe 0x0046F1C0. */
int32_t BuildingHouseTaxIncome(
    const BuildingTypeRecord *buildings, int32_t id)
{
    const BuildingTypeRecord *b = &buildings[id];
    if (b->houseSize == 0) return 0;
    return (b->houseTaxIncome + 5000) / 10000;
}

/* Complete C translations of Pharaoh.exe 0x004C0ED0 and 0x004C5120. */
int32_t BuildingTypeGroupIndex(int32_t type)
{
    switch (type) {
    case TempleOsiris: case TempleComplexOsiris: return Osiris;
    case TempleRa: case TempleComplexRa: return Ra;
    case TemplePtah: case TempleComplexPtah: return Ptah;
    case TempleSeth: case TempleComplexSeth: return Seth;
    case TempleBast: case TempleComplexBast: return Bast;
    default: return -1;
    }
}

int32_t BuildingGroupIndex(
    const BuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].buildingType) {
    case TempleOsiris: case TempleComplexOsiris: return 0;
    case TempleRa: case TempleComplexRa: return 1;
    case TemplePtah: case TempleComplexPtah: return 2;
    case TempleSeth: case TempleComplexSeth: return 3;
    case TempleBast: case TempleComplexBast: return 4;
    default: return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00434A60. */
int32_t BuildingTypeInList(
    const BuildingTypeRecord *buildings, int32_t id,
    const int32_t *types)
{
    while (*types != 0) {
        if (buildings[id].buildingType == *types) return 1;
        ++types;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0046D0F0. */
int32_t BuildingMainPartId(
    const BuildingTypeRecord *buildings, int32_t id)
{
    return BuildingFollowLink(buildings, id);
}

/* Complete C translation of Pharaoh.exe 0x004EA9C0: the wild animals that
   attack (crocodile, hyena, hippo 82..84 and asp, jackal, scorpion
   102..104). The native result is AL. */
uint8_t WalkerTypeIsDangerousAnimal(int32_t type)
{
    switch (type) {
    case Crocodile: case Hyena: case Hippo: case Asp: case Lion: case Scorpion: return 1;
    default: return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004EADA0: the boats (fishing
   boat 25, transport 77, warship 78, enemy transport and warship 92/93,
   Egyptian warship and transport 100/101). The native result is AL. */
uint8_t WalkerTypeIsBoat(int32_t type)
{
    switch (type) {
    case FishingBoat: case Transport: case Warship: case EnemyTransport: case EnemyWarship: case EgyptianWarship: case EgyptianTransport: return 1;
    default: return 0;
    }
}
/* Complete C translation of Pharaoh.exe 0x0046FDE0: the tools and building
   types that may be placed on the floodplain. The native result is AL. */
uint8_t BuildingTypeAllowedOnFloodplain(int32_t type)
{
    switch (type) {
    case Road: case IrrigationDitch: case ClearLand: case WaterLift: case BarleyFarm: case FlaxFarm: case GrainFarm:
    case LettuceFarm: case PomegranatesFarm: case ChickpeasFarm: case FigFarm: case HennaFarm: return 1;
    default: return 0;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00459240. */
uint32_t BuildingResourceIsPermitted(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const int16_t *resourcePermissions)
{
    /* Native signed-WORD condition(type<106 && type>114) cannot hold;
       BL is zero before the farm query. Both switch destinations then reach
       the same resource flag. Preserve the real child call and flag width. */
    (void)BuildingIsFarm(buildings, buildingId);
    return resourcePermissions[buildings[buildingId].resourceId] != 0;
}

/* Complete C translations of Pharaoh.exe 0x00489880 (the food farms: grain,
   lettuce, pomegranates, chickpeas, figs) and 0x00488080 (all eight farm
   types). The native results are AL. */
uint8_t BuildingIsFoodFarm(
    const BuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].buildingType) {
    case GrainFarm: case LettuceFarm: case PomegranatesFarm: case ChickpeasFarm: case FigFarm: return 1;
    default: return 0;
    }
}

uint8_t BuildingIsCropFarm(
    const BuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].buildingType) {
    case BarleyFarm: case FlaxFarm: case GrainFarm: case LettuceFarm: case PomegranatesFarm: case ChickpeasFarm:
    case FigFarm: case HennaFarm: return 1;
    default: return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x00434060. */
int32_t BuildingServiceStatus00434060(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled)
{
    const BuildingTypeRecord *b = &buildings[id];
    uint8_t status;
    if (b->buildingType == ScribalSchool || b->buildingType == Library || b->houseSize == 0 ||
        firstEnabled + secondEnabled == 0) return 0;
    status = b->houseEducationLevel;
    if (status == 1) return 8;
    if (status == 2) return 5;
    if (status == 3) return 2;
    return 0;
}

/* Complete C translations of Pharaoh.exe 0x00434150 and 0x004341D0. */
int32_t BuildingServiceNeed00434150(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled, int32_t thirdEnabled)
{
    const BuildingTypeRecord *b = &buildings[id];
    if (b->buildingType == Bandstand || b->buildingType == Conservatory || b->buildingType == JugglerSchool ||
        b->houseSize == 0 ||
        firstEnabled + secondEnabled + thirdEnabled == 0) return 0;
    return 10 - b->houseBandstandAccess / 10;
}

int32_t BuildingServiceNeed004341d0(
    const BuildingTypeRecord *buildings, int32_t id,
    int32_t firstEnabled, int32_t secondEnabled, int32_t thirdEnabled)
{
    const BuildingTypeRecord *b = &buildings[id];
    if (b->buildingType == Pavilion || b->buildingType == Conservatory || b->buildingType == DanceSchool ||
        b->houseSize == 0 ||
        firstEnabled + secondEnabled + thirdEnabled == 0) return 0;
    return 10 - b->housePavilionAccess / 10;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004696B0. */
uint8_t BuildingTypeIsNotMonumentGroup004696b0(
    const BuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].buildingType) {
    case Pyramid: case SmallObelisk: case Sphinx: case SunTemple: case PyramidEntryTile: case MortuaryTemple:
    case Causeway: case ValleyTemple: case Mausoleum: case AlexandriaLibrary: case Caesareum: case Lighthouse:
    case SmallRoyalTomb: case AbuSimbel: case MediumRoyalTomb: case LargeRoyalTomb: case GrandRoyalTomb: return 0;
    default: return 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0046F190. */
int32_t BuildingCountActiveTypeB6(
    const BuildingTypeRecord *buildings, int32_t highestId)
{
    int32_t id, count = 0;
    for (id = 1; id <= highestId; ++id)
        if (buildings[id].state == BuildingStateInUse && buildings[id].buildingType == WarshipWharf) ++count;
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004E8E80. */
void BuildingAdjustActiveRating004e8e80(
    BuildingTypeRecord *buildings, int8_t delta)
{
    int32_t id;
    for (id = 1; id < BuildingRecordCount; ++id) {
        BuildingTypeRecord *b = &buildings[id];
        if (b->state == BuildingStateInUse && b->houseSize != 0) {
            int32_t value = (int8_t)(uint8_t)(
                (uint8_t)b->houseSentiment + (uint8_t)delta);
            if (value < 0) value = 0;
            if (value > 100) value = 100;
            b->houseSentiment = (int8_t)value;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA280: occupied houses whose
   level (type - 10) is at least the given level. Like the native loop it
   also reads id 4000, the record-sized cells right after the pool
   (0x0089B5D8), so the pool must be followed by that native memory. */
int32_t LevelMapGetHouseCountForLevel(
    const BuildingTypeRecord *buildings, int32_t threshold)
{
    int32_t count=0;
    for(int32_t id=1;id<=BuildingRecordCount;++id){
        const BuildingTypeRecord *b=buildings+id;
        if(b->state!=BuildingStateUnused && b->houseSize!=0 && b->housePopulation!=0 &&
            threshold<=(int32_t)b->buildingType-10) ++count;
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x00487E60. */
int32_t BuildingLiftHasWater(
    const BuildingTypeRecord *buildings, int32_t id,
    const uint32_t *terrain, const int32_t firstOffsets[4],
    const int32_t secondOffsets[4])
{
    const BuildingTypeRecord *b = &buildings[id];
    const uint8_t orientation = b->industryOrientation;
    const int32_t gridOffset = b->gridOffset;
    return (terrain[gridOffset + firstOffsets[orientation]] & 4u) != 0 ||
        (terrain[gridOffset + secondOffsets[orientation]] & 4u) != 0;
}

/* Complete C translation of Pharaoh.exe 0x00453AF0. */
int32_t HouseCheckDesirability(
    const BuildingTypeRecord *buildings,
    const HouseModel *houseModels, int32_t id)
{
    const BuildingTypeRecord *b = &buildings[id];
    const int32_t level = b->subtype;
    const int32_t desirability = b->houseDesirability;
    const int32_t evolve = level > 0x12 ? 1000 :
        houseModels[level].evolveDesirability;
    if (desirability <= houseModels[level].devolveDesirability) return -1;
    return evolve <= desirability;
}

/* Complete C translation of Pharaoh.exe 0x00468530. */
void EntertainerUpdateShowDays(
    const WalkerQueryRecord *walkers,
    BuildingTypeRecord *buildings, int32_t walkerId)
{
    const WalkerQueryRecord *w = &walkers[walkerId];
    BuildingTypeRecord *b = &buildings[w->entertainmentBuildingId];
    if (w->type == Juggler) b->runtimeValueA7 = 0x20;
    else if (w->type == Musician) b->runtimeValueA8 = 0x20;
    else if (w->type == Dancer) b->venueShowDaysA9 = 0x20;
}

/* Complete C translation of Pharaoh.exe 0x004B55F0. */
int32_t FormationLegionAtBuilding(
    const int16_t *buildingIdGrid,
    const BuildingTypeRecord *buildings, int32_t gridOffset)
{
    const int32_t id = buildingIdGrid[gridOffset];
    if (id <= 0 || buildings[id].state != BuildingStateInUse) return 0;
    if (buildings[id].buildingType != FortGround && buildings[id].buildingType != Fort) return 0;
    return buildings[id].formationId;
}

/* Complete C translation of Pharaoh.exe 0x00452200. */
/* Pharaoh.exe 0x00452200. Each royal tomb job object keeps a material-request
   flag at +0x4C. The native scan marks the tombs that a tomb walker is still
   serving, but it writes those marks into the same array that holds the
   requested flags and tests a second array that is never set. Every flag that
   was requested or is still served is therefore cleared: in effect all four. */
void GameTickUpdateTombMaterialRequests(
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingTypeRecord buildings[BuildingRecordCount],
    uint8_t *smallRoyalTombRequest, uint8_t *mediumRoyalTombRequest,
    uint8_t *largeRoyalTombRequest, uint8_t *grandRoyalTombRequest)
{
        static const int16_t buildingTypes[4] = {
        SmallRoyalTomb, MediumRoyalTomb, LargeRoyalTomb, GrandRoyalTomb
    };
    uint8_t *const request[4] = {
        smallRoyalTombRequest, mediumRoyalTombRequest,
        largeRoyalTombRequest, grandRoyalTombRequest
    };
    uint8_t marked[4] = { 0, 0, 0, 0 };
    const uint8_t unmarked[4] = { 0, 0, 0, 0 }; /* native [esp+0..3], never set */

    for (int32_t i = 0; i < 4; ++i) if (*request[i] != 0) marked[i] = 1;
    for (int32_t i = 0; i < WalkerRecordCount; ++i) {
        const WalkerQueryRecord *const walker = &walkers[i];
        if (walker->type != Laborer ||
            (walker->actionState != LaborerActionGoingToStorage && walker->actionState != LaborerActionAtStorage &&
             walker->actionState != LaborerActionHaulingToTomb)) {
            continue;
        }
        const int16_t references[2] = {
            walker->relatedBuildingId5c,
            walker->entertainmentBuildingId
        };
        for (int32_t reference = 0; reference < 2; ++reference) {
            const int16_t type = buildings[references[reference]].buildingType;
            for (int32_t tomb = 0; tomb < 4; ++tomb) {
                if (type == buildingTypes[tomb]) marked[tomb] = 1;
            }
        }
    }
    for (int32_t i = 0; i < 4; ++i)
        if (marked[i] != 0 && unmarked[i] == 0) *request[i] = 0;
}

static int32_t MarketFoodSlot(int32_t resource)
{
    switch (resource) {
    case Grain: return 0; case Meat: return 1; case Lettuce: return 2; case Chickpeas: return 3;
    case Pomegranates: return 4; case Figs: return 5; case Fish: return 6; case GameMeat: return 7;
    case Beer: return 8; case Pottery: return 9; case Linen: return 10; case LuxuryGoods: return 11;
    default: return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x004578B0. */
int32_t BuildingMarketMaxFoodStock(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    const int32_t *resourceIds, int32_t resourceCount)
{
    int32_t result = 0;
    if (buildingId < 1 ||
        (buildings[buildingId].buildingType != Bazaar &&
         buildings[buildingId].buildingType != BazaarUp)) return 0;
    for (int32_t i = 0; i < resourceCount; ++i) {
        if (resourceIds[i] != 0) {
            const int32_t slot = MarketFoodSlot(resourceIds[i]);
            const int32_t value = buildings[buildingId].resourceStock[slot];
            if (value > result) result = value;
        }
    }
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004579D0. */
int32_t BuildingMarketMaxGoodsStock(
    const BuildingTypeRecord *buildings, int32_t buildingId)
{
    int32_t result = 0;
    const uint8_t *record;
    if (buildingId < 1 ||
        (buildings[buildingId].buildingType != Bazaar &&
         buildings[buildingId].buildingType != BazaarUp)) return 0;
    record = (const uint8_t *)&buildings[buildingId];
    for (int32_t offset = 0x66; offset <= 0x6c; offset += 2) {
        const int32_t value = *(const int16_t *)(record + offset);
        if (value > result) result = value;
    }
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004599A0. */
void HouseServiceDecayTaxCollector(
    BuildingTypeRecord *buildings, int32_t highestId)
{
    for (int32_t id = 1; id <= highestId; ++id) {
        if (buildings[id].state == BuildingStateInUse &&
            buildings[id].taxCollectorService != 0) {
            --buildings[id].taxCollectorService;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004583F0. */
void HousePopulationRebuildList(
    const BuildingTypeRecord *buildings, int32_t highestId,
    int16_t *houseIds, int32_t *houseCount)
{
    int32_t count = 0;
    *houseCount = 0;
    for (int32_t id = 1; id <= highestId; ++id) {
        if (buildings[id].state == BuildingStateInUse && buildings[id].houseSize != 0) {
            houseIds[count++] = (int16_t)id;
        }
    }
    *houseCount = count;
}

/* Complete C translation of Pharaoh.exe 0x00458C30. */
int32_t HousePopulationClosestWithRoom(
    const BuildingTypeRecord *buildings, int32_t highestId,
    int32_t x, int32_t y, int32_t *distanceX, int32_t *distanceY)
{
    int32_t closestId = 0;
    int32_t closestDistance = 1000;
    for (int32_t id = 1; id <= highestId; ++id) {
        const BuildingTypeRecord *building = &buildings[id];
        int32_t dx;
        int32_t dy;
        int32_t distance;
        if (building->state != BuildingStateInUse || building->houseSize == 0 ||
            building->distanceFromEntry <= 0 ||
            building->housePopulationRoom <= 0 ||
            building->immigrantWalkerId != 0) continue;
        dx = building->x < x ? x - building->x : building->x - x;
        *distanceX = dx;
        dy = building->y < y ? y - building->y : building->y - y;
        *distanceY = dy;
        distance = dx < dy ? dy : dx;
        if (distance < closestDistance) {
            closestDistance = distance;
            closestId = id;
        }
    }
    return closestId;
}

/* Complete C translation of Pharaoh.exe 0x00458E20. */
int32_t HousePopulationAdd(
    BuildingTypeRecord *buildings,
    const HouseModel *houseModels,
    HousePopulationPlayerMetrics *player, int32_t requested)
{
    int32_t added = 0;
    int32_t id = player->lastUsedHouseAdd;
    for (int32_t attempt = 1; attempt < 4000; ++attempt) {
        BuildingTypeRecord *building;
        int32_t capacity;
        int16_t population;
        if (requested <= added) return added;
        if (++id > 3999) id = 1;
        building = &buildings[id];
        population = building->housePopulation;
        if (building->state != BuildingStateInUse || building->houseSize == 0 ||
            building->distanceFromEntry <= 0 || population <= 0) continue;
        player->lastUsedHouseAdd = id;
        capacity = houseModels[building->subtype].maxPeople;
        if (building->houseIsMerged != 0) capacity *= 4;
        if (capacity > population) {
            ++added;
            building->housePopulation = population + 1;
            building->housePopulationRoom =
                (int16_t)(capacity - (population + 1));
        }
    }
    return added;
}

/* Complete C translation of Pharaoh.exe 0x00458F00. */
int32_t HousePopulationRemove(
    BuildingTypeRecord *buildings,
    HousePopulationPlayerMetrics *player, int32_t requested)
{
    int32_t removed = 0;
    int32_t id = player->lastUsedHouseRemove;
    for (int32_t attempt = 1; attempt < 16000; ++attempt) {
        BuildingTypeRecord *building;
        if (requested <= removed) return removed;
        if (++id > 3999) id = 1;
        building = &buildings[id];
        if (building->state != BuildingStateInUse || building->houseSize == 0) continue;
        player->lastUsedHouseRemove = (int16_t)id;
        if (building->housePopulation > 0) {
            ++removed;
            --building->housePopulation;
        }
    }
    return removed;
}

/* Complete C translation of Pharaoh.exe 0x00458F80. */
int32_t HousePopulationCalculateTypes(
    const BuildingTypeRecord *buildings, int32_t highestId,
    HousePopulationPlayerMetrics *player)
{
    int32_t total = 0;
    player->peopleInHutsAndShanties = 0;
    player->peopleInManorsAndUp = 0;
    player->peopleInHuts = 0;
    player->peopleInResidencesAndUp = 0;
    for (int32_t id = 1; id <= highestId; ++id) {
        const BuildingTypeRecord *building = &buildings[id];
        const uint8_t state = building->state;
        const int32_t population = building->housePopulation;
        const int16_t level = building->subtype;
        if (state == BuildingStateUnused || state == BuildingStateDeletedByGame || state == BuildingStateUndo || state == BuildingStateDeletedByPlayer ||
            building->houseSize == 0) continue;
        total += population;
        if (level < 2) player->peopleInHuts += population;
        if (level < 4) player->peopleInHutsAndShanties += population;
        if (level > 9) player->peopleInResidencesAndUp += population;
        if (level > 13) player->peopleInManorsAndUp += population;
    }
    return total;
}

/* Complete C translation of Pharaoh.exe 0x004558B0. */
void BuildingsDecayHousesCovered(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId)
{
    int32_t id;
    for (id = 1; id <= highestId; ++id) {
        BuildingTypeRecord *building = &buildings[id];
        if (building->state == BuildingStateUnused || building->buildingType == MudTower ||
            building->buildingType == BrickTower || building->buildingType == Tower)
            continue;
        if (building->housesCovered < 2) building->housesCovered = 0;
        else --building->housesCovered;
    }
}

/* Complete C translation of Pharaoh.exe 0x00455CC0. */
void BazaarUpdateSupply(
    BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId, const HouseModel *houseModels,
    int32_t bazaarId, int32_t radius, int32_t *distanceX, int32_t *distanceY)
{
    int32_t id;

    for (id = 1; id <= highestId; ++id) {
        const BuildingTypeRecord *house = &buildings[id];
        int32_t dx;
        int32_t dy;
        int32_t level;
        int32_t amount;

        if (house->state != BuildingStateInUse || house->houseSize == 0u ||
            house->housePopulation == 0) continue;
        /* The native reads the bazaar's position for each house it measures
           and leaves both distances in the shared scratch cells. */
        dx = house->x - buildings[bazaarId].x;
        if (dx < 0) dx = -dx;
        *distanceX = dx;
        dy = house->y - buildings[bazaarId].y;
        if (dy < 0) dy = -dy;
        *distanceY = dy;
        if ((dx > dy ? dx : dy) > radius) continue;

        level = house->subtype;
        if (level < 19) ++level;
        amount = houseModels[level].beer;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaarId].bazaarBeerSupply = 10;
        amount = houseModels[level].pottery;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaarId].bazaarPotterySupply = 10;
        amount = houseModels[level].linen;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaarId].bazaarLinenSupply = 10;
        amount = houseModels[level].jewelry;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaarId].bazaarJewelrySupply = 10;
    }
}

/* Complete C translation of Pharaoh.exe 0x0046E7C0. */
void CityRatingsProsperityCap(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId, const HouseModel *houseModels,
    int32_t *prosperityCap)
{
    uint32_t weightedTotal = 0;
    int32_t population = 0;
    int32_t id;

    for (id = 1; id <= highestId; ++id) {
        const BuildingTypeRecord *building = &buildings[id];
        if (building->state != BuildingStateUnused && building->houseSize != 0) {
            const int32_t housePopulation = building->housePopulation;
            weightedTotal += (uint32_t)houseModels[building->subtype].prosperity *
                (uint32_t)housePopulation;
            population += housePopulation;
        }
    }
    *prosperityCap = population > 0 ?
        (int32_t)weightedTotal / population : 0;
}

static int32_t HouseExpansionNeighbourMatches(
    const HouseExpansionRecord *buildings, int32_t tileBuildingId,
    int32_t houseId)
{
    const HouseExpansionRecord *house = &buildings[houseId];
    const HouseExpansionRecord *other;
    if (tileBuildingId == houseId) return 1;
    other = &buildings[tileBuildingId];
    return other->state == BuildingStateInUse && other->houseSize != 0 &&
        other->subtype <= house->subtype;
}

/* Complete C translation of Pharaoh.exe 0x0046B480. */
uint32_t BuildingHouseCanExpand(
    HouseExpansionRecord buildings[BuildingRecordCount],
    const uint32_t *terrain, const int16_t *buildingIds,
    const int32_t directionOffsets[4], const int32_t *tileOffsets,
    const int32_t expansionDeltas[8], int32_t buildingId,
    int32_t tileCount, int32_t *expansionX, int32_t *expansionY)
{
    HouseExpansionRecord *house = &buildings[buildingId];
    int32_t pass;
    for (pass = 0; pass < 3; ++pass) {
        int32_t direction;
        for (direction = WalkerDirectionTop; direction < 4; ++direction) {
            const int32_t base = house->gridOffset + directionOffsets[direction];
            int32_t count = 0;
            int32_t index;
            for (index = 0; index < tileCount; ++index) {
                const int32_t tile = base + tileOffsets[index];
                const uint32_t flags = terrain[tile];
                if (pass == 0) {
                    if ((flags & 8u) != 0 &&
                        HouseExpansionNeighbourMatches(buildings,
                            buildingIds[tile], buildingId)) ++count;
                } else {
                    const uint32_t blocked = flags & 0xeefed77fu;
                    if (blocked == 0) ++count;
                    if ((blocked & 8u) != 0) {
                        if (HouseExpansionNeighbourMatches(buildings,
                                buildingIds[tile], buildingId)) ++count;
                    } else if (pass == 2 && (blocked & 0x20u) != 0) {
                        ++count;
                    }
                }
            }
            if (count == tileCount) {
                *expansionX = house->x + expansionDeltas[direction * 2];
                *expansionY = house->y + expansionDeltas[direction * 2 + 1];
                return 1;
            }
        }
    }
    house->noSpaceToExpand = 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0046B9E0. */
int32_t BuildingHouseCollectExpansionStock(
    HouseExpansionRecord buildings[BuildingRecordCount],
    const uint32_t *terrain, const int16_t *buildingIds,
    const int32_t *tileOffsets, int32_t mapOrigin,
    int32_t expansionX, int32_t expansionY,
    int32_t buildingId, int32_t tileCount,
    uint32_t stockTotals[12])
{
    int32_t population = 0;
    const int32_t base = mapOrigin + expansionY * 228 + expansionX;
    int32_t slot;
    int32_t index;

    for (slot = 0; slot < 12; ++slot) stockTotals[slot] = 0;
    for (index = 0; index < tileCount; ++index) {
        const int32_t tile = base + tileOffsets[index];
        int32_t donorId;
        HouseExpansionRecord *donor;
        if ((terrain[tile] & TerrainFlagBuilding) == 0) continue;
        donorId = buildingIds[tile];
        if (donorId == buildingId) continue;
        donor = &buildings[donorId];
        if (donor->houseSize == 0) continue;
        population += donor->housePopulation;
        for (slot = 0; slot < 12; ++slot)
            stockTotals[slot] += (uint32_t)(int32_t)donor->inventory[slot];
        donor->housePopulation = 0;
        donor->state = 5;
    }
    return population;
}

/* Complete C translation of Pharaoh.exe 0x0046B740. */
void BuildingHouseRepairMapPosition(
    HouseExpansionRecord buildings[BuildingRecordCount],
    const int16_t *buildingIds, int32_t buildingId,
    int32_t gridStart, int32_t gridWidth, int32_t gridHeight,
    int32_t gridBorderSize, uint32_t *repairAttempts,
    uint32_t *repairFailures)
{
    HouseExpansionRecord *house = &buildings[buildingId];
    int32_t tile = house->gridOffset;
    int32_t row;

    house->noSpaceToExpand = 0;
    if (tile == gridStart + house->y * 228 + house->x &&
        buildingIds[tile] == buildingId) return;

    ++*repairAttempts;
    tile = gridStart;
    for (row = 0; row < gridHeight; ++row) {
        int32_t column;
        for (column = 0; column < gridWidth; ++column, ++tile) {
            if (buildingIds[tile] == buildingId) {
                const int32_t relative = tile - gridStart;
                house->gridOffset = tile;
                house->x = (int16_t)(relative % 228);
                house->y = (int16_t)(relative / 228);
                return;
            }
        }
        tile += gridBorderSize;
    }
    house->state = BuildingStateRubble;
    ++*repairFailures;
}

static int32_t BuildingCoordinateDifference(int32_t a, int32_t b)
{
    if (a > b) return (int32_t)((uint32_t)a - (uint32_t)b);
    if (a < b) return (int32_t)((uint32_t)b - (uint32_t)a);
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00469A50, adapted from the
 * complete prior LostTomb owner ActorCivic51.c. */
int32_t BuildingMaintenanceGetClosestBurningRuin(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int16_t *burningBuildingIds, int32_t burningBuildingCount,
    int32_t x, int32_t y, FireSearchState *search)
{
    int32_t unassigned = 0;
    int32_t assigned = 0;
    int32_t assignedDistance = 10000;
    int32_t index;

    search->bestUnassignedDistance = 10000;
    search->searchRemaining = 0;
    if (burningBuildingCount <= 0) return 0;
    search->searchRemaining = burningBuildingCount;
    for (index = 0; index < burningBuildingCount; ++index) {
        const int32_t buildingId = burningBuildingIds[index];
        const BuildingTypeRecord *building = &buildings[buildingId];
        int32_t dx, dy, distance;
        if (building->state != BuildingStateInUse || building->buildingType != BurningRuin ||
            building->ruinHasPlague != 0 ||
            building->distanceFromEntry == 0) continue;
        dx = BuildingCoordinateDifference(x, building->x);
        dy = BuildingCoordinateDifference(y, building->y);
        search->distanceX = dx;
        search->distanceY = dy;
        distance = dx >= dy ? dx : dy;
        if (building->walkerId4 != 0) {
            if (distance < assignedDistance) {
                assignedDistance = distance;
                assigned = buildingId;
            }
        } else if (distance < search->bestUnassignedDistance) {
            search->bestUnassignedDistance = distance;
            unassigned = buildingId;
        }
    }
    if (unassigned == 0 && assignedDistance < 3) return assigned;
    return unassigned;
}

/* Complete C translation of Pharaoh.exe 0x005150A0, reused from the complete
 * prior LostTomb owner CleanGeneratedLeaves65.c. */
uint32_t BuildingAdvisorOptionCategory(uint32_t buildingType)
{
    switch (buildingType) {
    case Bandstand:
    case TemplePtah: return 13;
    case Booth:
    case SenetHouse:
    case Monuments:
    case Library:
    case FortGround:
    case PoliceStation:
    case TriumphalArch: return 8;
    case Pavilion:
    case Conservatory:
    case DanceSchool:
    case JugglerSchool:
    case BullfightSchool:
    case Plaza: return 10;
    case Gardens:
    case FortCharioteers:
    case SmallStatue:
    case Dentist:
    case Fort:
    case MudTower: return 6;
    case FortArchers:
    case FortInfantry:
    case Apothecary: return 9;
    case DistributionCenter:
    case ScribalSchool:
    case WaterCrossings: return 11;
    default: return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004F3000, reused from the complete
 * prior LostTomb Laborer54.c owner. */
int32_t LaborerPyramidSetLayoutTarget(
    WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t walkerId, int32_t buildingId, int32_t pyramidStyle,
    const int32_t *mastabaFirstPartBySize,
    const int32_t *pyramidFirstPartBySize)
{
    const int32_t rootId = buildingId - buildings[buildingId].subtype;
    const uint8_t size = buildings[rootId].pyramidSizeVariant;
    /* The tables hold one layout row per size: 0x80 bytes for the mastaba
       (style 5), 0x3C0 bytes for the pyramid. The first DWORD is the part. */
    const int32_t part = pyramidStyle == 5 ?
        mastabaFirstPartBySize[size * (0x80 / 4)] :
        pyramidFirstPartBySize[size * (0x3c0 / 4)];
    const int32_t targetId = rootId + part;
    WalkerQueryRecord *walker = &walkers[walkerId];
    const BuildingTypeRecord *target = &buildings[targetId];
    walker->destinationX = target->roadAccessX;
    walker->destinationY = target->roadAccessY;
    walker->destinationGridOffset = target->gridOffset;
    walker->roamLength = 0;
    return targetId;
}

