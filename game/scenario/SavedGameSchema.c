#include "scenario/SavedGameSchema.h"
#include "scenario/ScenarioSaveLive.h"
#include "building/BuildingRecord.h"
#include "commerce/EmpireQueries.h"
#include "commerce/StorageQueries.h"
#include "commerce/TraderRecords.h"
#include "core/RingQueue.h"
#include "military/FormationRecord.h"
#include "rendering/MonumentSpotAnimation.h"
#include "runtime/ChunkIo.h"
#include "scenario/PlayerRecord.h"
#include "scenario/SavedHistory.h"
#include "scenario/ScenarioMetadata.h"
#include "simulation/FloodSettings.h"
#include "ui/CityMessageRecord.h"
#include "walker/WalkerRecord.h"
#include <stddef.h>

/* Native saved schema after CRT004D1350. Destinations are explicit caller
 * storage; native process pointers are never loaded from serialized files. */
enum { Plain, Compressed, GridTiles = 228 * 228 };

static const struct { uint32_t codec; int32_t size, count; } shapes[SavedSceneChunks] = {
    [ChunkMissionId] = {Plain, 1, 1},
    [ChunkCampaign] = {Plain, 1, 1},
    [ChunkPreviousCampaignLink] = {Plain, 1, 1},
    [ChunkCampaignLink] = {Plain, 1, 1},
    [ChunkFileVersion] = {Plain, 4, 1},
    [ChunkSchemaPresent] = {Plain, 4, 1},
    [ChunkSchema] = {Plain, sizeof(ChunkDescriptor), 300},
    [ChunkImages] = {Compressed, 4, GridTiles},
    [ChunkEdges] = {Compressed, 1, GridTiles},
    [ChunkBuildingIds] = {Compressed, 2, GridTiles},
    [ChunkTerrain] = {Compressed, 4, GridTiles},
    [ChunkCanalWater] = {Compressed, 1, GridTiles},
    [ChunkWalkerIds] = {Compressed, 2, GridTiles},
    [ChunkFootprints] = {Compressed, 1, GridTiles},
    [ChunkBuildingDamage] = {Compressed, 1, GridTiles},
    [ChunkRandom] = {Plain, 1, GridTiles},
    [ChunkDesirability] = {Compressed, 1, GridTiles},
    [ChunkElevation] = {Compressed, 1, GridTiles},
    [ChunkHeat] = {Compressed, 2, GridTiles},
    [ChunkUndoCanals] = {Compressed, 1, GridTiles},
    [ChunkUndoBuildingDamage] = {Compressed, 1, GridTiles},
    [ChunkWalkers] = {Compressed, sizeof(WalkerRecord), 2000},
    [ChunkRouteWalkerIds] = {Compressed, 2, 1000},
    [ChunkRouteSteps] = {Compressed, 1, 500000},
    [ChunkFormations] = {Compressed, sizeof(FormationRecord), 50},
    [ChunkHighestFormationId] = {Plain, 4, 1},
    [ChunkLastLegionId] = {Plain, 4, 1},
    [ChunkLegionCount] = {Plain, 4, 1},
    [ChunkCities] = {Compressed, sizeof(CityRecord), 2},
    [ChunkCityHeader] = {Plain, 2, 2},
    [ChunkPlayerNames] = {Plain, 32, 2},
    [ChunkCurrentCity] = {Plain, 4, 1},
    [ChunkBuildings] = {Compressed, sizeof(BuildingRecord), BuildingRecordCount},
    [ChunkCityOrientation] = {Plain, 4, 1},
    [ChunkTickCounter] = {Plain, 4, 1},
    [ChunkDay] = {Plain, 4, 1},
    [ChunkMonth] = {Plain, 4, 1},
    [ChunkYear] = {Plain, 4, 1},
    [ChunkTotalDays] = {Plain, 4, 1},
    [ChunkHighestBuildingEver] = {Plain, 4, 1},
    [ChunkLocustCountdown] = {Plain, 4, 1},
    [ChunkRandomFirst] = {Plain, 4, 1},
    [ChunkRandomSecond] = {Plain, 4, 1},
    [ChunkCameraX] = {Plain, 4, 1},
    [ChunkCameraY] = {Plain, 4, 1},
    [ChunkGraphMode] = {Plain, 4, 1},
    [ChunkHailstormCountdown] = {Plain, 4, 1},
    [ChunkEmpireScrollX] = {Plain, 4, 1},
    [ChunkEmpireScrollY] = {Plain, 4, 1},
    [ChunkSelectedEmpireObject] = {Plain, 4, 1},
    [ChunkEmpireCities] = {Compressed, sizeof(EmpireCityRecord), 61},
    [ChunkIndustryTotal] = {Plain, 4, 36},
    [ChunkIndustryActive] = {Plain, 4, 36},
    [ChunkResourcePrices] = {Plain, 8, 36},
    [ChunkCitizenNames] = {Plain, 4, 1},
    [ChunkHomelessNames] = {Plain, 4, 1},
    [ChunkLaborerNames] = {Plain, 4, 1},
    [ChunkPatricianNames] = {Plain, 4, 1},
    [ChunkHunterNames] = {Plain, 4, 1},
    [ChunkMarketNames] = {Plain, 4, 1},
    [ChunkDeliveryBoyNames] = {Plain, 4, 1},
    [ChunkTradeShipNames] = {Plain, 4, 1},
    [ChunkTradeCaravanNames] = {Plain, 4, 1},
    [ChunkEntertainerNames] = {Plain, 4, 1},
    [ChunkMusicianNames] = {Plain, 4, 1},
    [ChunkDancerNames] = {Plain, 4, 1},
    [ChunkOsirisPriestNames] = {Plain, 4, 1},
    [ChunkRaPriestNames] = {Plain, 4, 1},
    [ChunkPtahPriestNames] = {Plain, 4, 1},
    [ChunkSethPriestNames] = {Plain, 4, 1},
    [ChunkBastPriestNames] = {Plain, 4, 1},
    [ChunkTeacherNames] = {Plain, 4, 1},
    [ChunkHealthWorkerNames] = {Plain, 4, 1},
    [ChunkEmbalmerNames] = {Plain, 4, 1},
    [ChunkFiremanNames] = {Plain, 4, 1},
    [ChunkScenario] = {Plain, sizeof(ScenarioMetadata), 1},
    [ChunkDeadlineYear] = {Plain, 4, 1},
    [ChunkMessages] = {Compressed, sizeof(CityMessageRecord), 1000},
    [ChunkNextMessageSequence] = {Plain, 4, 1},
    [ChunkMessageCount] = {Plain, 4, 1},
    [ChunkNewestMessage] = {Plain, 4, 1},
    [ChunkPopulationMilestones] = {Plain, 1, 10},
    [ChunkMessageCounts] = {Plain, 4, 20},
    [ChunkMessageDelays] = {Plain, 4, 20},
    [ChunkBurningTotal] = {Plain, 4, 1},
    [ChunkBurningScratch] = {Plain, 4, 1},
    [ChunkWalkerSequence] = {Plain, 4, 1},
    [ChunkStartingFavor] = {Plain, 4, 1},
    [ChunkPersonalSavings] = {Plain, 4, 1},
    [ChunkMissionRunCount] = {Plain, 4, 1},
    [ChunkUnusedEmpireRecords] = {Compressed, 32, 101},
    [ChunkIsCustomScenario] = {Plain, 4, 1},
    [ChunkCitySounds] = {Plain, 128, 70},
    [ChunkHighestBuilding] = {Plain, 4, 1},
    [ChunkTradeBoats] = {Plain, sizeof(TraderRecord), 100},
    [ChunkNextTradeBoat] = {Plain, 4, 1},
    [ChunkBurningList] = {Compressed, 2, 500},
    [ChunkWellList] = {Compressed, 2, 500},
    [ChunkWaterLiftList] = {Compressed, 2, 4000},
    [ChunkFirstTutorialActive] = {Plain, 4, 1},
    [ChunkTutorialCounter] = {Plain, 4, 1},
    [ChunkFirstEnemyExtraNames] = {Plain, 4, 1},
    [ChunkSecondEnemyExtraNames] = {Plain, 4, 1},
    [ChunkThirdEnemyExtraNames] = {Plain, 4, 1},
    [ChunkFourthEnemyExtraNames] = {Plain, 4, 1},
    [ChunkFrogsCountdown] = {Plain, 4, 1},
    [ChunkPyramidSpeedupCountdown] = {Plain, 4, 1},
    [ChunkSweepTotal] = {Plain, 4, 1},
    [ChunkFormationTotal3] = {Plain, 4, 1},
    [ChunkFormationTotal2] = {Plain, 4, 1},
    [ChunkFormationTotal1] = {Plain, 4, 1},
    [ChunkFormationTotal0] = {Plain, 4, 1},
    [ChunkSoldierStrengthTicks] = {Plain, 4, 1},
    [ChunkStorages] = {Plain, sizeof(BuildingStorageRecord), 200},
    [ChunkTradeLimits] = {Compressed, sizeof(EmpireTradeAmounts), 20},
    [ChunkTradeAmounts] = {Compressed, sizeof(EmpireTradeAmounts), 20},
    [ChunkSoldiersAvailable] = {Plain, 4, 1},
    [ChunkNextBuildingSerial] = {Plain, 4, 1},
    [ChunkUnusedRouteCountFirst] = {Plain, 4, 1},
    [ChunkWeightedRouteCount] = {Plain, 4, 1},
    [ChunkRouteSearchCount] = {Plain, 4, 1},
    [ChunkUnusedRouteCountSecond] = {Plain, 4, 1},
    [ChunkEntryX] = {Plain, 4, 1},
    [ChunkEntryY] = {Plain, 4, 1},
    [ChunkExitX] = {Plain, 4, 1},
    [ChunkExitY] = {Plain, 4, 1},
    [ChunkInvasionSequence] = {Plain, 2, 1},
    [ChunkRepairAttempts] = {Plain, 4, 1},
    [ChunkRepairFailures] = {Plain, 4, 1},
    [ChunkMapName] = {Plain, 65, 1},
    [ChunkCityBookmarks] = {Plain, 8, 4},
    [ChunkSweepCountdown] = {Plain, 4, 1},
    [ChunkEntryTile] = {Plain, 4, 1},
    [ChunkExitTile] = {Plain, 4, 1},
    [ChunkUnusedSettings] = {Plain, 4, 99},
    [ChunkMeadow] = {Plain, 1, GridTiles},
    [ChunkEvents] = {Plain, 18628, 1},
    [ChunkFerryQueues] = {Plain, sizeof(FerryQueueRecord), 50},
    [ChunkFerryPaths] = {Plain, 44, 50},
    [ChunkUnusedNames] = {Plain, 4, 4},
    [ChunkHistory] = {Plain, sizeof(SavedHistory), 10},
    [ChunkEmpireCitySlots] = {Compressed, 32, 40},
    [ChunkEmpireObjects] = {Compressed, sizeof(EmpireObjectRecord), 200},
    [ChunkEmpireRoutes] = {Compressed, sizeof(EmpireRoute), 50},
    [ChunkVariation] = {Plain, 1, GridTiles},
    [ChunkVegetationRates] = {Plain, 20, 1},
    [ChunkSphinxSpots] = {Plain, sizeof(MonumentSpotAnimation), 22},
    [ChunkFloodplain] = {Compressed, sizeof(FloodplainSettings), 1},
    [ChunkServiceVisits] = {Compressed, 4, GridTiles},
    [ChunkSunTempleSpots] = {Plain, sizeof(MonumentSpotAnimation), 13},
    [ChunkArchitectNames] = {Plain, 4, 1},
    [ChunkConstableNames] = {Plain, 4, 1},
    [ChunkTaxCollectorNames] = {Plain, 4, 1},
    [ChunkMagistrateNames] = {Plain, 4, 1},
    [ChunkFerryBoatNames] = {Plain, 4, 1},
    [ChunkTowerSentryNames] = {Plain, 4, 1},
    [ChunkEnemyType7Names] = {Plain, 4, 1},
    [ChunkEnemyType6Names] = {Plain, 4, 1},
    [ChunkEnemyType5Names] = {Plain, 4, 1},
    [ChunkEnemyType4Names] = {Plain, 4, 1},
    [ChunkEnemyType0Names] = {Plain, 4, 1},
    [ChunkEnemyType2Names] = {Plain, 4, 1},
    [ChunkEnemyType1Names] = {Plain, 4, 1},
    [ChunkEnemyType3Names] = {Plain, 4, 1},
    [ChunkEnemyShipNames] = {Plain, 4, 1},
    [ChunkBedouinNames] = {Plain, 4, 1},
    [ChunkTutorialFlags] = {Plain, 1, 26},
    [ChunkMenuFlags] = {Plain, 1, 15},
    [ChunkBuildingTypes] = {Compressed, 1, GridTiles},
    [ChunkGameIsReplay] = {Plain, 1, 1},
    [ChunkFertility] = {Compressed, 1, GridTiles},
    [ChunkSmallObeliskSpots] = {Plain, sizeof(MonumentSpotAnimation), 10},
    [ChunkLargeObeliskSpots] = {Plain, sizeof(MonumentSpotAnimation), 18},
    [ChunkMummyLimit] = {Plain, 4, 1},
    [ChunkDifficulty] = {Plain, 4, 1},
    [ChunkMissionRecords] = {Plain, 12, 1},
    [ChunkLibrarySpots] = {Plain, sizeof(MonumentSpotAnimation), 27},
    [ChunkCaesareumSpots] = {Plain, sizeof(MonumentSpotAnimation), 27},
    [ChunkLighthouseSpots] = {Plain, sizeof(MonumentSpotAnimation), 15},
    [ChunkAbuSimbelSpots] = {Plain, sizeof(MonumentSpotAnimation), 56},
    [ChunkRoyalTombSpots] = {Plain, sizeof(MonumentSpotAnimation), 75},
};

void SavedGameSchemaBind(ChunkDescriptor descriptors[SavedSceneChunks],
    void *const destinations[SavedSceneChunks],
    const ChunkMigrationRecord *messageMigrations,
    const ChunkMigrationRecord *eventMigrations)
{
    for (uint32_t i = 0; i < SavedSceneChunks; ++i) {
        descriptors[i].codec = shapes[i].codec;
        descriptors[i].destination = destinations[i];
        descriptors[i].elementSize = shapes[i].size;
        descriptors[i].elementCount = shapes[i].count;
        descriptors[i].migrations = i == ChunkMessages ? messageMigrations :
            i == ChunkEvents ? eventMigrations : NULL;
    }
}

void SavedGameSchemaBindWrite(
    struct ScenarioWriteChunkLive *chunks,
    void *const destinations[SavedSceneChunks])
{
    for (uint32_t i = 0; i < SavedSceneChunks; ++i) {
        chunks[i].compressed = shapes[i].codec;
        chunks[i].data = destinations[i];
        chunks[i].size = (uint32_t)shapes[i].size;
        chunks[i].count = (uint32_t)shapes[i].count;
        chunks[i].unresolved10 = 0;
    }
}
