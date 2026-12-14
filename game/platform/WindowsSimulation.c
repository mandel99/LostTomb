/* Host binding of the city simulation ticks to a loaded mission scene. */
#include "platform/WindowsCityConstruction.h"
#include "platform/WindowsSimulation.h"
#include "walker/WalkerMotionIds.h"
#include "building/BuildingTypeIds.h"
#include "platform/WindowsTimedWindow.h"
#include "ui/WindowIds.h"
#include "platform/WindowsGameInput.h"
#include "building/BuildingStateIds.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "building/TickCounters.h"
#include "building/TypeQueries.h"
#include "religion/BastBlessing.h"
#include "commerce/ResourceSupply.h"
#include "commerce/StorageWithdraw.h"
#include "building/Lifecycle.h"
#include "core/StaticObjects.h"
#include "city/Labor.h"
#include "city/LaborUnemployment.h"
#include "walker/Create.h"
#include "walker/WalkerMoreActions.h"
#include "walker/RecordQueries.h"
#include "military/HerdInitializeLive.h"
#include "population/NativeSettlements.h"
#include "editor/TerrainKinds.h"
#include "editor/Validation.h"
#include "building/Allocation.h"
#include "building/HouseHealth.h"
#include "building/HouseMerge.h"
#include "map/BuildingTiles.h"
#include "map/SurfaceTiles.h"
#include "population/HouseEconomy.h"
#include "population/HouseEvolve.h"
#include "population/HouseConsumption.h"
#include "population/HouseFoodConsumption.h"
#include "population/PlayerCensusLive.h"
#include "population/Displaced.h"
#include "population/DemographyTables.h"
#include "building/HousingWarnings.h"
#include "simulation/DebtPenalty.h"
#include "commerce/EmpireQueries.h"
#include "simulation/FloodCanals.h"
#include "city/SentimentUpdateLive.h"
#include "city/Prosperity.h"
#include "runtime/CityWarning.h"
#include "religion/GodEffects.h"
#include "walker/RandomDestinationLive.h"
#include "simulation/FloodSimulation.h"
#include "runtime/AmbientTileLive.h"
#include "building/LifecycleData.h"
#include "platform/WindowsGameInput.h"
#include "building/RecordLeafQueries.h"
#include "building/ConstructionCommit.h"
#include "building/TempleImages.h"
#include "map/FerryRouting.h"
#include "map/SurfaceQueries.h"
#include "walker/NavalWalkersLive.h"
#include "walker/FerryBoarding.h"
#include "walker/TransportUnloadLive.h"
#include "walker/CartPusherLive.h"
#include "walker/CrossCountryRoamersLive.h"
#include "walker/EntertainerLive.h"
#include "walker/EntertainerDestination.h"
#include "walker/MarkerWalkersLive.h"
#include "walker/CartImageLive.h"
#include "commerce/DeliveryFinishLive.h"
#include "commerce/IndustryDelivery.h"
#include "commerce/StorageDeliveryDestination.h"
#include "commerce/StorageQueries.h"
#include "commerce/GranaryRepair.h"
#include "building/OccupancyQuery.h"
#include "map/RoadAccess.h"
#include "ui/CityUndoLive.h"
#include "population/HouseImageRefresh.h"
#include "scenario/SceneRouting.h"
#include "commerce/WarehouseTrade.h"
#include "platform/WindowsCityUi.h"
#include "scenario/TutorialComplete.h"
#include "city/FoodSupply.h"
#include "city/FoodRate.h"
#include "population/Criminals.h"
#include "ui/CheatActions.h"
#include "city/CellCollapse.h"
#include "editor/EventList.h"
#include "events/EventActions.h"
#include "events/EventFollowup.h"
#include "events/InvasionEvent.h"
#include "map/ConstructionRegionImages.h"
#include "map/SurfaceTiles.h"
#include "map/TerrainQueries.h"
#include "military/InvasionLaunch.h"
#include "runtime/CityRotation.h"
#include "runtime/NativeLeafQueries.h"
#include "runtime/SoundEffectRequest.h"
#include "ui/CityMessagePublish.h"
#include "walker/CombatInit.h"
#include "commerce/EmpireImages.h"
#include "commerce/TradeModeLive.h"
#include "commerce/UndoStoreProbe.h"
#include "events/FloodChangeEvent.h"
#include "events/GiftEvent.h"
#include "events/EarthquakeTile.h"
#include "events/EarthquakeStep.h"
#include "events/RequestDueMonths.h"
#include "military/LegionRequests.h"
#include "military/RequestRecallLive.h"
#include "scenario/RequestTravel.h"
#include "simulation/Disease.h"
#include "building/SpecialAccess.h"
#include "religion/EffectSpawnLive.h"
#include "walker/TargetExtensions.h"
#include "walker/TargetSearchLive.h"
#include "walker/TileTargetLive.h"
#include "walker/AnimalChoices.h"
#include "walker/WaterDestinationLive.h"
#include "map/BuildingAccessQueries.h"
#include "city/FinanceMoney.h"
#include "population/HouseServices.h"
#include "building/FarmGrowth.h"
#include "building/IndustryProduction.h"
#include "map/FarmTiles.h"
#include "building/DockAccess.h"
#include "map/RouteTargetsAndPaths.h"
#include "map/RoutingSearch.h"
#include "map/VegetationGrowthLive.h"
#include "city/HealthRatingLive.h"
#include "city/RatingUpdates.h"
#include "monuments/GoalScoreLive.h"
#include "monuments/PyramidPlacementTables.h"
#include <math.h>
#include "monuments/Definitions.h"
#include "monuments/PyramidImages.h"
#include "scenario/DefinitionCounts.h"
#include "scenario/SceneUi.h"
#include "simulation/CultureRatings.h"
#include "city/AdvisorFinance.h"
#include "ui/AdvisorInitialize.h"
#include "commerce/LuxuryGoods.h"
#include "commerce/TraderSpawn.h"
#include "simulation/DebtBailout.h"
#include "core/X87Numeric.h"
#include "map/TerrainUpdatesLive.h"
#include "runtime/WalkerActionProfile.h"
#include "scenario/MissionOutcomeLive.h"
#include "simulation/FloodListProcess.h"
#include "simulation/FloodSeasonLive.h"
#include "simulation/FloodSeasonUpdates.h"
#include "simulation/FloodTileLive.h"
#include "walker/UpdateCycleLive.h"
#include "walker/MigrantActionsLive.h"
#include "walker/CombatSteps.h"
#include "walker/ServiceActionsLive.h"
#include "walker/HerdActionsLive.h"
#include "walker/ServiceRoamLive.h"
#include "walker/TargetHerdLive.h"
#include "map/AnimalNeighborLive.h"
#include "population/ServiceProvision.h"
#include "walker/RouteDirectionLive.h"
#include "walker/RouteToDestinationLive.h"
#include "walker/ServiceDispatchLive.h"
#include "walker/TerrainCheckLive.h"
#include "walker/BedouinLive.h"
#include "walker/EnemySoldierLive.h"
#include "walker/LumberjackLive.h"
#include "walker/ReedGathererLive.h"
#include "map/TerrainTargetSearch.h"
#include "walker/RouteClosest.h"
#include "walker/HunterLive.h"
#include "walker/SpearLive.h"
#include "walker/ArrowLive.h"
#include "walker/BirdLive.h"
#include "walker/LocustLive.h"
#include "walker/FishingBoatLive.h"
#include "walker/WallSentryLive.h"
#include "walker/WarehousemanLive.h"
#include "walker/TraderLive.h"
#include "walker/MarketBuyerLive.h"
#include "walker/PredatorLive.h"
#include "walker/SoldierLive.h"
#include "walker/ServiceChoicesLive.h"
#include "monuments/RoyalTombQueries.h"
#include "monuments/ResourceConsumptionLive.h"
#include "monuments/PyramidEntranceTables.h"
#include "monuments/CompletionLive.h"
#include "monuments/PyramidTileQuery.h"
#include "monuments/ScenarioSlots.h"
#include "monuments/MonumentLaborerChecks.h"
#include "monuments/BaseProgress.h"
#include "monuments/BuildRequirements.h"
#include "rendering/MonumentSceneData.h"
#include "walker/TombArtisanLive.h"
#include "walker/HunterTargetLive.h"
#include "platform/WindowsCheats.h"
#include "platform/WindowsEditor.h"
#include "commerce/BuyerNextStop.h"
#include "commerce/BuyerLoad.h"
#include "commerce/BazaarSources.h"
#include "commerce/ExportYardSearch.h"
#include "commerce/TraderRecords.h"
#include "commerce/ShipBuyFromYard.h"
#include "commerce/ShipSellFromYard.h"
#include "commerce/YardImportCapacity.h"
#include "walker/FishingLive.h"
#include "walker/FishingTradeLive.h"
#include "building/WalkerGenerationLive.h"
#include "walker/CombatReset.h"
#include "commerce/MarketSelection.h"
#include "commerce/MarketStorageSearch.h"
#include "military/RecruitmentLive.h"
#include "military/AcademyQueries.h"
#include "military/ShipwrightDemand.h"
#include "walker/LaborerWorkLive.h"
#include "rendering/OverlayMetrics.h"
#include "building/OccupancyQuery.h"
#include "simulation/IndustryProduction.h"
#include "core/RingQueue.h"
#include "map/EntertainerDistances.h"
#include "monuments/ScenarioSlots.h"
#include "military/BoatDockStates.h"
#include "walker/WarshipHelpersLive.h"
#include "walker/WarshipPatrolLive.h"
#include "platform/WindowsShipTargets.h"
#include "core/DynamicQueueGrowth.h"
#include "simulation/FloodEnd.h"
#include "ui/WalkerPhraseLive.h"
#include "commerce/StorageGatheringRank.h"
#include "walker/FiremanLive.h"
#include "walker/CombatTargetLive.h"
#include "walker/ChainCallbacks.h"
#include "walker/HerdTargetLive.h"
#include "walker/FishingSpotLive.h"
#include "walker/ExplosionLive.h"
#include "walker/NobleLive.h"
#include "walker/TowerSentryLive.h"
#include "walker/MarketTraderLive.h"
#include "walker/PriestLive.h"
#include "walker/CaravanDonkeyLive.h"
#include "walker/StandardBearerLive.h"
#include "walker/ServiceRoamersLive.h"
#include "military/NavalBehavior.h"
#include "walker/MummyLive.h"
#include "walker/PlagueCitizenLive.h"
#include "walker/FrogLive.h"
#include "walker/LawWalkersLive.h"
#include "walker/FestivalPriestLive.h"
#include "walker/SledLive.h"
#include "walker/SledPullerLive.h"
#include "monuments/PyramidWorkers.h"
#include "monuments/PyramidImages.h"
#include "walker/CarpenterLive.h"
#include "walker/LaborerLive.h"
#include "walker/TargetExtensions.h"
#include "monuments/PyramidLevelWaitLive.h"
#include "monuments/LaborerJobFinders.h"
#include "monuments/PyramidWorkerDispatch.h"
#include "monuments/PyramidFrontierSort.h"
#include "monuments/TempleWorkerLive.h"
#include "monuments/PyramidBlockWorkLive.h"
#include "monuments/PyramidConstruction.h"
#include "monuments/UndoMausoleumParts.h"
#include "runtime/AmbientSelectLive.h"
#include "runtime/SoundVolumeStep.h"
#include "runtime/SoundStreamFade.h"
#include "monuments/MausoleumProjection.h"
#include "building/KingdomAccess.h"
#include "monuments/PyramidAssignWorker.h"
#include "monuments/SphinxWork.h"
#include "monuments/AbuSimbelWork.h"
#include "monuments/PyramidWorkTables.h"
#include "monuments/PyramidDemolition.h"
#include "core/CrtQsort.h"
#include "monuments/TombWorkSearch.h"
#include "monuments/SunTempleParts.h"
#include "monuments/TileRemoval.h"
#include "monuments/ComplexMonumentTables.h"
#include "monuments/MonumentObjects.h"
#include "scenario/SceneMonumentImages.h"
#include "monuments/ImageQueries.h"
#include "monuments/MonumentWorkSpots.h"
#include "walker/CrossCountrySetup.h"
#include "military/EnemyShipQueries.h"
#include "military/TransportBoats.h"
#include "events/InvasionWarning.h"
#include "walker/FollowAndAttackLive.h"
#include "walker/RangedAttackLive.h"
#include "walker/NavigationLive2.h"
#include "walker/CombatTargetScanLive.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "map/TerrainQueries.h"
#include "building/TypeQueries.h"
#include "walker/CriminalLive.h"
#include "walker/TargetExtensions.h"
#include "map/ReachabilityVariants.h"
#include "map/RouteExtensions.h"
#include "map/WeightedTargetLive.h"
#include "map/RouteTargetsAndPaths.h"
#include "map/NativeLeafQueries.h"
#include "map/RoutingSearch.h"
#include "walker/ProjectileTargetLive.h"
#include "walker/SoldierTickLive.h"
#include "walker/Sound.h"
#include "ui/SidebarLayout.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsCityUi.h"
#include "military/FormationCounts.h"
#include "military/ArmyUpdate.h"
#include "military/EnemyQueries.h"
#include "ui/UnitCommandUi.h"
#include "map/ReachabilityVariants.h"
#include "map/RouteExtensions.h"
#include "events/EventMonthTick.h"
#include "events/EventWrappers.h"
#include "religion/GodMoodLive.h"
#include "runtime/SimulationTick.h"
#include "map/ConstructionFootprint.h"
#include "map/WaterLiftPropagation.h"
#include "map/HouseWater.h"
#include "population/FoodSupplyQuery.h"
#include "building/FarmHarvest.h"
#include "simulation/IndustryProduction.h"
#include "simulation/IndustryQueries.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "city/Taxes.h"
#include "map/DesirabilityRebuild.h"
#include "map/ServiceVisit.h"
#include "military/FormationMoraleLive.h"
#include "population/Migration.h"
#include "population/CultureMetrics.h"
#include "population/PlayerCensusLive.h"
#include "scenario/SavedGameInitialize.h"
#include "scenario/SavedSceneNative.h"
#include "scenario/ScenarioMetadata.h"
#include "simulation/DayTick.h"
#include "simulation/FinanceCalendar.h"
#include "simulation/TickPhases.h"
#include "military/NativeOrders.h"
#include "military/FormationCreateLive.h"
#include "military/FormationSpawnLive.h"
#include "walker/WalkerStateIds.h"

enum {
    MissingArmies = 1u << 0, MissingGods = 1u << 1, MissingSound = 1u << 3,
    MissingGodEffect = 1u << 2, MissingInvasion = 1u << 4,
    MissingWalker = 1u << 5, MissingMonumentAnimation = 1u << 6,
    MissingRatings = 1u << 7, MissingAutosave = 1u << 8,
    MissingOutcome = 1u << 11, MissingEarthquake = 1u << 12,
    MissingFarmWarning = 1u << 13,
    MissingMessage = 1u << 9, MissingTutorial = 1u << 10
};

/* Runtime-only native globals (not part of the saved chunks). */
typedef struct SimulationRuntimeGlobals {
    int32_t phaseFlag;            /* 0x00F53FD0 */
    int32_t soundPlaying;         /* 0x00F55B94 */
    uint32_t flag78d784;          /* 0x0078D784 */
    uint32_t tick47[4];            /* 0x0078D5C8/0x0078D5CC/0x0078D5DC/0x0078D5E0 */
    uint8_t autosaveDone;         /* 0x00E3908C */
    int32_t undoReady;            /* 0x00BC968C */
    uint32_t eventPopup;          /* 0x00E950DC */
    int32_t serviceDecayCounter; /* 0x00BCA344 */
    int32_t eventCounters[20];    /* 0x00E95124..0x00E95170 */
    uint8_t tombMaterialRequests[4]; /* 0x006F936C/6F5694/6DEA2C/6E91D4 */
    int32_t mapWidth, mapHeight; /* 0x00BCA2D0/0x00BCA2D4 */
    int32_t wellCount, wellIndex; /* 0x0078D7F0/0x0078D7F4 when not saved */
    int32_t desirabilityMark;      /* 0x00BC9768 */
    uint32_t fireSpreadDirection; /* 0x0078D808, not in a saved chunk */
    int32_t highestWalker;         /* 0x00BCD5F0, rebuilt from the walker table */
    uint8_t farmSchedule[10];      /* 0x00BCA350 */
    int32_t criminalTick;          /* 0x00978D80 when not saved */
    int32_t menuItemCounts[TutorialMenuButtonCount]; /* 0x006FDC58 */
    uint32_t foodEditorActive;    /* 0x00784BBC when not saved */
    uint32_t tileRows, tileColumns; /* 0x00BC9738/0x00BC973C */
    uint32_t searchTile;           /* ring actor search cursor */
    int32_t buildRotation;         /* 0x00BC9714, owned by construction UI natively */
    uint32_t ferryState, firstFerry; /* 0x00BCA310/0x00BC9800 until the runtime binds */
    BuildingRepairQueueEntry repairQueue[10]; /* 0x009783C0 when not saved */
    int32_t expansionX, expansionY; /* 0x0078D770/0x0078D76C */
    uint32_t stockTotals[12];      /* 0x0078D590 */
    int32_t soldiersAvailable;     /* 0x00BCB9AC when not saved */
    int32_t specialSpawned;        /* 0x0078D584 when not saved */
    uint8_t generationReset;       /* 0x00BCA348 when not saved */
    int32_t gatherResource;        /* 0x0078D58C when not saved */
    int32_t priestNames[5];        /* 0x00D056A0..0x00D056B0 */
    int32_t floodState;            /* copy of 0x00D386D4 for the laborer search */
    /* Command-window ship selection 0x00D05700/04/08/0C: owned by the city
       construction host; no selection reaches the simulation yet. */
    int32_t selectedTransport, selectedWarship, transportSelected, warshipSelected;
    int32_t houseCursor, houseStatus, routingDirty; /* 0x0078D838/0x0078D7E4/0x0078D588 */
    int32_t housesFrozen;          /* 0x00978D70 when not saved */
    uint32_t negativeInfluence;    /* 0x00EADCD4 when not saved */
    int32_t buildingTool;          /* 0x00BC9690 when not saved */
    int32_t currentWalkerId;      /* 0x00D056F8, not in a saved chunk */
    uint8_t floodRevalidation;     /* 0x00BCA30C when not saved */
    uint32_t placementCursor, undoCursor; /* 0x00BC9728/0x00BC9684 when not saved */
    int32_t undoTicks, tilesOutOfRange; /* 0x00BC9688/0x00BC9734 when not saved */
    int32_t lastFireTick, lastCollapseTick, fireMessageFlag; /* 0x00E950F0/EC/E0 */
    int32_t fireCount, collapseCount; /* 0x00E95178/0x00E9517C when not saved */
    int32_t dockCount, obeliskState, burningCount; /* 0x00BCB9B0/0x00775678/0x0078D7FC, not saved */
    int32_t pavedRefreshPending;  /* 0x0077567C when not saved */
    uint32_t roadsPlaced;          /* 0x00BC971C */
    uint8_t zeroByte;
    uint8_t vegetationFound[4];    /* 0x00978D98..0x00978D9B */
    AnimationTickCounters animation; /* 0x00D3B40C..0x00D3B430 */
    uint32_t activeWalkers;        /* 0x00D056F4 */
    int32_t walkerMoveMode;       /* 0x00BCD5E8 */
    uint32_t serviceRow, serviceColumn, serviceCursor; /* 0x00D3B4E0/E4, 0x00BC9768 scratch */
    uint32_t bridgeTurn;           /* 0x00BC96C8, written by the rotation 0x00409EB0 */
    int32_t maximumCrime, maximumTax; /* 0x009AB9DC/0x009AB9E8 */
    int32_t maximumWall, maximumNearby; /* 0x009AB9E0/0x009AB9E4 */
    uint32_t roamChoices[8];       /* 0x00BC97C0 */
    int32_t animalResultY;        /* 0x00D3B4E0 search scratch */
    int32_t distanceX, distanceY; /* 0x00D3B4FC/0x00D3B4F8 distance scratch */
    int32_t walkerDirection, walkerCartDirection; /* 0x00E94E00/0x00BCB9A0 */
    uint8_t reversePath[500];      /* 0x00F533C8 */
    uint32_t adjacentTile, adjacentFlags[8]; /* 0x00BC9768/0x00BC97C0 flood scratch */
    int32_t recedeTick, lastRecedeTick; /* 0x005DF75C/0x005DF760, native initial -1 */
    double floodYearScale;        /* 0x00D05718 */
    uint8_t populationFailure, forceWin; int8_t outcome; /* 0x00EA17FC/0x00E38DD8/0x00E38DD9 */
    uint8_t outcomeFlags[3];
    int32_t outcomeTool, outcomeVideo, victoryAlternate; /* 0x006059E8/0x00F54118/0x00E3907C */
    int32_t dockWarningTimer;     /* 0x00E9519C, runtime only */
    uint8_t invasionSearchFlag;   /* 0x0078A634, outside the saved chunk */
    int32_t currentEventIndex;    /* 0x005D9A40, native initial -1 */
    int32_t cultureLowest, cultureLowestIndex, cultureBonus; /* 0x005C9348/0x00705738/0x00705734 */
    int32_t liftCount, liftCursor; /* 0x0078D83C/0x0078D840 */
    int32_t liftOrientation, liftRawOrientation; /* 0x00BC96DC/0x00BC96D8 scratch */
    int32_t canalQueue[1000], canalHead, canalTail; /* 0x0078C414/410/40C */
    int32_t candidateCount;        /* 0x0096E6B0 search scratch */
    int32_t enemyCount;            /* 0x00BCA844 constable scratch */
    int32_t enemyIds[100];         /* 0x00BCA6B4 constable scratch */
    int32_t enemyOffsets[100];     /* 0x00BCA524 constable scratch */
    int32_t candidateTiles[4000];  /* 0x0096E6B4 search scratch */
    int32_t candidateBuildings[4000]; /* 0x00972534 search scratch */
    int32_t routeSource, routeTail, routeHead; /* 0x00EAE004/008/00C search scratch */
    uint8_t deferredVisits[AnimalRoutingQueueLength]; /* 0x00EAE010 */
    int32_t formationEventIds[49]; /* 0x00BCA45C scratch of 0x004B7C80 */
    uint8_t formationEventFlags[49]; /* 0x00BCA428 scratch of 0x004B7C80 */
    int32_t winHouseCount;        /* 0x00EADB28, stored by 0x004F6AD0, not saved */
    /* The god-effect cells outside the saved chunks. */
    int32_t plagueHouse, plagueActive; /* 0x0070E12C/0x0070E138 */
    int32_t malariaHouse, diseaseHouse; /* 0x0070E128/0x0070E124 */
    int32_t malariaPending, diseasePending; /* 0x0070E134/0x0070E130 */
    int32_t workshopGold[2];            /* gold delivered/total; Ptah never adds gold */
    uint8_t mummyRevenge;               /* 0x00EA137C when not saved */
    int32_t rangedTargetX, rangedTargetY; /* 0x00D3B4E4/0x00D3B4E0 soldier scratch */
    int32_t rangedLimit;                /* 0x00BCD5EC */
    int32_t weightedRouteCount;        /* 0x00EADFD8, weighted route searches */
    int32_t armyTotals[4];              /* copy of 0x00D05630..0x00D0563C for 0x004B8CF0 */
    int32_t soldierStrengthTicks;      /* 0x00D0562C */
    int32_t legionMoveOffsets[16];     /* 0x00BCA360 */
    int32_t legionResultX, legionResultY; /* 0x00BCB9A8/0x00BCB9A4 */
    uint32_t walkerSoundEnabled;       /* closed gate while the walker catalog is not loaded */
    SidebarClipPositions sidebarEdges; /* 0x00F53F64/0x00F53F60 */
    int32_t sidebarExpanded;            /* 0x00F53F78 before the city UI exists */
    DigitalSoundRequest walkerSoundRequest; /* 0x00E92DA8 */
    uint32_t mathBypass;                /* 0x012663C0 */
    int32_t mathErrno;                  /* 0x01266430 */
} SimulationRuntimeGlobals;

struct WindowsSimulation {
    WindowsStartupHost *host;
    MissionScene *scene;
    const SavedSceneStorage *saved;
    SimulationRuntimeGlobals g;
    TickPhaseContext tick;
    TickPhaseOperations tickOps;
    DayTickContext day;
    DayTickOperations dayOps;
    LifecycleContext lifecycle;
    MigrationContext migration;
    DisplacedPopulationContext displaced;
    HousingWarningContext migrationWarnings;
    int32_t (*autosave)(void *user, const char *file); /* 0x004D4E20 writer */
    int32_t ambientStreamCurrent; /* 0x00F55B80 (zero-initialized) */
    WindowsTombImages tombOverlayImages[4];
    CityOverlayRefreshContext tombOverlay;
    void *autosaveUser;
    ServiceVisitDecayState serviceDecay;
    NativeMapLeafContext mapLeaf;
    DesirabilityRingContext desirabilityRings;
    DesirabilityRebuildContext desirability;
    CityLaborContext labor;
    UnemploymentContext unemployment;
    WalkerTileChainContext tileChain;
    CityRotationContext rotation;          /* map rotation 0x00409EB0 */
    CityRotationWalkerContext rotationWalkers;
    WalkerCreateContext walkerCreate;
    /* 0x00D05640 + 4 * slot: each counter is its own saved DWORD chunk. */
    int32_t *nameSlots[WalkerNameCounterCount];
    WalkerNameCounters nameCounters;
    int namesOk;
    WindowsCityMessages messages;
    /* The city input's ship selection, NULL until it is bound. */
    const int32_t *selectedTransport, *transportActive, *selectedWarship, *warshipActive;
    InfoIndustryLiveContext industryInfo;
    FoodSupplyQueryContext food;
    MapHouseWaterContext houseWater;
    FarmGrowthContext farmGrowth;
    IndustryProductionContext production;
    IndustryProductionOperations productionOps;
    CriminalContext criminals;
    TutorialMenuCountsContext menuCounts;
    TutorialCompletionContext tutorial;
    TutorialMissionMessagesContext tutorialMessages;
    TempleWageBonusContext foodRequestedCity, foodSelectedCity;
    FoodRateContext foodRate;
    CityFoodContext foodPlayerOne;
    CityFoodUpdateContext foodUpdate;
    WarehouseTradeContext warehouse;
    MapBuildingTilesContext tiles;
    HouseHealthContext health;
    BuildingAllocationContext allocation;
    HouseMergeContext merge;
    HouseImageRefreshContext imageRefresh;
    HouseEconomyContext economy;
    HouseEvolveContext evolve;
    HouseConsumptionContext consumption;
    FerryContext ferry;
    FerryLive ferryWalker;                 /* type 76 */
    WaterTargetContext fishingWater;
    FishingBoatLive fishingBoat;           /* type 25 */
    WalkerTargetLive wallTarget;
    WallSentryLive wallSentry;             /* type 42 */
    WaterTargetContext storageDistance;    /* 0x0045DC50 */
    StorageSourceContext storageSource;    /* 0x0045BB50 */
    StorageGatheringContext gathering;      /* 0x0045B880 */
    StorageGatheringOperations gatheringOps;
    uint32_t pickedFood;                          /* 0x0078D99C */
    WarehousemanLive warehouseman;          /* type 9 */
    WalkerPhraseContext tradeChecks;       /* 0x004434E0..0x0045D180 */
    TraderYardContext traderYard;          /* 0x004450C0 */
    TraderYardOperations traderYardOps;
    int32_t tradeScratch[2][36];                  /* 0x00775780, 0x007756F0 */
    const TradePrice *tradePrices;         /* 0x005D2C48 */
    TraderWalkerLive trader;                /* types 19 and 58 */
    WaterTargetContext shipWater;          /* 0x004808A0, 0x004809B0 */
    int32_t shipBlockedMessages;                 /* 0x00E95184 */
    TradeShipLive tradeShip;               /* type 20 */
    ImportYardContext importYard;          /* 0x00445670 */
    ImportYardOperations importYardOps;
    ExportYardContext exportYard;          /* 0x00445AC0 */
    ExportYardOperations exportYardOps;
    YardImportContext yardImport;          /* 0x004454D0 */
    FishingTradeLive dockImport;           /* 0x00495840 */
    FishingContext dockExport;             /* 0x00495950 */
    ShipBuyContext shipBuy;                /* 0x00445980 */
    ShipBuyOperations shipBuyOps;
    ShipSellContext shipSell;              /* 0x00445E50 */
    ShipSellOperations shipSellOps;
    DockPusherLive dockPusher;             /* type 38 */
    BazaarSourceContext bazaarSources;     /* 0x00456760 */
    BazaarSourceOperations bazaarSourceOps;
    BuyerLoadContext buyerLoad;            /* 0x00496C70/0x00496DE0 */
    BuyerDispatchContext buyerDispatch;    /* 0x00495CF0 */
    BuyerDestinationContext buyerDestination; /* 0x00495C10 */
    BuyerNextStopBindings buyerNext;       /* 0x00496060 */
    MarketBuyerLive marketBuyer;           /* type 39 */
    WorkCampContext genCamp;
    GuildSpawnContext genGuild;
    FarmHarvestContext genFarm;
    MapTerrainView genMap;
    WaterSupplyImageContext genWaterSupply;
    RecruiterSpawnContext genRecruiter;
    WalkerCombatResetContext genCombatReset;  /* 0x00461F90 */
    MarketImageContext genMarketImage;        /* 0x004673C0 */
    MarketStorageSearchContext genMarketSearch; /* 0x00456FC0 */
    YardDispatchContext genYard;               /* 0x0045BF00 */
    YardDispatchOperations genYardOps;
    RecruitmentLiveContext genRecruitment;     /* 0x004B70C0 */
    LaborerWorkLive genLaborer;                /* 0x004BEEB0 */
    LaborerWorkOperations genLaborerOps;
    WalkerGenerationLiveState generation;            /* 0x00462180 */
    BoatDockContext boatDock;                  /* 0x004A4950/0x004A4A80 */
    WarshipHelpersLive warshipHelpers;
    WarshipPatrolLiveState warshipPatrol;           /* 0x004A6300 */
    TransportShipLive transportShip;           /* type 77 */
    WarshipLive warship;                        /* type 78 */
    int generationBound;
    int32_t *genImageGrid;                           /* 0x00B7482C */
    const int32_t (*genGroups)[2];                    /* 0x00F55BB4 */
    const BuildingStorageRecord *genYardStorages; /* 0x007900B8 */
    struct {                                           /* 0x00456FC0 search scratch */
        int32_t counts[27], nearest[27];               /* 0x0096E644, 0x0089B6D8 */
        int32_t tiles[27 * 4000], storages[27 * 4000]; /* 0x0089B744, 0x00904EC4 */
    } marketScratch;
    FerryMapContext ferryShore;
    FerryMapContext ferryMap; /* landing routes of 0x0047CBD0 */
    FerryBoardingContext ferryBoarding;
    TransportUnloadLiveState ferryUnload;
    const FormationValueRow *ferryRows;    /* 0x009784DC */
    struct {                                       /* type 4 */
        CartPusherLive live;
        CartImageContext image;
        DeliveryDestinationLive destination;
        DeliveryFinishLiveState finish;
        IndustryDeliveryContext industry;
        IndustryDeliveryOperations industryOps;
        FoodDestinationContext food;        /* .base: storage yard search */
        StorageDestinationOperations storageOps;
        FoodDestinationOperations foodOps;
        StorageWithdrawContext stock;
        CityUndoStorageContext storage;
        uint8_t *tutorialFlags;                   /* 0x007027B8 */
        int32_t understaffed;                      /* 0x00D05628 */
    } cart;
    CrossCountryRoamerLive crossRoamer;   /* types 7 and 8 */
    EntertainerLive entertainer;           /* types 15-18 and 105 */
    EntertainerDestinationContext entertainerVenue;
    RouteTilePlacementContext roads;
    ConstructionCommitContext undoCommit;
    CityUndoLiveContext undoLive;
    CityUndoPlayerExtras undoExtras[8];
    WaterRoutingContext waterRouting;
    WaterRoutingContext legionWater; /* water line over the route search scalars */
    DockAccessContext dockAccess;
    WaterTargetContext fighting;
    AnimalRoutingContext landRouting;
    VegetationGrowthLive vegetation;
    BuildingFootprintMap liftFootprint;
    WaterLiftImageState liftImage;
    FloodCanalContext canals;
    ConstructionFootprintContext liftPlacement;
    WaterLiftContext lifts;
    WaterLiftOperations liftOps;
    MapWaterSearch floodSearch;
    FloodEndContext floodEnd;
    FloodTileLiveContext floodTile;
    FloodProcessOperations floodProcess;
    FloodSeasonNumeric floodNumeric;
    FloodSeasonContext floodBegin;
    FloodSeasonLive floodSeason;
    UndoTickLive undoTimer;
    WalkerUpdateCycleLiveState walkerCycle;
    WalkerContactContext walkerContact;
    WalkerMotionContext walkerMotion;
    SecondaryRoadContext secondaryRoad;
    RoutePathBindings routePaths;
    RouteBacktrackContext routeBacktrack;
    RouteDestinationLive routeDestination;
    NativeOrderRouteContext legionRoute; /* 0x00518400 for terrain usage 9 */
    WalkerRouteDirectionContext routeDirection;
    TerrainCheckLive terrainCheck;
    WalkerServiceDispatch walkerService;
    WallServiceLive walkerWall;
    NearbyServiceContext walkerNearby;
    DiseaseUpdateContext disease;
    struct GodEffectBinding *activeGods; /* the binding of a running health update */
    WalkerRouteTickLive routeTick;
    SpeedScheduleContext walkerSpeed;
    MigrantActionContext migrants;
    ServiceActionContext services;
    ServiceRoamingOperations roamOps;
    ServiceRoamingContext roaming;
    WalkerMeleeContext roamMelee;
    FormationCountContext soldierFormations;
    WalkerSoundContext walkerSound;
    AmbientTileLive ambient;
    CityPixelHit *ambientHit; /* the mouse hit 0x0070E3F8 */
    CrtMathEnvironment walkerMath;
    ProjectileCreateContext projectiles;
    ProjectilePathContext projectilePath;
    ProjectileTargetLive rangedTarget;
    SoldierTickContext soldier;
    EnemySoldierLive enemySoldier;
    BedouinLive bedouin;
    EnemyQueryContext armyEnemy;
    LegionNativeContext armyLegion;
    ArmyOperations armyOperations;
    ArmyUpdateContext army;
    TerrainTargetSearch terrainTargets;
    LumberjackLive lumberjack;
    ReedGathererLive reedGatherer;
    ClosestRouteContext closestRoute;
    CriminalTargetLive criminalTarget;
    ThiefLive thief;
    TombRobberLive tombRobber;            /* type 24 */
    RobberTargetContext robberTarget;
    SpecialEntryMap robberPyramid;
    WindowsTombImageBinder tombImages;
    void *tombImagesData;
    /* Royal tomb job objects 0x006F9320/0x006F5648/0x006DE9E0/0x006E9188: the
       host keeps their fetch flag (+0x4C); the rest is the bound C below. */
    MonumentJobObject tombJobs[4];
    uint8_t tombFetch[4];
    MonumentLaborerContext monumentLaborer;
    MonumentStageContext monumentStage;
    TombArtisanLive tombArtisan;          /* type 108 */
    HerdTargetContext hunterPrey;
    HunterLive hunter;
    SpearLive spear;
    ArrowLive arrow;                       /* types 59 and 61 */
    BirdLive bird;                         /* type 68 */
    PredatorLive predator;                 /* types 82-84, 102-104 */
    SoldierLive playerSoldier;            /* types 11-13 */
    LocustLive locust;                     /* type 107 */
    FiremanLive fireman;                   /* type 10 */
    WalkerFireDispatchContext fireDispatch;
    FireSearchState fireSearch;           /* 0x0078D7F8/0x0078D800 scratch */
    JavelinLive javelin;                   /* type 60 */
    BallistaLive ballista;                 /* type 62 */
    CombatTargetContext combatTarget;
    WalkerChainCallbackContext chainCallbacks;
    FishingSpotLive fishingSpot;
    ExplosionLive explosion;
    NobleLive noble;
    TowerSentryLive towerSentry;
    MarketTraderLive marketTrader;
    PriestLive priest;
    CaravanDonkeyLive caravanDonkey;
    StandardBearerLive standardBearer;
    ServiceRoamerLive serviceRoamer;
    StaticImageLive staticImage;
    WaterTargetContext sentryTiles;
    MapFlagLive mapFlag;                  /* type 36 */
    RiverBoatLive riverBoat;              /* type 37 */
    WaterDriftLive waterDrift;            /* type 67 */
    WaterTargetContext driftWater;
    FormationSentryLive formationSentry;  /* type 57 */
    NavalContext naval;
    EnemyShipContext enemyShip;
    TransportContext navalTransport;
    WalkerNavigationLive2 navalNavigation;
    CombatTargetScanContext navalScan;
    EnemyWarshipAttackLiveState navalAttack;
    RangedAttackLive navalRanged;
    EventQueryContext navalQuery;
    EventCalendarView navalCalendar;
    InvasionWarningContext navalWarning;
    NativeLegionOrderContext navalOrders;
    GodEffectContext patrol;
    MummyLive mummy;
    PlagueCitizenLive plagueCitizen;
    ShowmanRetireLive showmanRetire;
    FrogLive frog;
    const int32_t (*miscGroups)[2];
    ConstableLive constable;
    MagistrateLive magistrate;
    FestivalPriestLive festivalPriest;
    MonumentWorkerMotionContext monumentMotion;
    FollowerLive follower;
    SledLive sled;
    SledPullerLive sledPuller;
    /* Guild builders 79-81 (0x004A7600, 0x004A7EA0, 0x004A8800). */
    PyramidFrontierSortState frontierSort;
    PyramidWorkerSelectionContext pyramidSelection;
    LaborerJobContext laborerJobs;
    LaborerDispatchContext laborerDispatch;
    LaborerPriorityLive laborerPriority;
    MonumentJobObject complexJobs[4]; /* caesareum, lighthouse, library, Abu Simbel */
    uint8_t complexFetch[4];
    MonumentCheckObject complexChecks[3];
    PyramidImageContext pyramidImages;
    PyramidDemolitionContext pyramidDemolition;
    PyramidConstructionContext pyramidConstruction;
    PyramidEntryContext pyramidEntry;     /* 0x004F5F10 */
    PyramidPartsContext pyramidParts;     /* 0x004EE780 */
    PyramidAssignContext pyramidAssign;
    PyramidWorkerDispatchContext pyramidDispatch;
    TempleWorkerLive templeWorker;
    PyramidBlockWorkContext blockWork;
    SphinxWorkContext sphinxWork;
    ObeliskWorkContext obeliskWork;
    AbuSimbelWorkContext abuSimbelWork;
    CarpenterLive carpenter;
    BricklayerLive bricklayer;
    StonemasonLive stonemason;
    LaborerLive laborer;                   /* type 85, 0x004A98B0 */
    /* Sun temple work (0x00541DE0): its monument object, image update and work spots. */
    MonumentJobObject sunTempleJob;
    MonumentWorkSpotContext sunTempleSpots;
    SunTempleWorkContext sunTempleWork;
    /* Mausoleum images and work (0x004DFBB0, 0x004E0050). */
    /* Caesareum, lighthouse, library and Abu Simbel (complexJobs order): their
       part records, image updates and work spots. */
    SceneMonumentImages *monumentImages; /* scene-owned, shared with the loader */
    MonumentTileContext monumentTiles;
    LifecycleMonumentParts monumentParts;
    EditorTerrainKindState monumentTerrain;
    MonumentWorkSpotContext complexSpots[3];
    ServiceChoicesContext roamChoices;
    WalkerRoadTurnContext roadTurn;
    ServiceRoamContext roam;
    HouseServiceContext houseService;
    EditorTerrainKindContext animalTerrain;
    AnimalCandidateContext animalCandidate;
    AnimalNeighborLive animalNeighbor;
    MapRingActorSearchContext animalSearch;
    HerdActionLive herdReact;
    HerdAnimalContext herd;
    int walkersOk;
    MissionOutcomeLive outcome;
    SimulationTickOperations nativeOps;
    SimulationTickContext nativeTick;
    const uint8_t *elevation;       /* 0x00AB623C */
    int messagesBound;
    LaborTypeCategory laborTypes[BuildingModelRecordCount];
    LaborBuildingModel laborModels[BuildingModelRecordCount];
    const uint32_t *yearlyImportsTotal, *yearlyExportsTotal;
    const uint32_t *interestRate;
    CrtRandom *random;
    uint32_t *fireSpreadDirection;
    int16_t houseIds[BuildingRecordCount];
    int32_t houseCount, houseIndex;
    uint64_t unboundTick, unboundDay;
    uint32_t unboundCallbacks;
    /* Contexts of 0x0040A160, rebuilt by WindowsSimulationBindAdvisors. */
    CityTaxContext advisorTaxes;
    AdvisorFinanceContext advisorFinance;
    AdvisorReasonState advisorReasons;
    FormationCountContext advisorFormations;
    CompletedMonumentContext advisorMonuments;
    CultureRatingContext advisorCulture;
    ProsperityExplanationContext advisorProsperity;
    KingdomExplanationContext advisorKingdom;
};

static void *Native(WindowsSimulation *s, SavedSceneNativeSymbolContext symbol,
    uint32_t bytes)
{
    return SavedSceneNativeSymbol(s->saved, symbol, bytes);
}

/* Native 0x005DA44C: nine (labor category, priority weight) pairs. */
static const LaborWeight laborWeights[9] = {
    {0, 4}, {1, 3}, {6, 2}, {3, 3}, {5, 1}, {8, 2}, {7, 1}, {2, 1}, {4, 1}};

_Static_assert(sizeof(BuildingModelRecord) == 40, "native model stride 0x28");

static void *NativeOr(WindowsSimulation *s, SavedSceneNativeSymbolContext symbol,
    uint32_t bytes, void *runtime)
{
    void *saved = Native(s, symbol, bytes);
    return saved != NULL ? saved : runtime;
}

/* ---- industry production 0x00455900 (this = 0x00BCA350) ---- */

static void ProductionPrepareFarms(void *data)
{
    WindowsSimulation *s = data;
    IndustryUpdateMonthSchedule(s->g.farmSchedule,
        (const int32_t (*)[4])(const void *)
            MissionSceneProgram(s->scene)->farmHarvestMonths,
        (uint32_t)*s->day.month, (uint32_t)*s->day.day);
}

static uint8_t ProductionFloodplainFarm(void *data, int32_t building)
{
    WindowsSimulation *s = data;
    return (uint8_t)BuildingIsFloodplainFarm(
        MissionSceneFarmQuery(s->scene), building);
}

static uint32_t ProductionResourceBlocked(void *data, int32_t building)
{
    WindowsSimulation *s = data;
    return BuildingResourceIsPermitted(s->saved->view.buildings, building,
        s->labor.resourceFlags);
}

static uint8_t ProductionPaused(void *data, int32_t building)
{
    return FarmGrow(&((WindowsSimulation *)data)->farmGrowth, building);
}

static int32_t ProductionGodGroup(void *data, int32_t god)
{
    return BuildingGroupIndex(((WindowsSimulation *)data)->saved->view.buildings,
        god);
}

static uint8_t ProductionTempleUpgrade(void *data, int32_t god, int32_t level)
{
    return (uint8_t)TempleUpgradePresent(
        ((WindowsSimulation *)data)->saved->view.buildings, god, (uint32_t)level);
}

static uint8_t ProductionIsFarm(void *data, int32_t building)
{
    return (uint8_t)BuildingIsFarm(
        ((WindowsSimulation *)data)->saved->view.buildings, building);
}

/* ---- money values 0x004684E0 / 0x0045A140 ---- */

/* Native 0x005DA498 (mansions by savings) and 0x005DA4F0 (palaces by treasury). */
static const FinanceMoneyShareRow mansionShares[FinanceShareRows] = {
    {1, {0x4d, 0, 0, 0, 0}, 1}, {1, {0x4e, 0, 0, 0, 0}, 2}, {1, {0x4f, 0, 0, 0, 0}, 3}};
static const FinanceMoneyShareRow palaceShares[FinanceShareRows] = {
    {2, {0x56, 0x57, 0, 0, 0}, 2}, {1, {0xb8, 0, 0, 0, 0}, 3},
    {5, {0xbb, 0xbc, 0xbd, 0x54, 0x55}, 50}};

/* Native 0x005DA330. The last row's year-10 entry is index 50. */
static const int32_t debtPenalties[51] = {
    684, -2, -5, -7, -10, -15, -20, -27, -35, -47, -50,
    -3, -7, -12, -20, -30, -35, -40, -45, -50, -50,
    -5, -10, -20, -35, -50, -50, -50, -50, -50, -50,
    -10, -25, -40, -50, -50, -50, -50, -50, -50, -50,
    -15, -35, -50, -50, -50, -50, -50, -50, -50, -50
};

/* Low-byte native values at 0x005D199C; sentiment uses five difficulty rows. */
static const int32_t sentimentBaseMood[5] = {0x50,0x46,0x3c,0x37,0x32};

/* Native tables at 0x005DA544 and 0x005DA554, read from the pinned EXE
   (REA evidence ev_5fa9e52b / ev_749d6988). */
static const int32_t festivalPercent[4] = {15,20,30,35};
static const int32_t festivalTypes[4][12] = {
    {51,53}, {24,25,26,27,28,29},
    {60,61,62,63,64,65,66,67,68,69,70,71},
    {31,30,33,32,36,34,33}
};

_Static_assert(sizeof(GodEffectBuilding)==sizeof(BuildingTypeRecord),
    "festival building view stride");
_Static_assert(sizeof(GodEffectWalker)==WalkerRecordSize,
    "festival walker view stride");

/* Match the live active-count rows consumed by 0x00461950 for its four
   native celebrant type lists. Other count rows are not observed by the
   festival call and are deliberately left zero. */
static void FestivalActiveCounts(const BuildingTypeRecord *buildings,
    int32_t highest,int32_t counts[237])
{
    memset(counts,0,237u*sizeof(*counts));
    for(int32_t id=1;id<=highest;id++){
        const BuildingTypeRecord *b=&buildings[id];
        int32_t kind=b->buildingType;
        if(b->state!=BuildingStateInUse&&b->state!=BuildingStateCreated)continue;
        if(b->houseSize){if(b->housePopulation&&kind<BuildingTypeCount)++counts[kind];continue;}
        if((kind>=0x41&&kind<=TempleComplexBast)||(kind>=0x9c&&kind<=TempleComplexGod9)){
            if(BuildingFollowLink(buildings,id)==id&&b->numWorkers>0&&kind<BuildingTypeCount)
                ++counts[kind];
        }else if(kind==Bandstand){
            if(BuildingFollowLink(buildings,id)==id&&b->numWorkers>0){
                ++counts[0x1f];++counts[0x1e];
            }
        }else if(kind==Booth){
            if(BuildingFollowLink(buildings,id)==id&&b->numWorkers>0)
                ++counts[0x1f];
        }else if(kind==Pavilion){
            if(b->numWorkers>0){++counts[0x1f];++counts[0x1e];++counts[0x21];}
        }else if(kind==SenetHouse){
            if(b->numWorkers>0)++counts[0x20];
        }else if(kind<237&&b->numWorkers>0){
            ++counts[kind];
        }
    }
}

static uint32_t MoneyValue(void *data, int32_t building)
{
    WindowsSimulation *s = data;
    return (uint32_t)CityFinanceBuildingMoneyValue(s->saved->view.buildings,
        building, s->saved->view.players[*s->tick.currentPlayer].personalSavings,
        s->saved->view.players[*s->tick.currentPlayer].treasury,
        mansionShares, palaceShares,
        (const int32_t *)(const void *)MissionSceneCounts(s->scene)->total);
}

/* ---- house culture 0x00454E20/0x00454FA0 and entertainment 0x004550E0 ---- */

static void BuildingDesirabilityStep(WindowsSimulation *s)
{
    const BuildingDesirabilityContext desirability = {
        (uint8_t *)(void *)s->saved->view.buildings,
        s->lifecycle.highestBuildingId, s->desirabilityRings.desirability,
        s->elevation,
        MissionSceneSurface(s->scene)->footprints
    };
    BuildingsUpdateDesirability(&desirability);
}

static void EntertainmentStep(WindowsSimulation *s)
{
    const EntertainmentCultureContext culture = {
        (const uint8_t *)(const void *)s->saved->view.buildings,
        (uint8_t *)(void *)s->saved->view.players, s->tick.currentPlayer
    };
    EntertainmentCalculateCulture(&culture);
}

/* ---- house merge / evolve helpers (0x0046B840 family, 0x005DA3D4) ---- */

/* Native 0x005DA2C4 expansion deltas (x, y), 0x005DA2E4 neighbour offsets and
   0x005DA2F4 square tile offsets for 2x2/3x3/4x4 houses. */
static const int32_t expansionDeltas[8] = {0, 0, -1, -1, -1, 0, 0, -1};
static const int32_t expansionDirections[4] = {0, -229, -1, -228};
static const int32_t expansionTiles[16] = {
    0, 1, 228, 229, 2, 230, 458, 457, 456, 3, 231, 459, 687, 686, 685, 684};

static WindowsSimulation *Sim(void *data) { return data; }

static void DebugOutput(void *data, const char *message)
{
    (void)data;
    OutputDebugStringA(message); /* native call [0x0056F0F8] */
}

static int32_t MergeCollect(void *data, int32_t house, int32_t tiles)
{
    WindowsSimulation *s = Sim(data);
    return BuildingHouseCollectExpansionStock(
        (HouseExpansionRecord *)(void *)s->saved->view.buildings, s->saved->view.terrain,
        s->saved->view.buildingIds, expansionTiles, MissionSceneGeometry(s->scene)->gridStart,
        s->g.expansionX, s->g.expansionY, house, tiles, s->g.stockTotals);
}
static void MergeClear(void *data, int32_t house, int32_t x, int32_t y)
{ MapClearBuildingTiles(&Sim(data)->tiles, house, x, y); }
static void MergePlace(void *data, int32_t house, int32_t x, int32_t y, int32_t w, int32_t h,
    int32_t image, int32_t flags)
{
    MapPlaceSurfaceSquare(MissionSceneSurface(Sim(data)->scene),
        (uint16_t)house, x, y, w, h, (uint32_t)image, (uint32_t)flags);
}
static int32_t MergeAllocate(void *data, uint32_t player, int32_t type, int32_t x, int32_t y,
    int32_t a, int32_t b)
{ return BuildingAllocate(&Sim(data)->allocation, player, (uint32_t)type, x, y, a, b); }
static void RefreshGardens(void *data)
{ MapRefreshGardens(MissionSceneSurface(Sim(data)->scene)); }
static void MergeCitizenRect(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t flag)
{
    MapRoutingUpdateCitizenRect(MissionSceneRouting(Sim(data)->scene),
        x0, y0, x1, y1, (uint8_t)flag);
}
static void MergeNoncitizenRect(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    WindowsSimulation *s = Sim(data);
    MapRoutingUpdateLandNoncitizenRect(
        MissionSceneRouting(s->scene), x0, y0, x1, y1);
}

static int32_t EvolveMerge(void *data, int32_t house)
{ return HouseTryMerge(&Sim(data)->merge, house); }
static int32_t EvolveRefresh(void *data)
{ return HouseRefreshSelectedImage(&Sim(data)->imageRefresh); }
static int32_t EvolveDesirability(void *data, int32_t house)
{
    WindowsSimulation *s = Sim(data);
    return HouseCheckDesirability(s->saved->view.buildings, s->host->houseModels, house);
}
static uint32_t EvolveRequirements(void *data, int32_t house, uint32_t next)
{ return HouseCheckRequirements(&Sim(data)->economy, house, next); }
static void EvolveChange(void *data, int32_t house, int32_t type)
{
    HouseChangeTypeImage(MissionSceneSurface(Sim(data)->scene),
        &houseImageInitialData, house, (int16_t)type);
}
static uint32_t EvolveCanExpand(void *data, int32_t house, int32_t tiles)
{
    WindowsSimulation *s = Sim(data);
    return BuildingHouseCanExpand(
        (HouseExpansionRecord *)(void *)s->saved->view.buildings, s->saved->view.terrain,
        s->saved->view.buildingIds, expansionDirections, expansionTiles, expansionDeltas,
        house, tiles, &s->g.expansionX, &s->g.expansionY);
}
static void EvolveSplitNeighbours(void *data, int32_t house, int32_t tiles)
{ HouseSplitNeighbours(&Sim(data)->merge, house, tiles); }
static void EvolveExpand2x2(void *data, int32_t house, int32_t people)
{ HouseExpandTo2x2(&Sim(data)->merge, house, (int16_t)people); }
static void EvolveExpand3x3(void *data, int32_t house, int32_t people)
{ HouseExpandTo3x3(&Sim(data)->merge, house, (int16_t)people); }
static void EvolveExpand4x4(void *data, int32_t house, int32_t people)
{ HouseExpandTo4x4(&Sim(data)->merge, house, (int16_t)people); }
static void EvolveSplit2x2(void *data, int32_t house)
{ HouseSplit2x2(&Sim(data)->merge, house); }
static void EvolveShrink3x3(void *data, int32_t house)
{ HouseShrink3x3(&Sim(data)->merge, house); }
static void EvolveShrink4x4(void *data, int32_t house)
{ HouseShrink4x4(&Sim(data)->merge, house); }

/* ---- lifecycle 0x004525F0 / fire 0x00468B70 / ruins 0x00469730 ---- */

/* 0x0047C480 and 0x00477A40 under a removed monument. */
static void MonumentRemoveTile(void *data, int32_t building, int32_t x, int32_t y)
{ MapClearBuildingTiles(&Sim(data)->tiles, building, x, y); }
static void MonumentSetTerrain(void *data, int32_t x, int32_t y, uint32_t terrain)
{ EditorTerrainSetRockKind(&Sim(data)->monumentTerrain, x, y, terrain); }

/* The monument branches of the lifecycle 0x004525F0 over the scene's objects. */
static void BindMonumentTiles(WindowsSimulation *s)
{
    const SavedSceneViews *const v = &s->saved->view;
    const SavedGameGeometry *const geometry = MissionSceneGeometry(s->scene);
    const MapSurfaceContext *const surface = MissionSceneSurface(s->scene);
    SceneMonumentImages *const m = MissionSceneMonumentImages(s->scene);
    WindowsEditorCellsContext *const editor = WindowsEditorCells();
    const RoyalTombPartDesc *tombs[4];
    int32_t lastPart[4];

    for (int32_t k = 0; k < 4; ++k) {
        const MonumentPlacementObject *const object = &m->tombPlacement[k];
        tombs[k] = (const RoyalTombPartDesc *)(const void *)object->parts;
        lastPart[k] = (int32_t)*object->specialPart; /* object +0x50 */
    }
    s->monumentTerrain = (EditorTerrainKindState){.terrain = v->terrain,
        .gridOrigin = (const uint32_t *)(const void *)&geometry->gridStart,
        .currentGridOffset = surface->currentTile, .sameKind = &editor->paintBlocked,
        .changedKind = &editor->paintChanged};
    s->monumentTiles = (MonumentTileContext){
        .buildings = (const MonumentStageBuilding *)(const void *)v->buildings,
        .mapGridStart = &geometry->gridStart,
        .tileRows = (int32_t *)(void *)&s->g.tileRows,
        .tileColumns = (int32_t *)(void *)&s->g.tileColumns,
        .buildingIds = v->buildingIds, .terrain = v->terrain, .bitfields = v->properties,
        .canals = v->canalWater, .buildingDamage = v->buildingDamageGrid,
        .edge = v->edges, .sprite = (int16_t *)(void *)v->heatGrid,
        .smallTombDescs = tombs[0], .mediumTombDescs = tombs[1],
        .largeTombDescs = tombs[2], .grandTombDescs = tombs[3],
        .smallLastPart = lastPart[0], .mediumLastPart = lastPart[1],
        .largeLastPart = lastPart[2], .grandLastPart = lastPart[3],
        .removeTile = MonumentRemoveTile, .setTerrain = MonumentSetTerrain,
        .userData = s};
#define PART_SIZES(table) (const MonumentPartDesc *)(const void *)(table)
    s->monumentParts = (LifecycleMonumentParts){
        .library = PART_SIZES(&m->libraryObject.parts[0].preservedWord2),
        .abuSimbel = PART_SIZES(&m->abuSimbelObject.parts[0].preservedWord2),
        .caesareum = PART_SIZES(&m->caesareumObject.parts[0].preservedWord2),
        .lighthouse = PART_SIZES(&lighthouseParts[0].size)};
#undef PART_SIZES
    s->lifecycle.monumentTiles = &s->monumentTiles;
    s->lifecycle.monumentParts = &s->monumentParts;
}

/* ---- tutorial completion 0x00417AE0 ---- */

/* The completion redraws the live sidebar; it exists once the city UI opened. */
static int TutorialReady(WindowsSimulation *s)
{
    const SidebarBackgroundState *state;
    const SidebarBackgroundOperations *operations;
    if (!s->messagesBound || !WindowsCityUiSidebar(s->host, &state, &operations))
        return 0;
    s->tutorial.sidebar = state;
    s->tutorial.sidebarOperations = operations;
    return 1;
}

/* ---- criminals 0x00469B90 ---- */

static void NamesLoad(WindowsSimulation *s);
static void NamesStore(WindowsSimulation *s);

static void CriminalSelectText(void *data, int32_t group, int32_t entry)
{
    TextSelect(&((WindowsSimulation *)data)->host->textSelection, group, entry);
}

/* 0x00D3B4E4/0x00D3B4E0 is one native result pair: the scene's area cells, which the
   road access map writes too. The host scratch pair stands in only without a surface. */
static int32_t *ResultCellX(WindowsSimulation *s)
{
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    return surface != NULL && surface->areaX != NULL ? surface->areaX : &s->g.rangedTargetX;
}

static int32_t *ResultCellY(WindowsSimulation *s)
{
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    return surface != NULL && surface->areaY != NULL ? surface->areaY : &s->g.rangedTargetY;
}

static int32_t CriminalRoadWithin(void *data, int32_t x, int32_t y, int32_t size,
    int32_t distance)
{
    return (int32_t)MapRoadExistsWithinDistance(
        MissionSceneAccessMap(((WindowsSimulation *)data)->scene),
        x, y, (uint32_t)size, distance);
}

static int32_t CreateWalker(void *data, uint8_t owner, int32_t type, int32_t x, int32_t y,
    int8_t direction)
{
    WindowsSimulation *s = data;
    int32_t id;
    NamesLoad(s);
    id = WalkerCreate(&s->walkerCreate, owner, type, x, y, direction);
    NamesStore(s);
    return id;
}

/* Gather the separately saved walker name counters before a step that may
   create walkers, and scatter them back afterwards. */
static void NamesLoad(WindowsSimulation *s)
{
    for (int32_t i = 0; i < WalkerNameCounterCount; ++i)
        s->nameCounters.bySlot[i] = *s->nameSlots[i];
}

static void NamesStore(WindowsSimulation *s)
{
    for (int32_t i = 0; i < WalkerNameCounterCount; ++i)
        *s->nameSlots[i] = s->nameCounters.bySlot[i];
}

static int32_t HighestBuilding(WindowsSimulation *s)
{
    const int32_t *highest = Native(s, SceneNativeHighestBuilding, 4);
    return highest != NULL ? *highest : 0;
}

/* ---- day tick (0x00452370) ---- */

static int InitStep(WindowsSimulation *s, int32_t step)
{
    return MissionSceneRunInitStep(s->scene, step) != 0;
}

static void FinanceLoad(const WindowsSimulation *s, FinanceLedger *f)
{
    const ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    memset(f,0,sizeof *f);
    f->treasury=city->treasury; f->workerCount=(uint32_t)city->laborEmployed;
    f->wageRate=city->wageRate; f->wagesCurrentYear=city->wagesCurrentYear;
    f->wagesPreviousYear=city->wagesPreviousYear; f->wageUnitsCurrentYear=(uint32_t)city->wageUnitsCurrentYear;
    f->wageUnitsPreviousYear=(uint32_t)city->wageUnitsPreviousYear; f->tradeIncomeCurrentYear=city->tradeIncomeCurrentYear;
    f->tradeIncomePreviousYear=city->tradeIncomePreviousYear; f->tradeExpenseCurrentYear=city->tradeExpenseCurrentYear;
    f->tradeExpensePreviousYear=city->tradeExpensePreviousYear; f->constructionCurrentYear=city->constructionCurrentYear;
    f->constructionPreviousYear=city->constructionPreviousYear; f->interestCurrentYear=city->interestCurrentYear;
    f->interestPreviousYear=city->interestPreviousYear; f->salaryValue=(uint32_t)city->salary;
    f->salaryEnabled=(uint32_t)city->salaryEnabled; f->salaryCurrentYear=city->salaryCurrentYear;
    f->salaryPreviousYear=city->salaryPreviousYear; f->salaryTotal=(uint32_t)city->personalSavings;
    f->sundriesCurrentYear=city->sundriesCurrentYear; f->sundriesPreviousYear=city->sundriesPreviousYear;
    f->festivalCostCurrentYear=city->festivalCostCurrentYear;
    f->festivalCostPreviousYear=city->festivalCostPreviousYear;
    f->festivalEventsCurrentYear=(uint32_t)city->festivalEventsCurrentYear;
    f->requestsFestivalsCurrentYear=(uint32_t)city->specialExpensesCurrentYear;
    f->requestsFestivalsPreviousYear=(uint32_t)city->specialExpensesPreviousYear;
}

static void FinanceStore(WindowsSimulation *s, const FinanceLedger *f)
{
    ScenarioPlayerRuntime *player=&s->saved->view.players[*s->tick.currentPlayer];
    player->treasury=f->treasury; player->wagesCurrentYear=f->wagesCurrentYear;
    player->wagesPreviousYear=f->wagesPreviousYear; player->wageUnitsCurrentYear=(uint32_t)(f->wageUnitsCurrentYear);
    player->wageUnitsPreviousYear=(int32_t)(f->wageUnitsPreviousYear); player->tradeIncomeCurrentYear=f->tradeIncomeCurrentYear;
    player->tradeIncomePreviousYear=f->tradeIncomePreviousYear; player->tradeExpenseCurrentYear=f->tradeExpenseCurrentYear;
    player->tradeExpensePreviousYear=f->tradeExpensePreviousYear; player->constructionCurrentYear=f->constructionCurrentYear;
    player->constructionPreviousYear=f->constructionPreviousYear; player->interestCurrentYear=f->interestCurrentYear;
    player->interestPreviousYear=f->interestPreviousYear; player->salaryCurrentYear=f->salaryCurrentYear;
    player->salaryPreviousYear=f->salaryPreviousYear; player->personalSavings=(int32_t)(f->salaryTotal);
    player->sundriesCurrentYear=f->sundriesCurrentYear; player->sundriesPreviousYear=f->sundriesPreviousYear;
    player->festivalCostCurrentYear=f->festivalCostCurrentYear;
    player->festivalCostPreviousYear=f->festivalCostPreviousYear;
    player->festivalEventsCurrentYear=(uint32_t)(f->festivalEventsCurrentYear);
    player->specialExpensesCurrentYear=(uint32_t)(f->requestsFestivalsCurrentYear);
    player->specialExpensesPreviousYear=(uint32_t)(f->requestsFestivalsPreviousYear);
}

static void FinanceStep(WindowsSimulation *s, DayTickStep step)
{
    FinanceLedger f;
    const ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    FinanceLoad(s,&f);
    switch(step) {
    case DayStepWages: FinancePayMonthlyWages(&f); break;
    case DayStepInterest:
        FinancePayMonthlyInterest(&f,s->saved->view.buildings,
            (uint16_t)city->templeComplexEnabled,(int32_t)(uint32_t)city->templeComplexBuildingId,*s->interestRate);
        break;
    case DayStepSalary: FinancePayMonthlySalary(&f); break;
    case DayStepRollWages: FinanceRolloverWages(&f); break;
    case DayStepRollTrade: FinanceRolloverTrade(&f); break;
    case DayStepRollConstruction: FinanceRolloverConstruction(&f); break;
    case DayStepRollInterest: FinanceRolloverInterest(&f); break;
    case DayStepRollSalary: FinanceRolloverSalary(&f); break;
    case DayStepRollSundries: FinanceRolloverSundries(&f); break;
    case DayStepRollRequests: FinanceRolloverRequestsFestivals(&f); break;
    default: return;
    }
    FinanceStore(s,&f);
}

static void TradeStatsStep(WindowsSimulation *s)
{
    ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    YearlyTradeStats stats={
        (uint32_t)city->importsCurrentYear,(uint32_t)city->importsPreviousYear,(uint32_t)city->importsAccumulator,
        (uint32_t)city->exportsCurrentYear,(uint32_t)city->exportsPreviousYear,(uint32_t)city->exportsAccumulator};
    EmpireUpdateYearlyTradeStats(&stats,*s->yearlyImportsTotal,*s->yearlyExportsTotal);
    city->importsCurrentYear=(uint32_t)(stats.importsCurrent); city->importsPreviousYear=(uint32_t)(stats.importsPrevious);
    city->importsAccumulator=(uint32_t)(stats.importsAccumulator); city->exportsCurrentYear=(uint32_t)(stats.exportsCurrent);
    city->exportsPreviousYear=(uint32_t)(stats.exportsPrevious); city->exportsAccumulator=(uint32_t)(stats.exportsAccumulator);
}

static void YearlyTradeStep(WindowsSimulation *s)
{
    EmpireCityResetYearlyTradeAmounts(
        (const EmpireCityRecord *)(const void *)s->saved->destinations[50],
        (EmpireTradeAmounts *)(void *)s->saved->destinations[114]);
}

static void TributeStep(WindowsSimulation *s)
{
    ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    FinanceTributeState state={
        .treasury=(int32_t)(uint32_t)city->treasury,
        .population=(uint32_t)city->population,
        .carriedIncomePrevious=city->carriedIncomePreviousYear,
        .carriedIncomeCurrent=city->carriedIncomeCurrentYear,
        .secondaryIncomePrevious=city->goldIncomePreviousYear,
        .secondaryIncomeCurrent=city->goldIncomeCurrentYear,
        .incomeComponents={city->taxesPreviousYear,city->tradeIncomePreviousYear},
        .expenseComponents={city->salaryPreviousYear,city->interestPreviousYear,
            city->constructionPreviousYear,city->wagesPreviousYear,city->tradeExpensePreviousYear},
        .scenarioRank=(uint32_t)city->initialRank,
        .tributeDue=city->tributeDue,
        .tributeUnpaid=(uint32_t)city->tributeUnpaid,
        .tributeUnpaidYears=(uint32_t)city->tributeUnpaidYears,
        .provisionalTribute=city->provisionalTribute,
        .netCurrentYear=(uint32_t)city->netCurrentYear};
    FinancePayTribute(&state);
    city->treasury=(int32_t)(uint32_t)state.closingTreasury;
    city->carriedIncomePreviousYear=(uint32_t)state.carriedIncomePrevious;
    city->carriedIncomeCurrentYear=(uint32_t)state.carriedIncomeCurrent;
    city->goldIncomePreviousYear=(uint32_t)state.secondaryIncomePrevious;
    city->goldIncomeCurrentYear=(uint32_t)state.secondaryIncomeCurrent;
    city->provisionalTribute=(uint32_t)state.provisionalTribute;
    city->tributeDue=(uint32_t)state.tributeDue;
    city->tributeUnpaid=(int32_t)state.tributeUnpaid;
    city->tributeUnpaidYears=(int32_t)state.tributeUnpaidYears;
    city->incomePreviousYear=(uint32_t)state.closingIncome;
    city->expensesPreviousYear=(uint32_t)state.closingExpense;
}

static FoodRateContext FoodRateForPlayer(WindowsSimulation *s,
    uint32_t player)
{
    ScenarioPlayerRuntime *requested=&s->saved->view.players[player];
    ScenarioPlayerRuntime *selected=&s->saved->view.players[*s->tick.currentPlayer];
    s->foodRequestedCity=(TempleWageBonusContext){s->saved->view.buildings,
        (const uint16_t *)(const void *)&requested->templeComplexEnabled,
        &requested->templeComplexBuildingId};
    s->foodSelectedCity=(TempleWageBonusContext){s->saved->view.buildings,
        (const uint16_t *)(const void *)&selected->templeComplexEnabled,
        &selected->templeComplexBuildingId};
    return (FoodRateContext){&s->foodRequestedCity,&s->foodSelectedCity};
}

static PlayerCensusLive SentimentCensus(WindowsSimulation *s)
{
    return (PlayerCensusLive){
        .players=s->saved->view.players,
        .currentPlayer=(const int32_t *)(const void *)s->tick.currentPlayer,
        .peopleAtAge={
            s->saved->view.players[0].peopleAtAge,
            s->saved->view.players[1].peopleAtAge},
        .randomPool=s->host->gameRandomGenerator.pool,
        .randomPoolIndex=s->host->gameRandomGenerator.poolIndex,
        .buildings=s->saved->view.buildings};
}

static int32_t SentimentWageBonus(void *data)
{
    WindowsSimulation *s=data;
    (void)FoodRateForPlayer(s,*s->tick.currentPlayer);
    return CityTempleComplexWageBonus(&s->foodRequestedCity);
}

static int32_t SentimentHousePopulation(void *data,int32_t player)
{
    WindowsSimulation *s=data;
    return HousePopulationCalculateTypes(s->saved->view.buildings,
        HighestBuilding(s),(HousePopulationPlayerMetrics *)(void *)
            &s->saved->view.players[player]);
}

static void SentimentRemoveCensus(void *data,int32_t player,int32_t people)
{
    PlayerCensusLive c=SentimentCensus(data);
    PopulationRemoveFromCensus(c.peopleAtAge[player],people,
        c.randomPool,*c.randomPoolIndex);
}

static int32_t SentimentHousingMood(void *data)
{
    PlayerCensusLive c=SentimentCensus(data);
    return PopulationRatioPenalty(&c);
}

static void SentimentPostWarning(void *data,int32_t message,int32_t a,int32_t b)
{
    WindowsSimulation *s=data;
    (void)a;(void)b;
    CityWarningPost(&s->messages.warnings,message);
}

static int FestivalMonthStep(WindowsSimulation *s)
{
    int32_t counters[18],*counterSlots[18],activeCounts[237];
    RoadAccessContext *road=s->lifecycle.roadAccess;
    if(!s->messagesBound||!s->namesOk||s->tick.currentPlayer==NULL||
       s->lifecycle.highestBuildingId==NULL||road==NULL||road->ringOffsets==NULL||
       road->ringXy==NULL||road->players==NULL||road->terrain==NULL||
       road->buildingIds==NULL||s->walkerCreate.walkers==NULL||
       s->walkerCreate.ferryQueues==NULL||s->walkerCreate.groupChildren==NULL||
       s->walkerCreate.formations==NULL||s->walkerCreate.nameCounters==NULL||
       s->walkerCreate.random==NULL||s->walkerCreate.tileChain==NULL||
       s->walkerCreate.createdSequence==NULL||s->walkerCreate.highestWalkerId==NULL)
        return 0;
    for(int32_t i=0;i<18;i++){
        counterSlots[i]=SavedSceneNativeSymbolElement(s->saved,
            SceneNativeCelebrantCounters,(uint32_t)i,4,4);
        if(counterSlots[i]==NULL)return 0;
        counters[i]=*counterSlots[i];
    }
    FestivalActiveCounts(s->saved->view.buildings,*s->lifecycle.highestBuildingId,
        activeCounts);
    GodEffectContext c={
        .buildings=(GodEffectBuilding *)(void *)s->saved->view.buildings,
        .highestBuildingId=s->lifecycle.highestBuildingId,
        .walkers=(GodEffectWalker *)(void *)s->saved->view.walkers,
        .cities=(GodEffectCity *)(void *)s->saved->view.players,
        .currentPlayer=s->tick.currentPlayer,.walkerCreate=&s->walkerCreate,
        .roadAccess=road,.messages=&s->messages.publish,.event54Popup=&s->g.eventPopup,
        .activeBuildingCounts=activeCounts,.celebrantPercent=festivalPercent,
        .celebrantTypes=festivalTypes,.celebrantCounters=counters};
    NamesLoad(s);
    ReligionManagerFestivalMonthlyUpdate(&c);
    NamesStore(s);
    for(int32_t i=0;i<18;i++)*counterSlots[i]=counters[i];
    return 1;
}

static int32_t LocustPreviousFloodMonth(void *data)
{
    WindowsSimulation *s=data;
    return FloodPreviousMonth(*s->day.month);
}

static int LocustEventStep(WindowsSimulation *s)
{
    int32_t *countdown=Native(s,SceneNativeLocustCountdown,4);
    if(countdown==NULL||!s->namesOk||!s->host->sound.ready||
       s->day.month==NULL||s->day.mapWidth==NULL||s->lifecycle.highestBuildingId==NULL||
       s->tick.currentPlayer==NULL||s->host->gameRandomGenerator.values==NULL||
       s->host->gameRandomGenerator.pool==NULL||s->host->gameRandomGenerator.poolIndex==NULL||
       s->walkerCreate.walkers==NULL||s->walkerCreate.ferryQueues==NULL||
       s->walkerCreate.groupChildren==NULL||s->walkerCreate.formations==NULL||
       s->walkerCreate.nameCounters==NULL||s->walkerCreate.random==NULL||
       s->walkerCreate.tileChain==NULL||s->walkerCreate.createdSequence==NULL||
       s->walkerCreate.highestWalkerId==NULL)return 0;
    const LocustEventContext c={
        .countdown=countdown,.ambientFlag=&s->g.soundPlaying,
        .currentMonth=s->day.month,.mapWidth=s->day.mapWidth,
        .highestBuilding=s->lifecycle.highestBuildingId,
        .currentPlayer=(const int32_t *)(const void *)s->tick.currentPlayer,
        .buildings=s->saved->view.buildings,.walkers=s->saved->view.walkers,
        .random=s->host->gameRandomGenerator,.create=&s->walkerCreate,
        .tileChain=&s->tileChain,.sound=&s->host->sound.state,
        .soundOps=&s->host->sound.streamOperations,.userData=s,
        .previousFloodMonth=LocustPreviousFloodMonth};
    NamesLoad(s);
    LocustEventStartLive(&c);
    NamesStore(s);
    return 1;
}

static void HouseFoodRebuild(void *data, uint32_t player)
{
    WindowsSimulation *s=data;
    ScenarioPlayerRuntime *bank=&s->saved->view.players[player];
    FoodRateContext rate=FoodRateForPlayer(s,player);
    CityFoodContext city=s->foodPlayerOne;
    city.population=(const int32_t *)(const void *)&bank->population;
    city.stocks=(uint32_t *)(void *)bank->granaryFoodTotals;
    city.totalStored=(uint32_t *)(void *)&bank->foodStoredTotal;
    city.availableTypes=(uint32_t *)(void *)&bank->foodTypesAvailable;
    city.months=(uint32_t *)(void *)&bank->foodMonths;
    city.staffedGranaries=(uint32_t *)(void *)&bank->staffedGranaries;
    city.under100=(uint32_t *)(void *)&bank->housesFoodUnder100;
    city.under50=(uint32_t *)(void *)&bank->housesFoodUnder50;
    city.under50WithFood=(uint32_t *)(void *)&bank->housesFoodUnder50WithFood;
    city.monthlyNeed=(int32_t *)(void *)&bank->foodMonthlyNeed;
    city.rate=&rate;
    CityRebuildFood(&city);
}

static int32_t HouseFoodRate(void *data, uint32_t player)
{
    WindowsSimulation *s=data;
    FoodRateContext rate=FoodRateForPlayer(s,player);
    return CityFoodConsumptionRate(&rate);
}

static void YearlyTaxStep(WindowsSimulation *s)
{
    ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    FinanceTaxYear taxes={
        (int32_t)(uint32_t)city->taxesCollected[0],(int32_t)(uint32_t)city->taxesCollected[1],
        (int32_t)(uint32_t)city->taxesUncollected[0],(int32_t)(uint32_t)city->taxesUncollected[1],
        (int32_t)(uint32_t)city->taxesCurrentYear,(int32_t)(uint32_t)city->taxesPreviousYear};
    FinanceHandleYearChange(&taxes,s->saved->view.buildings,HighestBuilding(s));
    city->taxesCollected[0]=(uint32_t)((uint32_t)taxes.yearlyCollectedPlebs);
    city->taxesCollected[1]=(uint32_t)((uint32_t)taxes.yearlyCollectedNobles);
    city->taxesUncollected[0]=(uint32_t)((uint32_t)taxes.yearlyUncollectedPlebs);
    city->taxesUncollected[1]=(uint32_t)((uint32_t)taxes.yearlyUncollectedNobles);
    city->taxesCurrentYear=(uint32_t)((uint32_t)taxes.taxesThisYear);
    city->taxesPreviousYear=(uint32_t)((uint32_t)taxes.taxesLastYear);
}

static void ActiveCounterStep(WindowsSimulation *s)
{
    ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    int32_t active=(int32_t)(uint32_t)city->countdownActive;
    int32_t counter=(int32_t)(uint32_t)city->countdownValue;
    NativeActiveCounterDecrement004ea740(active,&counter);
    city->countdownValue=(int32_t)((uint32_t)counter);
}

static void PopulationHistoryStep(WindowsSimulation *s)
{
    ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    PopulationHistoryRecordMonth(
        (PopulationHistory *)(void *)&city->populationHistory,(int32_t)(uint32_t)city->population);
}

static const int32_t taxDifficultyScales[5]={50,50,50,50,50};

static CityTaxContext TaxesContext(WindowsSimulation *s)
{
    ScenarioPlayerRuntime *city=&s->saved->view.players[*s->tick.currentPlayer];
    return (CityTaxContext){
        .buildings=s->saved->view.buildings,.highestBuildingId=s->lifecycle.highestBuildingId,
        .metrics=(const HouseTaxMetric *)(const void *)((const uint8_t *)s->host->houseModels+
            offsetof(HouseModel,taxMultiplier)),.taxRate=(const int32_t *)(const void *)&city->taxRate,
        .difficulty=(const uint32_t *)(const void *)&s->host->settings.difficulty,
        .month=(const uint32_t *)(const void *)s->day.month,.difficultyScales=taxDifficultyScales,
        .populationCollected=(uint32_t *)(void *)city->taxPopulationCollected,
        .populationUncollected=(uint32_t *)(void *)city->taxPopulationUncollected,
        .weighted=(TaxWeightedBand *)(void *)city->taxWeighted,
        .tierPopulation=(uint32_t *)(void *)city->tierPopulation,
        .yearCollected=(uint32_t *)(void *)city->taxesCollected,
        .yearUncollected=(uint32_t *)(void *)city->taxesUncollected,
        .coverage=(uint32_t *)(void *)city->taxCoverage,.treasury=(uint32_t *)(void *)&city->treasury,
        .taxesThisYear=(uint32_t *)(void *)&city->taxesCurrentYear,.forecast=(uint32_t *)(void *)&city->taxForecast};
}

static void TaxesStep(WindowsSimulation *s)
{
    const CityTaxContext taxes=TaxesContext(s);
    (void)CityTaxesCollectMonth(&taxes);
}

/* ---- city ratings 0x0046E180 and health 0x004E81D0 ---- */

/* Native 0x005C9350, eleven 56-byte rows, read from the pinned EXE. */
static const CultureRatingRecord cultureRecords[CultureRatingRecordCount] = {
    {0, {5, 15, 25, 40, 55, 75, 100}, {0, 20, 40, 60, 80, 100}},
    {1, {10, 20, 30, 45, 60, 80, 100}, {0, 20, 40, 60, 80, 100}},
    {2, {15, 25, 35, 50, 65, 85, 100}, {0, 20, 40, 60, 80, 100}},
    {3, {50, 55, 65, 75, 85, 95, 100}, {0, 20, 40, 60, 80, 100}},
    {4, {70, 75, 80, 85, 90, 95, 100}, {0, 20, 40, 60, 80, 100}},
    {7, {0, 10, 25, 40, 60, 85, 100}, {0, 20, 40, 60, 80, 100}},
    {5, {40, 45, 50, 60, 75, 85, 100}, {0, 20, 40, 60, 80, 100}},
    {6, {60, 65, 70, 75, 80, 90, 100}, {0, 20, 40, 60, 80, 100}},
    {8, {15, 20, 25, 35, 50, 65, 100}, {0, 20, 40, 60, 80, 90}},
    {10, {20, 25, 30, 40, 55, 70, 100}, {0, 20, 40, 60, 80, 90}},
    {11, {35, 45, 55, 70, 85, 100, 100}, {0, 20, 40, 60, 80, 100}}};

/* Coverage rows 0..11 are 0x0078D5F0..0x0078D61C, the scene coverage struct. */
_Static_assert(offsetof(CityServiceCoverage, school) == 0x14 &&
    offsetof(CityServiceCoverage, religion) == 0x1c &&
    offsetof(CityServiceCoverage, health75) == 0x20 &&
    offsetof(CityServiceCoverage, health78) == 0x2c, "native coverage cells");

/* DWORD of the current player's record by its player-0 native address. */
static ScenarioPlayerRuntime *PlayerRecord(WindowsSimulation *s)
{
    return &s->saved->view.players[*s->tick.currentPlayer];
}

/* The consumers take DWORD cells; the field keeps its native position. */
#define PLAYER_FIELD(s, field) ((int32_t *)(void *)&PlayerRecord(s)->field)

/* Scenario metadata chunk 0x007848D8. */
static ScenarioMetadata *ScenarioRecord(const WindowsSimulation *s)
{
    return (ScenarioMetadata *)(void *)s->saved->view.metadata;
}

/* A field of the saved scenario chunk, absent with the chunk. */
#define SCENARIO_CELL(s, field) \
    (ScenarioRecord(s) != NULL ? (void *)&ScenarioRecord(s)->field : NULL)

static CultureRatingContext CultureContext(WindowsSimulation *s)
{
    return (CultureRatingContext){
        .records = cultureRecords, .coverage = MissionSceneVenueCoverage(s->scene),
        .lowestPoints = &s->g.cultureLowest, .lowestIndex = &s->g.cultureLowestIndex,
        .bonus = &s->g.cultureBonus,
        .cityRating = PLAYER_FIELD(s, cultureRating), .cityExplanation = PLAYER_FIELD(s, cultureExplanation)};
}

static void RatingsCulture(void *data)
{
    const CultureRatingContext c = CultureContext(data);
    CityRatingsUpdateCultureThunk(&c);
}

static void RatingsProsperityCap(void *data)
{
    WindowsSimulation *s = data;
    CityRatingsProsperityCap(s->saved->view.buildings, HighestBuilding(s),
        s->host->houseModels, PLAYER_FIELD(s, prosperityCap));
}

static int32_t RatingsWageBonus(void *data)
{
    return CityTempleComplexWageBonus(
        &((WindowsSimulation *)data)->foodSelectedCity);
}

static CompletedMonumentContext RatingsMonuments(WindowsSimulation *s)
{
    return (CompletedMonumentContext){
        .surface = MissionSceneSurface(s->scene),
        .pyramidAnchorOffsets = pyramidComplexTempleOffsets,
        .sphinxStage = (const int16_t *)(const void *)PLAYER_FIELD(s, sphinxStage)};
}

static uint8_t RatingsCompletedMonument(void *data)
{
    const CompletedMonumentContext c = RatingsMonuments(data);
    return CityHasCompletedMonument(&c);
}

static ProsperityExplanationContext ProsperityContext(WindowsSimulation *s,
    const CompletedMonumentContext *monuments)
{
    return (ProsperityExplanationContext){
        .income = {PLAYER_FIELD(s, goldIncomePreviousYear), PLAYER_FIELD(s, carriedIncomePreviousYear),
            PLAYER_FIELD(s, taxesPreviousYear), PLAYER_FIELD(s, tradeIncomePreviousYear)},
        .expense = {PLAYER_FIELD(s, constructionPreviousYear), PLAYER_FIELD(s, salaryPreviousYear),
            PLAYER_FIELD(s, interestPreviousYear), PLAYER_FIELD(s, wagesPreviousYear), PLAYER_FIELD(s, tradeExpensePreviousYear)},
        .valueEa44fc = PLAYER_FIELD(s, constructionCurrentYear), .valueEa41e4 = PLAYER_FIELD(s, prosperitySupplyLevel),
        .unfilled = PLAYER_FIELD(s, laborUnfilled), .unemployment = PLAYER_FIELD(s, unemploymentRate),
        .valueEa5e18 = PLAYER_FIELD(s, wageUnitsPreviousYear), .valueEa447c = PLAYER_FIELD(s, wageRateKingdom),
        .valueEa3f78 = PLAYER_FIELD(s, populationInPoorHousing), .valueEa3f7c = PLAYER_FIELD(s, populationInFineHousing),
        .population = PLAYER_FIELD(s, population), .valueEa5d58 = PLAYER_FIELD(s, tributeUnpaid),
        .valueEa5be8 = PLAYER_FIELD(s, venueShows[3][0]), .prosperity = PLAYER_FIELD(s, prosperityRating),
        .cap = PLAYER_FIELD(s, prosperityCap), .trend = PLAYER_FIELD(s, prosperityTrend),
        .explanation = PLAYER_FIELD(s, prosperityExplanation), .currentYear = s->day.year,
        .scenarioStartYear = Native(s, SceneNativeScenarioStartYear, 2),
        .temple = &s->foodSelectedCity, .monuments = monuments};
}

static void RatingsProsperityExplanation(void *data)
{
    WindowsSimulation *s = data;
    const CompletedMonumentContext monuments = RatingsMonuments(s);
    const ProsperityExplanationContext c = ProsperityContext(s, &monuments);
    /* A percentage fault stops before the stores, like the native IDIV fault. */
    (void)CityRatingsProsperityExplanation(&c);
}

static void RatingsKingdomClear(void *data)
{
    WindowsSimulation *s = data;
    CityRatingsKingdomClearYearly(PLAYER_FIELD(s, kingdomYearCounterA),
        PLAYER_FIELD(s, kingdomYearCounterB), PLAYER_FIELD(s, kingdomYearCounterG), PLAYER_FIELD(s, kingdomYearCounterC),
        PLAYER_FIELD(s, kingdomYearCounterD), PLAYER_FIELD(s, kingdomYearCounterE), PLAYER_FIELD(s, kingdomYearCounterF));
}

static KingdomExplanationContext KingdomContext(WindowsSimulation *s)
{
    return (KingdomExplanationContext){
        .salaryRank = PLAYER_FIELD(s, rankClamped), .playerRank = PLAYER_FIELD(s, initialRank),
        .salaryPenalty = PLAYER_FIELD(s, salaryPenalty), .tributeUnpaidYears = PLAYER_FIELD(s, tributeUnpaidYears),
        .ignoredRequestPenalty = PLAYER_FIELD(s, ignoredRequestPenalty), .tributeUnpaid = PLAYER_FIELD(s, tributeUnpaid),
        .milestonePenalty = PLAYER_FIELD(s, milestonePenalty), .kingdomChange = PLAYER_FIELD(s, kingdomChange),
        .kingdomExplanation = PLAYER_FIELD(s, kingdomExplanation),
        .peaceCondition8 = PLAYER_FIELD(s, enemyPresenceTicks),
        .peaceCondition7 = PLAYER_FIELD(s, kingdomSoldiersPresent),
        .peaceCondition6 = PLAYER_FIELD(s, rioters), .peaceRating = PLAYER_FIELD(s, peaceRating),
        .peaceExplanation = PLAYER_FIELD(s, peaceExplanation)};
}

static void RatingsKingdomExplanation(void *data)
{
    const KingdomExplanationContext c = KingdomContext(data);
    CityRatingsKingdomExplanation(&c);
}

static const int16_t *MonumentGoalIds(const WindowsSimulation *s)
{
    return SCENARIO_CELL(s, goalDefinitionIds);
}

/* The native FSQRT at 0x004F7D02. */
static long double MonumentSqrt(long double value) { return sqrtl(value); }

/* 0x004F78A0: the goal ids 0x00784DE0, the resource goals 0x00784DE8 and
   deliveries 0x00784E78 of the metadata chunk, the player goal slots
   0x00EA5FA0 and population 0x00EA5BAA (players 0x00EA1870, stride 0x49D8),
   the goal definitions 0x005D19C8 and the scene's progress owners. */
static double RatingsMonumentValue(void *data, int32_t maximum)
{
    WindowsSimulation *const s = data;
    MonumentGoalScoreLiveState c = {
        .goalTextIds = MonumentGoalIds(s),
        .resourceGoals = Native(s, SceneNativeMonumentRequired, 36u * 4u),
        .resourceDelivered = Native(s, SceneNativeMonumentDelivered, 36u * 4u),
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .slots = (const PlayerGoalSlotsLive *)(const void *)s->saved->view.players->monumentDefinitionIds,
        .population = (const PlayerGoalPopulationLive *)(const void *)&s->saved->view.players->sphinxStage,
        .definitions = (const GoalDefinitionLive *)(const void *)monumentDefinitions,
        .sqrtExtended = MonumentSqrt};
    MissionSceneMonumentGoalOwners(s->scene, &c);
    return (double)MonumentGoalScoreLive(&c, (uint8_t)maximum);
}

static int RatingsStep(WindowsSimulation *s, int32_t yearly)
{
    if (Native(s, SceneNativeScenarioStartYear, 2) == NULL) return 0;
    CityRatingContext c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer,
        .currentMonth = (const int32_t *)(const void *)s->day.month,
        .currentYear = (const int32_t *)(const void *)s->day.year,
        .startYear = Native(s, SceneNativeScenarioStartYear, 2),
        .kingdomFixed = SCENARIO_CELL(s, kingdomFixed),
        .robberWarning = &s->host->settings.missionId,
        .kingdomPenalty = &s->host->settings.isCustomScenario,
        .milestoneYears = SCENARIO_CELL(s, ratingMilestoneYears), .goals = SCENARIO_CELL(s, ratingGoals),
        .goalEnabled = SCENARIO_CELL(s, ratingGoalEnabled),
        .populationEnabled = SCENARIO_CELL(s, populationGoalEnabled),
        .populationGoal = SCENARIO_CELL(s, populationGoal), .user = s,
        .updateCulture = RatingsCulture, .updateProsperityCap = RatingsProsperityCap,
        .templeWageBonus = RatingsWageBonus,
        .hasCompletedMonument = RatingsCompletedMonument,
        .prosperityExplanation = RatingsProsperityExplanation,
        .kingdomClearYearly = RatingsKingdomClear,
        .kingdomExplanation = RatingsKingdomExplanation,
        .monumentRatingValue = RatingsMonumentValue};
    CityRatingsUpdate(&c, yearly);
    return 1;
}

/* ---- scenario events 0x0044BA90 and invasions 0x004464F0 ---- */

/* The event processor 0x0044C660 over the live city, below. */
static int EventsBind(WindowsSimulation *s, EventActionContext *c);
static int WalkerGenerationStep(WindowsSimulation *s);

static int EventsStep(WindowsSimulation *s)
{
    uint8_t *manager = Native(s, SceneNativeEventManager, 0x48b6);
    const int16_t *entryX = SCENARIO_CELL(s, earthquakeX), *entryY = SCENARIO_CELL(s, earthquakeY);
    EventActionContext actions;
    int32_t count;
    if (manager == NULL || entryX == NULL || entryY == NULL) return 0;
    memcpy(&count, manager, sizeof count);
    if (count != 0 && !EventsBind(s, &actions)) return 0;
    EventRecurrenceContext recurrence = {
        .eventCount = (const int32_t *)(const void *)manager,
        .events = (ScenarioEvent *)(void *)(manager + 4),
        .currentYear = (const int32_t *)(const void *)s->day.year,
        .startYear = Native(s, SceneNativeScenarioStartYear, 2),
        .random = &s->host->gameRandomGenerator, /* 0x00448A90 inputs */
        .civicEntryX = *entryX, .civicEntryY = *entryY};
    EventMonthTickContext c = {.manager = manager,
        .actions = count != 0 ? &actions : NULL, .recurrence = &recurrence,
        .invasionSearchFlag = &s->g.invasionSearchFlag,
        .currentEventIndex = &s->g.currentEventIndex};
    EventsMonthTick(&c);
    return 1;
}

/* 0x00451540, 0x0044C490 and 0x0044EF90 over the live city, below. */
static void InvasionEvent(void *data, ScenarioEvent *e);
static void InvasionFollowup(void *data, ScenarioEvent *e, int32_t linked,
    int16_t phrase);
static void InvasionCalledOff(void *data, ScenarioEvent *e);

static int InvasionsStep(WindowsSimulation *s)
{
    uint8_t *manager = Native(s, SceneNativeEventManager, 4);
    if (manager == NULL || !s->messagesBound) return 0;
    EventScanContext c = {.events = (ScenarioEvent *)(void *)(manager + 4),
        .eventCount = (const int32_t *)(const void *)manager, .manager = manager,
        .editorActive = &s->host->editorFlag605a3c,
        .invasionSearchFlag = &s->g.invasionSearchFlag,
        .currentEventIndex = &s->g.currentEventIndex, .userData = s,
        .processInvasion = InvasionEvent};
    EventsProcessInvasions(&c);
    return 1;
}

#include "events/EventQueries.h"
#include "ui/MessageTokens.h"

/* ---- invasion running 0x00446610 (military advisor) ---- */

static const void *AdvisorNextInvasion(void *data, const void *previous)
{
    WindowsSimulation *s = data;
    uint8_t *manager = Native(s, SceneNativeEventManager, 4);
    int32_t count;
    memcpy(&count, manager, sizeof count);
    return ScenarioInvasionNext((ScenarioEvent *)(void *)(manager + 4), count,
        previous, false, &s->g.invasionSearchFlag, &s->g.currentEventIndex);
}

ScenarioEvent *WindowsSimulationNextInvasion(WindowsSimulation *s,
    const ScenarioEvent *previous)
{
    return s != NULL ? (ScenarioEvent *)(uintptr_t)AdvisorNextInvasion(s, previous) : NULL;
}

static bool AdvisorEventRunning(void *data, const void *event)
{
    WindowsSimulation *s = data;
    const EventCalendarView calendar = {
        .scenarioStartYear = Native(s, SceneNativeScenarioStartYear, 2),
        .currentYear = s->day.year, .currentMonth = s->day.month};
    return EventIsRunning(event, &calendar) != 0;
}

/* 0x00446610 over the native 0x0044BB90 walk (search flag 78A634, index
   5D9A40) and 0x0044D700. Returns -1 while the owners are unbound. */
int32_t WindowsSimulationInvasionRunning(WindowsSimulation *s)
{
    if (s == NULL || Native(s, SceneNativeEventManager, 4) == NULL ||
        s->day.year == NULL || s->day.month == NULL ||
        Native(s, SceneNativeScenarioStartYear, 2) == NULL) return -1;
    const MessageTokenContext c = {.nextInvasion = AdvisorNextInvasion,
        .eventIsRunning = AdvisorEventRunning, .userData = s};
    return MessageInvasionRunning(&c);
}

/* ---- kingdom bailout 0x004460B0 ---- */

static AdvisorFinanceContext BailoutFinance(WindowsSimulation *s)
{
#define CELL(field) ((uint32_t *)(void *)&PlayerRecord(s)->field)
    /* Every member: 0x0045A8C0/0x0045A930/0x0045A970/0x0045A990/0x0045A7B0. */
    return (AdvisorFinanceContext){
        .month = (const uint32_t *)(const void *)s->day.month,
        .employed = CELL(laborEmployed), .wageRate = CELL(wageRate),
        .wagesActual = CELL(wagesCurrentYear), .wagesCopy = CELL(wagesExpenseCurrentYear),
        .wagesForecast = CELL(wagesForecast), .interestActual = CELL(interestCurrentYear),
        .salarySource = CELL(salaryCurrentYear), .interestCopy = CELL(interestExpenseCurrentYear),
        .salaryCopy = CELL(salaryExpenseCurrentYear),
        .templeCount = (const uint16_t *)(const void *)PLAYER_FIELD(s, templeComplexEnabled),
        .templeBuilding = PLAYER_FIELD(s, templeComplexBuildingId), .buildings = s->saved->view.buildings,
        .income = {CELL(goldIncomeCurrentYear), CELL(carriedIncomeCurrentYear), CELL(taxesCurrentYear), CELL(tradeIncomeCurrentYear)},
        .expense = {CELL(specialExpensesCurrentYear), CELL(sundriesCurrentYear), CELL(salaryExpenseCurrentYear), CELL(interestExpenseCurrentYear),
            CELL(constructionCurrentYear), CELL(wagesExpenseCurrentYear), CELL(tradeExpenseCurrentYear)},
        .incomePrevious = CELL(incomePreviousYear), .expensePrevious = CELL(expensesPreviousYear),
        .projectionBase = CELL(treasuryCopy), .incomeTotal = CELL(incomeCurrentYear),
        .expenseTotal = CELL(expensesCurrentYear), .netPrevious = CELL(netPreviousYear),
        .netCurrent = CELL(netCurrentYear), .balance = CELL(balanceCurrentYear),
        .treasury = PLAYER_FIELD(s, treasury), .population = PLAYER_FIELD(s, population),
        .tribute = CELL(provisionalTribute)};
#undef CELL
}

static void BailoutTotals(void *data)
{
    const AdvisorFinanceContext c = BailoutFinance(data);
    CityFinanceCalculateTotals(&c);
}

static void BailoutTribute(void *data)
{
    const AdvisorFinanceContext c = BailoutFinance(data);
    CityFinanceCalculateTribute(&c);
}

static void BailoutPost(void *data, int32_t message)
{
    CityMessagePost(&((WindowsSimulation *)data)->messages.publish, message,
        0, 0, NULL, 0);
}

static void BailoutProsperity(void *data)
{
    CityRatingsReduceProsperityAfterBailout(PLAYER_FIELD((WindowsSimulation *)data, prosperityRating),
        PLAYER_FIELD((WindowsSimulation *)data, prosperityExplanation));
}

static int BailoutStep(WindowsSimulation *s)
{
    uint8_t *manager = Native(s, SceneNativeEventManager, 4);
    if (manager == NULL || !s->messagesBound) return 0;
    const DebtBailoutState c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer,
        .bailoutAmount = SCENARIO_CELL(s, bailoutAmount), .difficulty = &s->host->settings.difficulty,
        .bailoutPercent = MissionSceneProgram(s->scene)->difficultyPercentages,
        .eventPopup = &s->g.eventPopup, .events = (ScenarioEvent *)(void *)(manager + 4),
        .eventCount = (const int32_t *)(const void *)manager,
        .invasionSearchFlag = &s->g.invasionSearchFlag,
        .currentEventIndex = &s->g.currentEventIndex};
    const DebtBailoutOperations o = {.userData = s, .financeTotals = BailoutTotals,
        .financeTribute = BailoutTribute, .post = BailoutPost,
        .reduceProsperity = BailoutProsperity, .scheduleFollowup = InvasionFollowup,
        .calledOff = InvasionCalledOff};
    CityDebtBailoutTick(&c, &o);
    return 1;
}

/* ---- trade ships and caravans 0x00444C20 ---- */

static uint8_t TradeLimit(void *data, int32_t city, int32_t resource)
{
    WindowsSimulation *s = data;
    const int16_t *bonus = (const int16_t *)(const void *)PLAYER_FIELD(s, raTradeBonusMonths);
    return EmpireCityHasTradeLimit(
        (const EmpireCityRecord *)(const void *)s->saved->view.empireCities,
        Native(s, SceneNativeTradeLimits, 36u * 4u), city, resource,
        bonus[0], bonus[1], bonus[2]);
}

static int32_t TraderLuxury(void *data, uint32_t counts[16])
{
    WindowsSimulation *s = data;
    const LuxuryGoodsContext c = {
        .cities = (const LuxuryTradeCity *)(const void *)s->saved->view.empireCities,
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .cultures = empireCultureTable, .cityHasTradeLimit = TradeLimit,
        .userData = s};
    return EmpireCountLuxuryGoodsKinds(&c, (int32_t *)(void *)counts);
}

static int32_t TraderWalker(void *data, uint8_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction)
{
    return CreateWalker(data, owner, type, x, y, (int8_t)direction);
}

static int TradersStep(WindowsSimulation *s)
{
    const int16_t *river = Native(s, SceneNativeRiverEntry, 4);
    /* 0x00705C1C = total building count 0x00705AF0 [75]. */
    const int32_t *docks = (const int32_t *)(const void *)
        &MissionSceneCounts(s->scene)->total[75];
    const int32_t *limits = Native(s, SceneNativeTradeLimits, 36u * 4u);
    if (!s->messagesBound || !s->namesOk || river == NULL || limits == NULL
            || s->walkerCreate.walkers == NULL || s->walkerCreate.random == NULL) return 0;
    const TraderSpawnContext c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer,
        .populationMarker = (const int32_t *)(const void *)
            &MissionSceneCounts(s->scene)->servicesTotal[19], /* 0x0078D728 */
        .cities = (uint8_t *)(void *)s->saved->view.empireCities, .tradeFees = limits,
        .dockCount = docks, .dockWarningTimer = &s->g.dockWarningTimer,
        .eventPopup = &s->g.eventPopup, .riverEntryX = river, .riverEntryY = river + 1,
        .walkers = (uint8_t *)(void *)s->saved->view.walkers};
    const TraderSpawnOperations o = {.userData = s, .countLuxuryKinds = TraderLuxury,
        .post = BailoutPost, .hasTradeLimit = TradeLimit, .createWalker = TraderWalker};
    TraderSpawnUpdate(&c, &o);
    return 1;
}

/* 0x004F6020 asks 0x004ECEA0 whether the pyramid size keeps a complex
   temple and then whether 0x004ED360 mode 3 leaves its tile free (0x00EAAE90). */
static uint8_t CompletionHasTemple(void *data, int32_t size)
{
    MapSurfaceContext *surface = MissionSceneSurface(Sim(data)->scene);
    return (uint8_t)PyramidHasComplexTemple((int32_t)*surface->pyramidStyle,
        surface->pyramidComplexOffsets, size);
}

static int32_t CompletionTempleFreeTile(void *data, const BuildingTypeRecord *main,
    int32_t size)
{
    MapSurfaceContext *surface = MissionSceneSurface(Sim(data)->scene);
    const int32_t relative = (int32_t)((uint32_t)surface->pyramidComplexOffsets[size] +
        (uint32_t)main->gridOffset - (uint32_t)surface->map->origin);
    PyramidMapSegmentUpdate(surface, relative % 228, relative / 228, 3, 0);
    return (int32_t)surface->pyramidPlacement->missingTile;
}

/* 0x0046F200: one completed monument per tick posts its message. */
static int MonumentsStep(WindowsSimulation *s)
{
    BuildMenuContext *menu = MissionSceneBuildMenuLive(s->scene);
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    WindowsTombImages tombs[4];
    CityOverlayRefreshContext overlay;
    const PyramidCompletionOperations pyramid = {.userData = s,
        .hasComplexTemple = CompletionHasTemple,
        .complexTempleFreeTile = CompletionTempleFreeTile};
    if (!s->messagesBound || menu == NULL || menu->monuments == NULL || surface == NULL ||
            surface->pyramidPlacement == NULL || surface->pyramidComplexOffsets == NULL)
        return 0;
    for (int32_t k = 0; k < 4; ++k)
        if (s->tombImages == NULL || !s->tombImages(s->tombImagesData, k, &tombs[k])) return 0;
    overlay = (CityOverlayRefreshContext){
        .highestBuildingId = (const int32_t *)(const void *)s->lifecycle.highestBuildingId,
        .buildings = s->saved->view.buildings,
        .tombs = {&tombs[0].images, &tombs[1].images, &tombs[2].images, &tombs[3].images}};
    const MonumentBuildRequirements *m = menu->monuments;
#pragma push_macro("complex")
#undef complex
    ComplexProgressContext *complexProgress = m->demand->complex;
#pragma pop_macro("complex")
    const MonumentCompletionContext c = {.buildings = s->saved->view.buildings,
        .players = (MonumentCompletionPlayer *)(void *)s->saved->view.players,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .pyramidStyle = (const int32_t *)(const void *)surface->pyramidStyle,
        .mastabaParts = (const int32_t *)(const void *)mastabaPartCounts,
        .pyramidParts = (const int32_t *)(const void *)pyramidPartCounts,
        .pyramid = &pyramid, .complex = complexProgress,
        .library = m->library, .caesareum = m->caesareum, .lighthouse = m->lighthouse,
        .tombs = {m->royalTombs, m->royalTombs, m->royalTombs, m->royalTombs},
        .overlay = &overlay, .surface = surface, .message = &s->messages.publish,
        .event54Popup = (int32_t *)(void *)&s->g.eventPopup};
    MonumentCheckCompletionLive(&c);
    return 1;
}

/* ---- god mood 0x004E9890 ---- */

static void MoodTutorial(void *data, int32_t tutorial)
{
    WindowsSimulation *s = data;
    if (TutorialReady(s)) TutorialSetFlag(&s->tutorial, tutorial);
    else s->unboundCallbacks |= MissingTutorial;
}

static void MoodTimers(void *data)
{
    WindowsSimulation *s = data;
    CityGodsDecreaseEffectTimers(s->saved->view.players,
        (int32_t)*s->tick.currentPlayer);
}

/* The inputs of the god-effect dispatcher 0x004C47A0. Every cell is the
   saved chunk, the host owner or a runtime cell of the native global it
   names; a missing one leaves the effect unrun. */
typedef struct GodEffectBinding {
    GodEffectContext c;
    StorageWithdrawContext stock;
    CityUndoStorageContext storage;
    WorkshopInputState workshop;
    BastBlessingState bast;
    int32_t counters[18], *counterSlots[18], activeCounts[237];
} GodEffectBinding;

static void GodDebugOutput(void *data, const char *text)
{
    (void)data;
    OutputDebugStringA(text);
}


static int GodEffectsBind(WindowsSimulation *s, GodEffectBinding *b)
{
    RoadAccessContext *road = s->lifecycle.roadAccess;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const ResourceAvailabilityContext *resources =
        MissionSceneResourceAvailability(s->scene);
    const CityBuildingCounts *counts = MissionSceneCounts(s->scene);
    struct MonumentGoalScoreLiveState score;
    if (!s->messagesBound || !s->namesOk || !s->walkersOk || s->tick.currentPlayer == NULL ||
        s->lifecycle.highestBuildingId == NULL || road == NULL || surface == NULL ||
        resources == NULL || counts == NULL || s->random == NULL ||
        s->animalSearch.tileFlags == NULL || s->host->spriteTags == NULL)
        return 0;
    for (int32_t i = 0; i < 18; i++) {
        b->counterSlots[i] = SavedSceneNativeSymbolElement(s->saved,
            SceneNativeCelebrantCounters, (uint32_t)i, 4, 4);
        if (b->counterSlots[i] == NULL) return 0;
        b->counters[i] = *b->counterSlots[i];
    }
    FestivalActiveCounts(s->saved->view.buildings, *s->lifecycle.highestBuildingId,
        b->activeCounts);
    memset(&score, 0, sizeof score);
    MissionSceneMonumentGoalOwners(s->scene, &score);
    const GodEffectContext *pyramid = score.pyramidCompletion;
    ScenarioPlayerRuntime *const p0 = s->saved->view.players; /* player 0 */
    ScenarioPlayerRuntime *const city = &p0[*s->tick.currentPlayer];
    b->stock = (StorageWithdrawContext){.buildings = s->saved->view.buildings,
        .withdrawn = (uint32_t *)(void *)p0->resourcesWithdrawn, .stored = (uint32_t *)(void *)p0->resourcesStored,
        .tileImages = surface->imageIds, .pileImageFirst = &s->host->spriteTags[StoragePileTag].imageIndex,
        .extendedPileImageFirst = &s->host->spriteTags[StorageExtendedPileTag].imageIndex, .emptyImage = &s->host->spriteTags[StorageEmptyTag].imageIndex,
        .cityCursor = (int16_t *)(void *)&p0->storageCityCursor};
    b->storage = (CityUndoStorageContext){.buildings = s->saved->view.buildings,
        .storages = Native(s, SceneNativeStorageRecords, 0xc4u),
        .highestBuildingId = s->lifecycle.highestBuildingId,
        .currentPlayer = s->tick.currentPlayer, .stock = &b->stock};
    b->workshop = (WorkshopInputState){.treasury = (int32_t *)(void *)&city->treasury,
        .goldDelivered = &s->g.workshopGold[0], .goldDeliveryTotal = &s->g.workshopGold[1],
        .scenarioMode = 1, .userData = s};
    b->bast = (BastBlessingState){
        .buildings = (BastBuilding *)(void *)s->saved->view.buildings,
        .availableResources = resources->resources,
        .availableResourceCount = resources->resourceCount,
        .houseModels = (const BastHouseModel *)(const void *)s->host->houseModels};
    b->c = (GodEffectContext){
        .buildings = (GodEffectBuilding *)(void *)s->saved->view.buildings,
        .highestBuildingId = s->lifecycle.highestBuildingId,
        .walkers = (GodEffectWalker *)(void *)s->saved->view.walkers,
        .cities = (GodEffectCity *)(void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer, .migration = &s->migration,
        .tutorial = &s->tutorial, .walkerCreate = &s->walkerCreate,
        .random = &s->host->gameRandomGenerator,
        .roadMap = MissionSceneAccessMap(s->scene),
        .ringSearch = &s->animalSearch,
        .mapWidth = &s->g.mapWidth, .mapHeight = &s->g.mapHeight,
        .debugOutput = GodDebugOutput, .debugUserData = s,
        /* 0x00E38EC3 is the pyramid speed-up option byte. */
        .pyramidScenario = &s->host->settings.pyramidSpeedup, .pyramidSummary = score.pyramid,
        .pyramidStyle = pyramid != NULL ? pyramid->pyramidStyle : 0,
        .regularPartCounts = pyramid != NULL ? pyramid->regularPartCounts : NULL,
        .styleFivePartCounts = pyramid != NULL ? pyramid->styleFivePartCounts : NULL,
        .frontierParts = pyramid != NULL ? pyramid->frontierParts : NULL,
        .frontierCount = pyramid != NULL ? pyramid->frontierCount : NULL,
        .complexTempleByVariant = pyramid != NULL ? pyramid->complexTempleByVariant : NULL,
        .variantEntryOffsets = pyramid != NULL ? pyramid->variantEntryOffsets : NULL,
        .gridStart = pyramid != NULL ? pyramid->gridStart : NULL, .surface = surface,
        .segmentBlocked = pyramid != NULL ? pyramid->segmentBlocked : NULL,
        .lifecycle = &s->lifecycle,
        .formations = (GodFormation *)Native(s, SceneNativeFormations, 0x80),
        .crtRandom = s->random,
        .buildingCountTotal = (const int32_t *)(const void *)counts->total,
        .industryActiveCount = Native(s, SceneNativeIndustryActive, 4),
        .storageDeliver = &b->storage,
        .storageSlots = Native(s, SceneNativeStorageSlots, 4),
        .soundDevice = &s->host->sound.state,
        .soundStreamOperations = &s->host->sound.streamOperations,
        .ambientOverride = &s->g.soundPlaying,
        .hailTicks = Native(s, SceneNativeSoundCountdownThird, 4), .frogPlagueScratch = Native(s, SceneNativeSoundCountdownSecond, 4),
        .mapOrigin = pyramid != NULL ? pyramid->gridStart : NULL,
        .plagueHouse = &s->g.plagueHouse, .plagueActive = &s->g.plagueActive,
        .tileImages = surface->imageIds, .pileImageFirst = &s->host->spriteTags[StoragePileTag].imageIndex,
        .extendedPileImageFirst = &s->host->spriteTags[StorageExtendedPileTag].imageIndex, .emptyPileImage = &s->host->spriteTags[StorageEmptyTag].imageIndex,
        .messages = &s->messages.publish, .event54Popup = &s->g.eventPopup,
        .godsEnabled = MissionSceneGodsEnabled(s->scene),
        .floodQuality = Native(s, SceneNativeFloodQuality, 4),
        .locustCountdown = Native(s, SceneNativeLocustCountdown, 4),
        .workshopState = &b->workshop, .bast = &b->bast, .tileChain = &s->tileChain,
        .roadAccess = road, .activeBuildingCounts = b->activeCounts,
        .celebrantPercent = festivalPercent, .celebrantTypes = festivalTypes,
        .celebrantCounters = b->counters,
        .pyramidHurryFlag = (uint8_t *)&s->saved->pyramidSpeedupActive, /* 0x00EAAF5C */
        .pyramidHurryParts = Native(s, SceneNativePyramidCountdown, 4)};
    const GodEffectContext *c = &b->c;
    const char *missing = c->roadMap == NULL ? "road map" :
        c->pyramidSummary == NULL || c->frontierCount == NULL ? "pyramid owners" :
        c->formations == NULL ? "formations" : b->storage.storages == NULL ? "storages" :
        c->industryActiveCount == NULL ? "industry counts" :
        c->storageSlots == NULL ? "storage slots" :
        c->hailTicks == NULL || c->frogPlagueScratch == NULL ? "plague cells" :
        c->godsEnabled == NULL ? "gods" : c->floodQuality == NULL ? "flood quality" :
        c->locustCountdown == NULL ? "locusts" : c->pyramidHurryParts == NULL ?
        "pyramid hurry" : NULL;
    if (missing != NULL) {
        char text[96];
        snprintf(text, sizeof text, "LostTomb: god effect input unbound: %s\n", missing);
        WindowsDiagnosticLog(text);
        return 0;
    }
    return 1;
}

static void GodEffectsStore(WindowsSimulation *s, GodEffectBinding *b)
{
    for (int32_t i = 0; i < 18; i++) *b->counterSlots[i] = b->counters[i];
    (void)s;
}

static void InvasionPostMessage(void *data, int32_t message, int32_t a, int32_t b,
    int32_t parameters, int32_t force);

/* 0x0042FB30 through the god-effect owners; the health update lends its own. */
static void DiseaseInfect(void *data, int32_t building)
{
    WindowsSimulation *s = data;
    GodEffectBinding b;
    if (s->activeGods != NULL) { HousePlagueClear(&s->activeGods->c, building); return; }
    if (!GodEffectsBind(s, &b)) { s->unboundCallbacks |= MissingGodEffect; return; }
    NamesLoad(s);
    HousePlagueClear(&b.c, building);
    NamesStore(s);
    GodEffectsStore(s, &b);
}

static void DiseasePublish(void *data, int32_t message, int32_t buildingType,
    int32_t gridOffset, int32_t zeroA, int32_t zeroB) /* 0x004E0CF0 */
{
    InvasionPostMessage(data, message, buildingType, gridOffset, zeroA, zeroB);
}

static void HealthPostMessage(void *data, int32_t message, int32_t a, int32_t b) /* 0x004E2970 */
{
    SentimentPostWarning(data, message, a, b);
}

/* The native IDIV raises the processor fault here. */
static void HealthDivideFault(void *data)
{
    volatile int32_t zero = 0, one = 1;
    (void)data;
    one = one / zero;
}

/* 0x004834D0 and 0x004835E0 read only x and y: the venue mode their caller
   pushes as a third argument is left on the stack unread. */
static int32_t MusicianService(const HouseServiceContext *c, int32_t x, int32_t y,
    int32_t mode)
{
    (void)mode;
    return HouseServiceMusician(c, x, y);
}

static int32_t DancerService(const HouseServiceContext *c, int32_t x, int32_t y,
    int32_t mode)
{
    (void)mode;
    return HouseServiceDancer(c, x, y);
}

/* 0x005E4B8C: the health bonus of each population limit, read only by 0x004E81D0. */
static const int32_t healthPopulationBonus[10][2] = {{200, 100}, {400, 90}, {600, 80},
    {800, 70}, {1000, 60}, {1100, 50}, {1200, 40}, {1300, 30}, {1400, 20}, {1500, 10}};

/* 0x004E81D0. Missions 0 and 1 outside custom scenarios take the fixed-health
   path without disease; every other mission spreads plague and malaria. */
static int HealthStep(WindowsSimulation *s)
{
    const int fixed = s->host->settings.missionId < 2 && s->host->settings.isCustomScenario == 0;
    GodEffectBinding b;
    HealthRatingLive c = {
        .players = (HealthPlayerLive *)(void *)s->saved->view.players,
        .buildings = s->saved->view.buildings,.currentPlayer = s->tick.currentPlayer,
        .robberWarning = &s->host->settings.missionId,
        .scenarioPenalty = &s->host->settings.isCustomScenario, .user = s};
    if (!fixed) {
        if (s->health.buildings == NULL || s->disease.buildings == NULL ||
            !GodEffectsBind(s, &b)) return 0;
        c.recalculate = MissionSceneInitialize(s->scene)->healthRecomputeDistances;
        c.populationBonus = healthPopulationBonus;
        c.house = &s->health; c.disease = &s->disease; c.gods = &b.c;
        c.random = &s->host->gameRandomGenerator;
        c.postMessage = HealthPostMessage; c.divideFault = HealthDivideFault;
        NamesLoad(s);
        s->activeGods = &b;
    }
    CityHealthUpdateRatingLive(&c);
    if (!fixed) {
        s->activeGods = NULL;
        NamesStore(s);
        GodEffectsStore(s, &b);
    }
    return 1;
}

/* 0x004C47A0 with `forced` its third stack argument; the second is unused. */
int WindowsSimulationGodEffect(WindowsSimulation *s, int32_t god,
    int32_t forced)
{
    GodEffectBinding b;
    if (s == NULL || !GodEffectsBind(s, &b)) {
        if (s != NULL) s->unboundCallbacks |= MissingGodEffect;
        return 0;
    }
    NamesLoad(s);
    ReligionManagerCheckBlessingWrathTrigger(&b.c, god, forced);
    NamesStore(s);
    GodEffectsStore(s, &b);
    return 1;
}

/* ---- the event cheats 0x0041CA80..0x0041CCB0 ---- */

static void CheatGod(void *data, int32_t god, int32_t unused, int32_t forced)
{
    (void)unused;
    (void)WindowsSimulationGodEffect(data, god, forced);
}

static void CheatPost(void *data, int32_t message, int32_t a, int32_t b, int32_t c, int32_t d)
{
    WindowsSimulation *s = data;
    (void)c; (void)d;
    if (s->messagesBound)
        CityMessagePost(&s->messages.publish, message, (uint32_t)a, (uint32_t)b, NULL, 0);
    else
        s->unboundCallbacks |= MissingMessage;
}

static void CheatLocusts(void *data) /* 0x004E6EB0 */
{
    WindowsSimulation *s = data;
    int32_t *countdown = Native(s, SceneNativeLocustCountdown, 4);
    if (countdown != NULL) CityLocustsStart(s->saved->view.buildings, countdown);
    else s->unboundCallbacks |= MissingGodEffect;
}

static void CheatFrogs(void *data, int32_t strength) /* 0x004E70B0 */
{
    WindowsSimulation *s = data;
    GodEffectBinding b;
    if (!GodEffectsBind(s, &b)) { s->unboundCallbacks |= MissingGodEffect; return; }
    NamesLoad(s);
    FrogPlague(&b.c, strength);
    NamesStore(s);
    GodEffectsStore(s, &b);
}

static void CheatHailstorm(void *data) /* 0x004E6ED0 */
{
    WindowsSimulation *s = data;
    GodEffectBinding b;
    if (!GodEffectsBind(s, &b)) { s->unboundCallbacks |= MissingGodEffect; return; }
    NamesLoad(s);
    Hailstorm(&b.c);
    NamesStore(s);
    GodEffectsStore(s, &b);
}

static void CheatHealthSweep(void *data, int32_t rate) /* 0x004E7200 */
{
    WindowsSimulation *s = data;
    const CityHealthSweepLive c = {.buildings = s->saved->view.buildings,
        .highest = s->lifecycle.highestBuildingId,
        .walkers = (WalkerQueryRecord *)(void *)s->saved->view.walkers,
        .tileChain = &s->tileChain, .slotWalkers = s->ferry.slotWalkers,
        .countdown = Native(s, SceneNativeSweepCountdown, 4), .interval = Native(s, SceneNativeSweepTotal, 4)};
    if (c.highest == NULL || c.slotWalkers == NULL || c.countdown == NULL || c.interval == NULL) {
        s->unboundCallbacks |= MissingGodEffect;
        return;
    }
    CityHealthSweep(&c, rate);
}

static void CheatCriminals(void *data, int32_t count) /* 0x00469C60 */
{
    WindowsSimulation *s = data;
    if (s->criminals.resources == NULL || !s->namesOk) {
        s->unboundCallbacks |= MissingGodEffect;
        return;
    }
    NamesLoad(s);
    CriminalsSpawnWorst(&s->criminals, count);
    NamesStore(s);
}

static uint8_t CheatEffectEligible(void *data, int32_t building) /* 0x004E7C90 */
{
    WindowsSimulation *s = data;
    const SpecialRoadBindings c = {.buildings = s->saved->view.buildings,
        .roads = MissionSceneAccessMap(s->scene)};
    return BuildingSpecialRoadNearby(&c, building);
}

static void CheatSpawnEffect(void *data, int32_t effect) /* 0x004E7AC0 */
{
    WindowsSimulation *s = data;
    GodEffectBinding b;
    int32_t *selector = Native(s, SceneNativeMummyLimit, 4);
    if (selector == NULL || !GodEffectsBind(s, &b)) {
        s->unboundCallbacks |= MissingGodEffect;
        return;
    }
    const EffectSpawnLiveState c = {.effectSelector = selector,
        .highestBuildingId = s->lifecycle.highestBuildingId,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .buildings = s->saved->view.buildings, .random = &s->host->gameRandomGenerator,
        .road = MissionSceneAccessMap(s->scene), .create = &s->walkerCreate,
        .god = &b.c, .user = s, .eligible = CheatEffectEligible};
    NamesLoad(s);
    EffectSpawnLive(&c, effect);
    NamesStore(s);
    GodEffectsStore(s, &b);
}

/* Ancient Astronauts 0x0041CC80: two months of pyramid work when the most
   advanced pyramid is below 75 % (0x004F5340, 0x004F3AA0). */
int WindowsSimulationAncientAstronauts(WindowsSimulation *s)
{
    GodEffectBinding b;
    if (s == NULL || !GodEffectsBind(s, &b)) {
        if (s != NULL) s->unboundCallbacks |= MissingGodEffect;
        return 0;
    }
    if (PyramidProgressBand(&b.c) != 0) MonumentHurryWork(&b.c, 2);
    GodEffectsStore(s, &b);
    return 1;
}

int WindowsSimulationCheatOperations(WindowsSimulation *s,
    CheatEventOperations *o)
{
    const CityViewContext *view;
    uint8_t *revenge;
    if (s == NULL || o == NULL || (view = MissionSceneView(s->scene)) == NULL ||
            view->event54SuppressFlood == NULL)
        return 0;
    revenge = Native(s, SceneNativeCheatRevenge, 1);
    *o = (CheatEventOperations){.userData = s, .godTrigger = CheatGod,
        .postMessage = CheatPost, .locusts = CheatLocusts, .frogs = CheatFrogs,
        .hailstorm = CheatHailstorm, .healthSweep = CheatHealthSweep,
        .spawnCriminals = CheatCriminals, .spawnEffect = CheatSpawnEffect,
        .messageUrgent = (int32_t *)(void *)&s->g.eventPopup,
        .mummyState = (const int32_t *)(const void *)view->event54SuppressFlood,
        .mummyRevenge = revenge != NULL ? revenge : &s->g.mummyRevenge};
    return 1;
}

/* 0x004E9F50 is only called for a god index above 4, which rand() % 5 cannot
   produce; no effect is chosen if that ever changes. */
static int32_t MoodAngriest(void *data)
{
    ((WindowsSimulation *)data)->unboundCallbacks |= MissingGodEffect;
    return 0;
}

/* 0x004C47A0 reads its third stack argument as the forced effect; the
   second (the mood roll) is unused. */
static void MoodEffect(void *data, int32_t god, int32_t unused, int32_t forced)
{
    (void)unused;
    (void)WindowsSimulationGodEffect(data, god, forced);
}

static void GodsMoodStep(WindowsSimulation *s, int32_t advance)
{
    const uint8_t *flags = Native(s, SceneNativeTutorialFlags, 26);
    static const int32_t tutorialText = 1; /* 0x0057953C, read from the pinned EXE */
    if (flags == NULL || s->random == NULL) {
        s->unboundCallbacks |= MissingGods;
        return;
    }
    const GodMoodLive c = {
        .players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .scenarioMode = &s->host->settings.isCustomScenario,
        .tutorialFlags = flags + 4, .warningText = &s->host->settings.missionId,
        .warningMode = &s->host->settings.campaign, .tutorialText = &tutorialText,
        .godStatus = MissionSceneGodsEnabled(s->scene),
        .godCoverage = MissionSceneVenueCoverage(s->scene) + 12, /* 0x0078D620 */
        .difficulty = &s->host->settings.difficulty,
        .effectsEnabled = &s->host->settings.godsEnabled,
        .day = (const int32_t *)(const void *)s->day.day,
        .buildings = s->saved->view.buildings, .random = s->random, .user = s,
        .tutorialComplete = MoodTutorial, .decreaseEffectTimers = MoodTimers,
        .selectAngriest = MoodAngriest, .applyEffect = MoodEffect};
    CityGodsUpdateMoodLive(&c, advance);
}

static void DayStep(void *data, DayTickStep step)
{
    WindowsSimulation *s = data;
    switch (step) {
    case DayStepHealthRating:
        if (HealthStep(s)) return;
        break;
    case DayStepInvasions:
        if (InvasionsStep(s)) return;
        break;
    case DayStepEvents:
        if (EventsStep(s)) return;
        break;
    case DayStepLandRoutes:
        if (InitStep(s, InitCitizenRoutes)) return;
        break;
    case DayStepDestinations:
        if (InitStep(s, InitDestinations)) return;
        break;
    case DayStepWages: case DayStepInterest: case DayStepSalary:
    case DayStepRollWages: case DayStepRollTrade:
    case DayStepRollConstruction: case DayStepRollInterest:
    case DayStepRollSalary: case DayStepRollSundries:
    case DayStepRollRequests:
        FinanceStep(s,step);
        return;
    case DayStepYearlyTrade:
        YearlyTradeStep(s);
        return;
    case DayStepTradeStats:
        TradeStatsStep(s);
        return;
    case DayStepYearFinance:
        YearlyTaxStep(s);
        return;
    case DayStepYearHousePopulation:
        CityPopulationRequestYearlyUpdate(
            &s->migration.cities[1].yearlyUpdateRequested,
            s->saved->view.buildings,HighestBuilding(s),
            (HousePopulationPlayerMetrics *)(void *)&s->saved->view.players[*s->tick.currentPlayer]);
        return;
    case DayStepSentiment: {
        if (!s->messagesBound) break;
        int32_t *taxMood=s->host->taxModel.byTaxPercentage[0];
        const int32_t *difficulty=Native(s,SceneNativeRuntimeDifficulty,4);
        const int8_t *warningMode=Native(s,SceneNativeWarningMode,1);
        const int32_t *scenarioMode=Native(s,SceneNativeScenarioMode,4);
        if (difficulty==NULL || warningMode==NULL || scenarioMode==NULL) break;
        const SentimentUpdateLive sentiment={
            .players=(uint8_t *)(void *)s->saved->view.players,
            .currentPlayer=(const int32_t *)(const void *)s->tick.currentPlayer,
            .buildings=s->saved->view.buildings,.models=s->host->houseModels,
            .taxMood=&taxMood[0],.baseMood=sentimentBaseMood,
            .difficulty=difficulty,.warningMode=warningMode,
            .scenarioMode=scenarioMode,.user=s,
            .wageBonus=SentimentWageBonus,
            .housePopulation=SentimentHousePopulation,
            .removeCensus=SentimentRemoveCensus,
            .housingMood=SentimentHousingMood,
            .postWarning=SentimentPostWarning};
        CitySentimentUpdateLive(&sentiment);
        return;
    }
    case DayStepHousePopulation: {
        PlayerCensusLive census={
            .players=s->saved->view.players,
            .currentPlayer=(const int32_t *)(const void *)s->saved->view.currentPlayer,
            .buildings=s->saved->view.buildings};
        PopulationUpdateHouseNativeE4(&census);
        return;
    }
    case DayStepMessageDelays:
        NativePositiveCountersDecrement004e1850(s->g.eventCounters);
        return;
    case DayStepSurvivalCountdown:
        ActiveCounterStep(s);
        return;
    case DayStepPopulationHistory:
        PopulationHistoryStep(s);
        return;
    case DayStepLocusts:
        if(LocustEventStep(s))return;
        break;
    case DayStepFestivals:
        if(FestivalMonthStep(s))return;
        break;
    case DayStepTombMaterials:
        GameTickUpdateTombMaterialRequests(
            s->saved->view.walkers,s->saved->view.buildings,&s->g.tombMaterialRequests[0],
            &s->g.tombMaterialRequests[1],&s->g.tombMaterialRequests[2],
            &s->g.tombMaterialRequests[3]);
        return;
    case DayStepTaxes:
        TaxesStep(s);
        return;
    case DayStepDebt: {
        if (!s->messagesBound) break;
        DebtPenaltyContext debt={
            .players=(uint8_t *)(void *)s->saved->view.players,
            .currentPlayer=s->tick.currentPlayer,
            .difficulty=(const int32_t *)(const void *)Native(s,SceneNativeRuntimeDifficulty,4),
            .penalties=debtPenalties,
            .kingdomRating=&s->saved->view.players[*s->tick.currentPlayer].kingdomRating,
            .eventPopup=&s->g.eventPopup,.messages=&s->messages.publish};
        if (debt.difficulty==NULL) break;
        CityDebtMonthTick(&debt);
        return;
    }
    case DayStepTribute:
        TributeStep(s);
        return;
    case DayStepKingdomGroup: {
        const BuildingKingdomBindings bindings={
            .players=s->saved->view.players,
            .currentPlayer=(const int32_t *)(const void *)s->tick.currentPlayer,
            .types=s->saved->view.buildings,
            .kingdomRating=&s->saved->view.players[*s->tick.currentPlayer].kingdomRating};
        BuildingUpdateKingdomGroup(&bindings);
        return;
    }
    case DayStepFloodPrediction: {
        if (!s->messagesBound) break;
        FloodCanalContext flood={
            .world=MissionSceneFloodWorld(s->scene),
            .buildings=s->saved->view.buildings,
            .messages=&s->messages.publish,.event54Popup=&s->g.eventPopup,
            .godsEnabled=MissionSceneGodsEnabled(s->scene),
            .players=(const FloodPlayer *)(const void *)s->saved->view.players,
            .currentPlayer=s->tick.currentPlayer};
        FloodManagerFloodPredictionNotification(&flood);
        return;
    }
    case DayStepHouseFood: {
        if (!TutorialReady(s)) break;
        const HouseFoodContext food={
            .buildings=(uint8_t *)(void *)s->saved->view.buildings,
            .highestBuilding=s->lifecycle.highestBuildingId,
            .players=(uint8_t *)(void *)s->saved->view.players,
            .currentPlayer=s->tick.currentPlayer,
            .houseFoodTypes=(const uint8_t *)(const void *)&s->host->houseModels[0].foodTypes,
            .editorActive=s->foodUpdate.editorActive,
            .foodCount=MissionSceneFoodCount(s->scene),
            .foodResources=MissionSceneFoodIds(s->scene)};
        const HouseFoodOperations operations={s,HouseFoodRebuild,HouseFoodRate};
        HouseFoodConsumption(&food,&operations);
        return;
    }
    case DayStepMorale:
        FormationUpdateMoraleLive(
            (NativeLegionRecord *)(void *)s->saved->destinations[24]);
        return;
    case DayStepRoads:
        MapRefreshRoads(MissionSceneSurface(s->scene));
        return;
    case DayStepSortMessages:
        MissionSceneSortMessages(s->scene);
        return;
    case DayStepFireDirection:
        BuildingMaintenanceUpdateFireDirection(s->random,s->fireSpreadDirection);
        return;
    default:
        break;
    }
    s->unboundDay |= 1ull << (uint32_t)step;
}

static void DayRefreshWater(void *data, int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t flags)
{
    MapRefreshWater(
        MissionSceneSurface(((WindowsSimulation *)data)->scene),
        x1, y1, x2, y2, (uint32_t)flags);
}

static void DayRatings(void *data, int32_t yearly)
{
    WindowsSimulation *s = data;
    if (!RatingsStep(s, yearly)) s->unboundCallbacks |= MissingRatings;
}

static void DayAutosave(void *data, const char *file) /* 0x004D4E20 */
{
    WindowsSimulation *s = data;
    if (s->autosave == NULL) {
        s->unboundCallbacks |= MissingAutosave;
        return;
    }
    (void)s->autosave(s->autosaveUser, file);
}

void WindowsSimulationBindAutosave(WindowsSimulation *s,
    int32_t (*save)(void *user, const char *file), void *user)
{
    if (s == NULL) return;
    s->autosave = save;
    s->autosaveUser = user;
}

static void DayPost(void *data, int32_t message)
{
    WindowsSimulation *s = data;
    if (!s->messagesBound) {
        s->unboundCallbacks |= MissingMessage;
        return;
    }
    CityMessagePost(&s->messages.publish, message, 0, 0, NULL, 0);
}

static void DayTutorial(void *data, int32_t tutorial)
{
    WindowsSimulation *s = data;
    if (!TutorialReady(s)) {
        s->unboundCallbacks |= MissingTutorial;
        return;
    }
    TutorialSetFlag(&s->tutorial, tutorial);
}

/* ---- tick phases (0x00451C50) ---- */

/* ---- water lifts, wells and water supplies 0x004555D0 ---- */

/* Native 0x005CD6C8 (front) and 0x005CD6D8 (back), one view for 0x00487E60. */
static const int32_t liftOffsets[8] = {-228, 2, 456, -1, -227, 230, 457, 227};
/* Native 0x005CD678. */
static const int32_t canalNeighbors[4] = {-228, 1, 228, -1};

static void LiftResetTiles(void *data)
{
    WindowsSimulation *s = data;
    const SavedSceneViews *v = &s->saved->view;
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    MapWaterSupplyClearCanals(v->terrain, v->properties, v->canalWater, v->images,
        v->buildingIds, v->buildings, g->gridStart, g->width, g->height, g->gridBorder,
        *s->canals.canalImageBase + 0x30);
}

static uint8_t LiftHasSource(void *data, int32_t building)
{
    WindowsSimulation *s = data;
    return (uint8_t)MapWaterLiftHasIntake(s->saved->view.terrain,
        s->saved->view.buildings, liftOffsets, building);
}

static void LiftChanged(void *data, int32_t building)
{
    WindowsSimulation *s = data;
    MapUpdateWaterLiftImage(s->canals.surface, &s->liftFootprint, &s->liftImage,
        building);
}

static void LiftFillCanals(void *data)
{
    FloodsFillCanals(&((WindowsSimulation *)data)->canals);
}

static int32_t LiftDetermineOrientation(void *data, int32_t x, int32_t y, uint32_t rotate,
    uint8_t allow)
{
    return MapWaterDetermineOrientationSize2(
        &((WindowsSimulation *)data)->liftPlacement, x, y, rotate, allow);
}

static void LiftIrrigate(void *data, int32_t tile)
{
    CanalFloodFill(&((WindowsSimulation *)data)->canals, tile);
}

static void LiftMarkTerrain(void *data, int32_t x, int32_t y, int32_t size, int32_t radius,
    uint32_t bits)
{
    WindowsSimulation *s = data;
    MapAreaCursor cursor = {s->canals.surface->areaX, s->canals.surface->areaY,
        s->canals.surface->areaOffset};
    MapTerrainOrArea(s->canals.surface->map, x, y, size, radius, bits, &cursor);
}

static void LiftPlaceImage(void *data, uint16_t building, int32_t x, int32_t y, int32_t w,
    int32_t h, int32_t image, int32_t flags)
{
    MapPlaceSurfaceSquare(((WindowsSimulation *)data)->canals.surface, building,
        x, y, w, h, (uint32_t)image, (uint32_t)flags);
}

/* Labor assignment 0x00459670 updates ferry landings (type 0x88) through the
   ferry map, which has no host owner yet. */
static int LaborReachesFerry(const WindowsSimulation *s)
{
    const BuildingTypeRecord *b = s->saved->view.buildings;
    for (int32_t id = 1; s->ferry.map == NULL && id <= *s->lifecycle.highestBuildingId; ++id) {
        if (b[id].state == BuildingStateInUse && b[id].buildingType == FerryLanding) return 1;
    }
    return 0;
}

static void VegetationImage(void *data, int32_t tile)
{
    MapSetVegetationImage(
        MissionSceneSurface(((WindowsSimulation *)data)->scene), (uint32_t)tile);
}

static int32_t VegetationRoute(void *data, int32_t x, int32_t y, const int32_t *targets,
    int32_t count)
{
    return MapRouteFindLandFallback(&((WindowsSimulation *)data)->landRouting,
        x, y, targets, count);
}

static int LifecycleBoundOk(const WindowsSimulation *s);
static int HouseBoundOk(const WindowsSimulation *s);

static void HostTickStep(void *data, TickStep step)
{
    WindowsSimulation *s = data;
    BuildingTypeRecord *buildings = s->saved->view.buildings;

    switch (step) {
    case TickStepExportKeep:
        if (InitStep(s, InitExportKeep)) return;
        break;
    case TickStepRoadNetworks:
        if (InitStep(s, InitRoadNetwork)) return;
        break;
    case TickStepGranarySupply:
        if (InitStep(s, InitGranaryStocks)) return;
        break;
    case TickStepHighestIds:
        if (InitStep(s, InitHighestBuilding)) return;
        break;
    case TickStepKingdomAccess:
        if (InitStep(s, InitKingdomAccess)) return;
        break;
    case TickStepBuildingCounts:
        if (InitStep(s, InitBuildingCounts)) return;
        break;
    case TickStepServiceCoverage:
        if (InitStep(s, InitCultureCoverage)) return;
        break;
    case TickStepRotatedImages:
        if (InitStep(s, InitRotatedBuildings)) return;
        break;
    case TickStepFlagReset:
        NativeFlagReset00452150(&s->g.flag78d784);
        return;
    case TickStepHousesCovered:
        BuildingsDecayHousesCovered(buildings, HighestBuilding(s));
        return;
    case TickStepWorkshopStock:
        CityWorkshopStockUpdate(&s->lifecycle);
        return;
    case TickStepHousingCapacity:
        HousingRebuildCapacity(&s->migration);
        return;
    case TickStepOvercrowding:
        if (s->displaced.randomPool == NULL || s->displaced.randomPoolIndex == NULL
                || s->displaced.mapOrigin == NULL || s->walkerCreate.walkers == NULL) break;
        NamesLoad(s);
        PopulationManagerHandleHouseOverpopulation(&s->migration);
        NamesStore(s);
        return;
    case TickStepMigration:
        if (!s->messagesBound || s->migration.populationMilestones == NULL
                || s->migration.randomPool == NULL || s->migration.randomPoolIndex == NULL
                || s->migration.warnings == NULL || s->migration.messages == NULL
                || s->migration.messages->ui == NULL
                || s->migrationWarnings.editorActive == NULL
                || s->migrationWarnings.scenarioMode == NULL
                || s->migrationWarnings.warnings == NULL) break;
        NamesLoad(s);
        PopulationManagerMonthlyUpdate(&s->migration);
        NamesStore(s);
        return;
    case TickStepWaterAccess:
        CityUpdateWaterAccess(&s->lifecycle);
        return;
    case TickStepDesirabilityBuildings:
        MapDesirabilityRebuildBuildings(&s->desirability);
        return;
    case TickStepDesirabilityTerrain:
        MapDesirabilityAddTerrain(&s->desirability);
        return;
    case TickStepLaborDemand:
        CityLaborRebuildDemand(&s->labor);
        return;
    case TickStepProduction:
        if (s->farmGrowth.draw == NULL || s->farmGrowth.draw->surface == NULL) break;
        IndustryProductionUpdate(&s->production, &s->productionOps);
        return;
    case TickStepMoneyValues:
        BuildingRefreshMoneyValues(buildings, s->lifecycle.highestBuildingId,
            MoneyValue, s);
        return;
    case TickStepCultureDecay:
    case TickStepHouseCulture: {
        const HouseCultureContext culture = {
            (uint8_t *)(void *)s->saved->view.buildings,
            s->lifecycle.highestBuildingId,
            MissionSceneVenueCoverage(s->scene)
        };
        if (step == TickStepCultureDecay) HouseDecayCulture(&culture);
        else HouseCalculateCulture(&culture);
        return;
    }
    case TickStepEntertainment:
        EntertainmentStep(s);
        return;
    case TickStepBuildingDesirability:
        BuildingDesirabilityStep(s);
        return;
    case TickStepWarehouseStock:
        /* 0x0045AAA0 only rebuilds player 1's storage totals; the trade
           export/withdraw members are not reached from this step. */
        WarehouseUpdateStock(&s->warehouse);
        return;
    case TickStepLifecycle:
        if (!TutorialReady(s) || !LifecycleBoundOk(s)) break;
        NamesLoad(s);
        BuildingUpdateLifecycle(&s->lifecycle);
        NamesStore(s);
        return;
    case TickStepFireDamage:
        if (!TutorialReady(s) || !LifecycleBoundOk(s)) break;
        NamesLoad(s);
        BuildingUpdateRisks(&s->lifecycle);
        NamesStore(s);
        return;
    case TickStepBurningRuins:
        if (!TutorialReady(s) || !LifecycleBoundOk(s)) break;
        NamesLoad(s);
        FireManagerProcessBurningBuildings(&s->lifecycle);
        NamesStore(s);
        return;
    case TickStepHouseEvolve:
        if (!TutorialReady(s) || !HouseBoundOk(s)) break;
        HouseTickEvolve(&s->lifecycle);
        return;
    case TickStepFood:
        if (!TutorialReady(s)) break;
        CityUpdateFood(&s->foodUpdate);
        return;
    case TickStepCriminals:
        CriminalsUpdate(&s->criminals);
        return;
    case TickStepUnemployment:
        if (!s->messagesBound) break;
        CityLaborUpdateUnemployment(&s->unemployment);
        return;
    case TickStepDebtBailout:
        if (BailoutStep(s)) return;
        break;
    case TickStepTraders:
        if (TradersStep(s)) return;
        break;
    case TickStepWalkerGeneration:
        if (WalkerGenerationStep(s)) return;
        break;
    case TickStepMonuments:
        if (MonumentsStep(s)) return;
        break;
    case TickStepLaborAssign:
        if (s->ferry.buildings == NULL || LaborReachesFerry(s)) break;
        CityLaborAssignBuildings(&s->labor, &s->ferry);
        return;
    case TickStepDockWater:
        if (s->dockAccess.riverEntryX == NULL) break;
        DocksRefreshWaterAccess(&s->dockAccess);
        return;
    case TickStepWaterLifts:
        if (s->lifts.workList == NULL || s->lifts.liftsDisabled == NULL
                || s->lifts.desirability == NULL || s->canals.world == NULL) break;
        WaterLiftPropagationRebuild(&s->lifts, &s->liftOps);
        return;
    case TickStepVegetation:
        if (s->vegetation.landBase == NULL || s->landRouting.searchCount == NULL) break;
        MapVegetationGrowLive(&s->vegetation);
        return;
    case TickStepLaborShares:
        CityLaborRebuildBuildingShares(&s->labor);
        return;
    case TickStepServiceDecay:
        MapServiceVisitDecay(&s->serviceDecay);
        return;
    case TickStepTaxCollectorDecay:
        HouseServiceDecayTaxCollector(buildings, HighestBuilding(s));
        return;
    case TickStepResetCounters: {
        BuildingTick47Counters counters;
        memcpy(&counters, s->g.tick47, sizeof counters);
        BuildingResetTick47Counters(&counters);
        memcpy(s->g.tick47, &counters, sizeof counters);
        return;
    }
    case TickStepDay:
        GameDayTick(&s->day, &s->dayOps);
        return;
    case TickStepPyramids:
        /* 0x004F3890: one levelling or block step for every pyramid while any is active. */
        if (s->pyramidConstruction.summary != NULL) {
            PyramidConstructionTick(&s->pyramidConstruction);
            return;
        }
        break;
    default:
        break;
    }
    s->unboundTick |= 1ull << (uint32_t)step;
}

static void TickGods(void *data, int32_t flag)
{
    GodsMoodStep(data, flag);
}

static int ArmyBind(WindowsSimulation *s);
static void WalkerSoundRefresh(WindowsSimulation *s);

static void TickArmies(void *data, int32_t second)
{
    WindowsSimulation *s = data;
    WalkerSoundRefresh(s);
    if (!ArmyBind(s)) {
        s->unboundCallbacks |= MissingArmies;
        return;
    }
    ArmyUpdateAll(&s->army, second);
}

static int32_t TickGroup(void *data, int32_t value)
{
    return BuildingGroupIndex(
        ((WindowsSimulation *)data)->saved->view.buildings, value);
}

static void TickCloseSound(void *data, int32_t channel)
{
    WindowsSimulation *s = data;
    if (!s->host->sound.ready) {
        s->unboundCallbacks |= MissingSound;
        return;
    }
    DigitalSoundStreamClose(&s->host->sound.state, (uint32_t)channel,
        &s->host->sound.streamOperations);
}

static void TickMarsh(void *data, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    MapRefreshMarshland(
        MissionSceneSurface(((WindowsSimulation *)data)->scene), x1, y1, x2, y2);
}

static void TickAttach(void *data, int32_t walker)
{
    WalkerAttachToTile(&((WindowsSimulation *)data)->tileChain, walker);
}

/* ---- native tick 0x004D7090 ---- */

static const int32_t outcomeTutorialMission = 4; /* 0x005795E4, read from the pinned EXE */

static Float80 FloodFromInt(void *d, int32_t v) { (void)d; return X87FromI32(v); }
static Float80 FloodFromDouble(void *d, double v) { (void)d; return X87FromDouble(v); }
static Float80 FloodMultiply(void *d, Float80 a, Float80 b)
{ (void)d; return X87Multiply80(a, b); }
static Float80 FloodDivide(void *d, Float80 a, Float80 b)
{ (void)d; return X87Divide80(a, b); }
static Float80 FloodSubtract(void *d, Float80 a, Float80 b)
{ (void)d; return X87Subtract80(a, b); }
static uint8_t FloodCompare(void *d, Float80 a, Float80 b)
{ (void)d; return X87CompareC0(a, b); }
static int32_t FloodTruncate(void *d, Float80 v)
{ (void)d; return (int32_t)(uint32_t)X87Truncate80(&v); }

static const double floodListScale = 100.0;  /* 0x0056F470 */
static const double floodListDivisor = 25.0; /* 0x0056F678 */

static int32_t FloodScaledCount(void *data, int32_t count, const double *scale,
    const double *divisor)
{
    const Float80 factor = X87FromDouble(*scale);
    const Float80 value = X87Divide80(
        X87Multiply80(X87FromI32(count), factor),
        X87Multiply80(X87FromDouble(*divisor), factor));
    (void)data;
    return (int32_t)(uint32_t)X87Truncate80(&value);
}

static uint8_t FloodFertility(void *data, int32_t depth, double first, double second)
{
    (void)data;
    return (uint8_t)X87I32MultiplyPair(depth, &first, &second);
}

static void FloodProcessTile(void *data, FloodTile *tile, uint32_t mode)
{
    FloodTileUpdateLive(&((WindowsSimulation *)data)->floodTile, tile,
        (uint8_t)mode);
}

static void FloodProcessList(void *data, FloodList *list, uint32_t mode,
    int32_t percent, uint8_t all)
{
    FloodListProcess(list, &((WindowsSimulation *)data)->floodProcess, mode,
        (uint32_t)percent, all);
}

static void FloodClearList(void *data, FloodList *list)
{
    const FloodListAdvanceOperations o = {&((WindowsSimulation *)data)->floodProcess,
        FloodListProcessCallback};
    FloodListAdvanceRecedePass(list, &o);
}

static void FloodBegin(void *data, FloodWorld *world)
{
    (void)world;
    FloodsBeginSeason(&((WindowsSimulation *)data)->floodBegin);
}

/* 0x00489510 sums farms and granaries; without them both totals are zero and
   it posts nothing. Its farm owners are not bound to the host yet. */
static int32_t GenFarmGrowth(void *data, int32_t building);

static int32_t FarmWarningFloodplain(void *data, int32_t building) /* 0x00488050 */
{
    return ProductionFloodplainFarm(data, building);
}

static int32_t FarmWarningProduce(void *data, int32_t building, int32_t configured) /* 0x00488140 */
{
    return FoodSupplyFarmCapacity(&((WindowsSimulation *)data)->food, building,
        (uint8_t)configured);
}

static uint8_t FarmWarningIsFarm(void *data, int32_t building) /* 0x00488030 */
{
    return (uint8_t)BuildingIsFarm(((WindowsSimulation *)data)->saved->view.buildings,
        building);
}

static void FarmWarningPost(void *data, int32_t warning) /* 0x004E2970 */
{
    SentimentPostWarning(data, warning, 0, 0);
}

/* Flood day 49 calls 0x00489510 on the farm object 0x00BCA350. */
static void FloodFarmWarning(void *data)
{
    WindowsSimulation *s = data;
    const ScenarioPlayerRuntime *player;
    FarmStorageContext c = {.buildings = s->saved->view.buildings,
        .operations = {.isFloodplainFarm = FarmWarningFloodplain, .isFarm = FarmWarningIsFarm,
            .expectedProduce = FarmWarningProduce, .growthPercentage = GenFarmGrowth,
            .showWarning = FarmWarningPost},
        .userData = s};
    if (!s->messagesBound || s->tick.currentPlayer == NULL) {
        s->unboundCallbacks |= MissingFarmWarning;
        return;
    }
    player = &s->saved->view.players[*s->tick.currentPlayer];
    memcpy(&c.osirisDoubleFarmYield, &player->osirisDoubleFarmYield, 4); /* 0x00EA6204 */
    FarmWarnFoodStorage(&c);
}

/* The native IDIV raises the processor fault here. */
static void FloodDivideFault(void *data)
{
    volatile int32_t zero = 0, one = 1;
    (void)data;
    one = one / zero;
}

static void WalkerActionUnbound(void *data)
{
    ((WindowsSimulation *)data)->unboundCallbacks |= MissingWalker;
}

/* 0x0051F780 is a single RET (types 0, 72 and 94 of table 0x005DC28C). */
static void WalkerActionNone(void *data) { (void)data; }

/* Native 0x005DC28C. The action functions are not translated yet. */
static void (*walkerActions[256])(void *);

static void NativeUndo(void *data)
{
    MapUpdateUndoTimer(&((WindowsSimulation *)data)->undoTimer);
}

static void NativeCity(void *data)
{
    WindowsSimulation *s = data;
    CityTickPhase(&s->tick, &s->tickOps);
}

static void NativeFloods(void *data)
{
    WindowsSimulation *s = data;
    /* Flooded farms are redrawn through the mission renderer (first frame: unset). */
    if (s->farmGrowth.draw == NULL || s->farmGrowth.draw->surface == NULL) return;
    s->floodTile.farmDraw = s->farmGrowth.draw;
    FloodSeasonUpdateLive(&s->floodSeason);
}

static void NativeWalkers(void *data)
{
    WindowsSimulation *s = data;
    if (!LifecycleBoundOk(s) || s->walkerCycle.profile->getTickCount == NULL) return;
    WalkerUpdateCycleLive(&s->walkerCycle);
}

/* 0x0041FF60: animate the workers' spots on every monument. The completion
   check 0x0046F200 is a separate step of the city tick phase. */
static void NativeMonuments(void *data)
{
    WindowsSimulation *s = data;
    const ConstructionSupportContext *support =
        MissionSceneConstructionSupport(s->scene);
    if (support == NULL || support->animations == NULL || s->random == NULL ||
            s->saved->view.walkers == NULL) {
        s->unboundCallbacks |= MissingMonumentAnimation;
        return;
    }
    MonumentAnimateAll(support->animations, support->animationScripts,
        support->animationScriptCount,
        (const WalkerQueryRecord *)(const void *)s->saved->view.walkers, s->random);
}

/* 0x0044BE30 over the live city, below. */
static uint8_t HostEarthquakeStep(void *data, ScenarioEvent *event);

static void NativeEarthquakes(void *data)
{
    WindowsSimulation *s = data;
    uint8_t *manager = Native(s, SceneNativeEventManager, 0x48b6);
    const int16_t *entry = SCENARIO_CELL(s, earthquakeX);
    if (manager == NULL) return;
    EventScanContext c = {.events = (ScenarioEvent *)(void *)(manager + 4),
        .eventCount = (const int32_t *)(const void *)manager, .manager = manager,
        .editorActive = &s->host->editorFlag605a3c, .entryPointX = entry,
        .entryPointY = entry + 1, .userData = s, .earthquakeDue = HostEarthquakeStep};
    EventsCheckEarthquakes(&c);
}

static uint8_t OutcomeResources(void *data)
{
    WindowsSimulation *s = data;
    return MonumentResourcesComplete(Native(s, SceneNativeMonumentDelivered, 36u * 4u), Native(s, SceneNativeMonumentRequired, 36u * 4u));
}

/* 0x004EA920: the defeat dialog's replay availability 0x00EA1380. */
static void OutcomeLosePrepare(void *data)
{
    WindowsSimulation *const s = data;
    WindowsStartupHost *const h = s->host;
    h->replayAvailable = h->missionReplayAvailable != NULL ?
        h->missionReplayAvailable(h->missionReplayUser) : 0;
}

static void OutcomeUnbound(void *data)
{
    ((WindowsSimulation *)data)->unboundCallbacks |= MissingOutcome;
}

/* 0x0041AA20: the lost mission's timed move to window 0x33. */
static void OutcomeTransition(void *data, int32_t value, int32_t window,
    int32_t durationMs)
{
    WindowsSimulation *const s = data;
    WindowsTimedWindowStart(&s->host->currentWindowId,
        &s->host->graphics.redrawRequested, (uint32_t)value, (uint8_t)window,
        durationMs);
}

/* 0x004CF1C0 and 0x00538DC0 through the host's window video. */
static void OutcomeClearVideo(void *data)
{
    WindowsSimulation *s = data;
    if (s->host->windowVideoClear == NULL) { OutcomeUnbound(s); return; }
    s->host->windowVideoClear(s->host->windowVideoUser);
}

static void OutcomeVideo(void *data, const char *path, int32_t x, int32_t y, int32_t a, int32_t b)
{
    WindowsSimulation *s = data;
    if (s->host->windowVideoStart == NULL) { OutcomeUnbound(s); return; }
    (void)s->host->windowVideoStart(s->host->windowVideoUser, path, x, y, a, b);
}

static void OutcomeSlot(void *data, int32_t slot)
{
    /* 0x004F52F0 is a pure query here; the native caller ignores its result. */
    (void)data; (void)slot;
}

static void NativeOutcome(void *data)
{
    WindowsSimulation *s = data;
    if (!TutorialReady(s)) return;
    /* F54118 is the host's window video mode once the dispatch binds it. */
    s->outcome.videoMode = s->host->windowVideoMode != NULL ?
        s->host->windowVideoMode : &s->g.outcomeVideo;
    MissionEvaluateOutcomeLive(&s->outcome);
}

/* ---- walker movement 0x004A5DA0 -> 0x004B27E0 ---- */

/* Native 0x005F80FC and 0x005DBF70, read from the pinned EXE. */
static const int32_t walkerSteps[8] = {-228, -227, 1, 229, 228, 227, -1, -229};
static const int32_t walkerServiceChannels[110] = {
    -1, -1, -1, -1, -1, 7, -1, 7, 2, -1, 1, -1, -1, -1, -1, 4, 4, 4, 4, -1, -1, -1,
    -1, -1, -1, -1, 8, 6, -1, 5, 5, 9, 9, 9, 9, -1, -1, -1, -1, 8, 3, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6, -1,
    8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0,
    3, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 4, -1, -1, -1, -1};

#define REACH(name, function, context) \
    static uint32_t name(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY) \
    { return function(&((WindowsSimulation *)data)->context, x, y, toX, toY); }
REACH(reachCitizen, MapReachableCitizen, landRouting)
REACH(reachSecondary, MapReachableSecondaryRoad, secondaryRoad)
REACH(reachRoad, MapReachableLandRoad, landRouting)
REACH(reachExcludeThree, MapReachableLandExcludeThree, landRouting)
REACH(reachRoadOrFive, MapReachableLandRoadOrFive, landRouting)
REACH(reachExtended, MapReachableLandExtended, landRouting)
REACH(reachExtendedThree, MapReachableLandExtendedExcludeThree, landRouting)
REACH(reachOpen, MapReachableLandOpenTerrain, landRouting)
REACH(reachAny, MapReachableUnrestricted, landRouting)
REACH(reachCostSix, MapReachableLandCostSix, landRouting)
#undef REACH

static uint32_t PathWaterEight(void *data, int32_t x, int32_t y)
{
    return WaterRoutingFillEight(&((WindowsSimulation *)data)->waterRouting, x, y);
}

static int32_t PathLand(void *data, int32_t directions, int32_t slot, int32_t toX, int32_t toY,
    int32_t x, int32_t y)
{
    return MapRouteBuildLand(&((WindowsSimulation *)data)->routePaths,
        directions, slot, toX, toY, x, y);
}

static int32_t PathWater(void *data, int32_t slot, int32_t toX, int32_t toY, int32_t x,
    int32_t y, int32_t mode)
{
    return MapRouteBuildWater(&((WindowsSimulation *)data)->routePaths,
        slot, toX, toY, x, y, mode);
}

static int32_t PathDirectional(void *data, int32_t slot, int32_t toX, int32_t toY, int32_t x,
    int32_t y, int32_t direction)
{
    return MapBacktrackDirectional(&((WindowsSimulation *)data)->routeBacktrack,
        slot, toX, toY, x, y, direction);
}

/* The movement view starts at 0x00BCD600, eight bytes into the walker record. */
static WalkerMovementRecord *WalkerMovement(WalkerQueryRecord *walkers)
{
    return (WalkerMovementRecord *)(void *)((uint8_t *)(void *)walkers + 8);
}

static void WalkerPrepare(void *data, int32_t walker, int32_t flag)
{
    (void)flag;
    (void)WalkerDispatchServiceLive(&((WindowsSimulation *)data)->walkerService,
        walker);
}

static void WalkerRouteStart(void *data, int32_t walker)
{
    WalkerRouteToDestinationLive(
        &((WindowsSimulation *)data)->routeDestination, walker);
}

static void WalkerRouteStep(void *data, int32_t walker)
{
    WalkerUpdateRouteDirection(&((WindowsSimulation *)data)->routeDirection,
        walker);
}

static void WalkerRouteCheck(void *data, int32_t walker)
{
    WalkerCheckNextTerrainLive(&((WindowsSimulation *)data)->terrainCheck,
        walker);
}

static int32_t WalkerAdvance(void *data, int32_t walker, int32_t ticks)
{
    WalkerRouteTicksLive(&((WindowsSimulation *)data)->routeTick, walker, ticks);
    return 0;
}

static int CollapseContext(WindowsSimulation *s, CellCollapseContext *c);

/* 0x004690F0: soldiers and enemies (terrain usage 2) heat a wall or gate tile;
   it collapses above the threshold (10 from 0x004B360F). */
static void WalkerHeat(void *data, int32_t tile, int32_t threshold)
{
    WindowsSimulation *s = data;
    CellCollapseContext c;
    if (!CollapseContext(s, &c)) {
        s->unboundCallbacks |= MissingWalker;
        return;
    }
    CityCellAddHeat(&c, tile, threshold);
}

static void WalkerNearest(void *data, int32_t *x, int32_t *y)
{
    WindowsSimulation *s = data;
    (void)MapFindNearestFreeLandTile(
        MissionSceneSurface(s->scene)->geometry,
        MissionSceneGeometry(s->scene)->gridStart, s->landRouting.landRoutes,
        s->saved->view.buildingIds, x, y);
}

static void WalkerDetachTile(void *data, int32_t walker)
{
    WalkerDetachFromTile(&((WindowsSimulation *)data)->tileChain, walker);
}

static void WalkerDetachSlot(void *data, int32_t walker)
{
    WindowsSimulation *s = data;
    WalkerDetachSlotLink(s->saved->view.walkers, s->ferry.slotWalkers, walker);
}

static int32_t WalkerFindFerry(void *data, int32_t walker, int32_t building)
{
    WindowsSimulation *s = data;
    return WalkerRouteFindFerryOnPath(s->saved->view.walkers,
        s->saved->view.buildings, s->saved->view.buildingIds, s->routeDirection.routeBytes,
        walkerSteps, walker, building);
}

static int32_t WalkerQueueFull(void *data, uint8_t queue)
{
    return RingQueueIsFull(
        &((WindowsSimulation *)data)->ferry.queues[queue].queue);
}

static void WalkerQueuePush(void *data, uint8_t queue, int32_t *walker)
{
    (void)RingQueuePush(
        &((WindowsSimulation *)data)->ferry.queues[queue].queue, walker);
}

static void WalkerMoveNext(void *data, int32_t walker)
{
    WalkerMoveToNextTile(&((WindowsSimulation *)data)->walkerMotion, walker);
}

static void WalkerMelee(void *data, int32_t walker) /* 0x004B17D0 */
{
    WindowsSimulation *s = data;
    WalkerSoundRefresh(s);
    WalkerMeleeTick(&s->roamMelee, walker);
}

static void MigrantHouseType(void *data, int32_t house, int16_t type)
{
    EvolveChange(data, house, type);
}

static void MigrantPopulation(void *data, int32_t player, int32_t people)
{
    CityPopulationChange(&((WindowsSimulation *)data)->migration, player, people);
}

static void MigrantDisplaced(void *data, int32_t player, int32_t people)
{
    const PlayerCensusLive census = SentimentCensus(data);
    PopulationAddDisplacedToCensus(&census, player, people);
}

static void ImmigrantAction(void *data)
{
    WalkerImmigrantAction(&((WindowsSimulation *)data)->migrants);
}

static void EmigrantAction(void *data)
{
    WalkerEmigrantAction(&((WindowsSimulation *)data)->migrants);
}

static void HomelessAction(void *data)
{
    WalkerHomelessAction(&((WindowsSimulation *)data)->migrants);
}

/* ---- service walkers ---- */

static int32_t RoamPrepare(void *data, int32_t walker, int32_t flag)
{
    (void)flag;
    return WalkerDispatchServiceLive(
        &((WindowsSimulation *)data)->walkerService, walker);
}

static void RoamUpdate(void *data, int32_t walker, int32_t steps)
{
    WalkerServiceRoamLive(&((WindowsSimulation *)data)->roam, walker, steps);
}

static void RoamMove(void *data, int32_t walker, uint32_t speed)
{
    WalkerSpeedScheduleLive(&((WindowsSimulation *)data)->walkerSpeed, walker,
        speed);
}

static void ServiceRoam(void *data)
{
    WindowsSimulation *s = data;
    if (s->saved->view.walkers[*s->walkerCycle.currentWalker].actionState == WalkerActionFighting) {
        WalkerMelee(s, *s->walkerCycle.currentWalker);
        return;
    }
    WalkerUpdateServiceRoaming(&s->roaming);
}

static void ServiceAction(void *data)
{
    WalkerServiceAction(&((WindowsSimulation *)data)->services);
}

static void WaterCarrierRoam(void *data, int32_t primaryOwner) /* 0x00493610 */
{
    (void)primaryOwner;
    WalkerUpdateServiceRoaming(&((WindowsSimulation *)data)->roaming);
}

static void WaterCarrierAction(void *data) /* type 87, 0x004ABD50 */
{
    WindowsSimulation *s = data;
    const ServiceActionContext *c = &s->services;
    (void)WalkerUpdateWaterCarrier(c->walkers, c->buildings, c->currentWalker,
        *c->viewOrientation, c->imageGroups[98][0], c->imageGroups[99][0],
        s->serviceRoamer.corpseOffsets, c->imageDirection, WaterCarrierRoam, s);
}

static void SchoolchildAction(void *data)
{
    WindowsSimulation *s = data;
    (void)SchoolchildUpdate(s->saved->view.walkers, *s->walkerCycle.currentWalker,
        (int32_t)s->host->spriteTags[588].imageIndex); /* 0x00F56E14 */
}

static void WorkerAction(void *data)
{
    WindowsSimulation *s = data;
    (void)WorkerUpdate(s->saved->view.walkers, s->saved->view.buildings,
        *s->walkerCycle.currentWalker);
}

static void SeagullsAction(void *data)
{
    WindowsSimulation *s = data;
    FigureSeagullsAction(s->saved->view.walkers, *s->walkerCycle.currentWalker);
}

/* ---- herd animals ---- */

/* Native 0x005CDB78, 0x005E4DF0, 0x005E4DD0 and the 48-byte animal terrain rows
   0x005E4C24 (three climates) and 0x005E4CB4 (climate * 2 + predator), all read
   from the pinned EXE. The amphibious flag is BYTE +0x18 of each row. */
static const int32_t animalSpots[16][2] = {{0, 0}, {2, 1}, {-1, -1}, {1, 1}, {1, 0}, {-1, 1},
    {3, 1}, {-2, -1}, {0, 2}, {-4, 0}, {-1, 3}, {0, 3}, {1, 4}, {4, 0}, {2, 3}, {-3, 2}};
/* One 48-byte animal terrain row of the tables below. */
typedef struct HostAnimalTerrainRow {
    uint32_t native00[6];
    uint32_t amphibious;      /* +0x18, read as a BYTE */
    uint32_t native1c;
    uint32_t targetDistance; /* +0x20, the hunt search distance */
    uint32_t native24[3];
} HostAnimalTerrainRow;
_Static_assert(sizeof(HostAnimalTerrainRow) == 0x30 &&
    offsetof(HostAnimalTerrainRow, amphibious) == 0x18 &&
    offsetof(HostAnimalTerrainRow, targetDistance) == 0x20, "animal terrain row");
static const uint32_t herdApproachKinds[3] = {Antelope, Birds, Ostrich};
static const uint32_t herdPredatorKinds[4] = {Hunter, Crocodile, Hyena, Hippo};
static const uint32_t preyTerrain[36] = {262144, 7, 0, 4, 8, 5, 0, 0, 0, 0, 9, 70,
    0, 7, 0, 4, 8, 10, 0, 0, 0, 0, 9, 69, 0, 7, 0, 4, 8, 8, 0, 0, 0, 0, 9, 84};
static const uint32_t predatorTerrain[72] = {262148, 3, 0, 16, 0, 0, 1, 90, 4, 10, 9, 102,
    0, 6, 0, 16, 30, 2, 0, 30, 6, 0, 9, 82, 262148, 1, 0, 32, 0, 0, 1, 50, 2, 0, 9, 103,
    0, 4, 1, 12, 18, 10, 0, 18, 14, 0, 9, 83, 33554432, 7, 1, 8, 16, 10, 0, 16, 10, 0, 9, 104,
    0, 2, 0, 20, 20, 7, 0, 20, 6, 0, 9, 73};

static void HerdReact(void *data, int32_t walker)
{
    (void)WalkerHerdActionLive(&((WindowsSimulation *)data)->herdReact, walker);
}

static uint32_t HerdMilliseconds(void *data)
{
    /* The host samples timeGetTime once per frame. */
    return *(const uint32_t *)(const void *)
        &((WindowsSimulation *)data)->host->gameInput->mouse.currentTime;
}

static uint8_t HerdMeetingTile(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY,
    int16_t *outX, int16_t *outY)
{
    int32_t foundX = 0, foundY = 0;
    const uint8_t found = MapAnimalNeighborLive(
        &((WindowsSimulation *)data)->animalNeighbor, x, y, toX, toY, &foundX, &foundY);
    *outX = (int16_t)foundX;
    *outY = (int16_t)foundY;
    return found;
}

static void AnimalDivideFault(void) { FloodDivideFault(NULL); }

static void HerdDieSound(void *data, int32_t walker) /* 0x004B5050 */
{
    WindowsSimulation *s = data;
    WalkerSoundRefresh(s);
    WalkerKindSound(&s->walkerContact, walker);
}

static void OstrichAction(void *data)
{
    WalkerOstrichAction(&((WindowsSimulation *)data)->herd);
}

static void AntelopeAction(void *data)
{
    WalkerAntelopeAction(&((WindowsSimulation *)data)->herd);
}

static int32_t BirdSpot(void *data, int32_t x, int32_t y, int32_t start, int32_t fromX,
    int32_t fromY, int32_t flag) /* 0x004EAB10 */
{
    return AnimalFindCandidate(&((WindowsSimulation *)data)->animalCandidate,
        x, y, start, fromX, fromY, (int8_t)flag);
}

static void BirdAction(void *data)
{
    WalkerBirdActionLive(&((WindowsSimulation *)data)->bird);
}

static void BindPredators(WindowsSimulation *s, const int32_t (*groups)[2],
    const uint8_t *formations, const MapSurfaceContext *surface);
static void BindPlayerSoldiers(WindowsSimulation *s, const int32_t (*groups)[2],
    uint8_t *formations, const MapSurfaceContext *surface,
    const SavedGameGeometry *geometry, const uint8_t *alternateImages);

static void HostLocustAction(void *data)
{
    WalkerLocustActionLive(&((WindowsSimulation *)data)->locust);
}

/* Native 0x00705EC8: service reduction, DWORD +0x24 of each building model. */
static const int32_t *ModelService(const WindowsSimulation *s, int32_t type)
{
    return (const int32_t *)(const void *)
        &s->host->buildingModels[type].serviceReduction;
}

/* 0x004B7C80. The totals D05630..D0563C are four separate saved DWORD chunks. */
static FormationCountContext FormationCounts(WindowsSimulation *s,
    uint8_t *manager)
{
    return (FormationCountContext){
        .formations = Native(s, SceneNativeFormations, 50u * 144u),
        .walkers = s->saved->view.walkers,
        .models = (const FormationUnitModel *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090CC + 4 */
        .totals = {Native(s, SceneNativeFormationTotal0, 4),
            Native(s, SceneNativeFormationTotal1, 4),
            Native(s, SceneNativeFormationTotal2, 4),
            Native(s, SceneNativeFormationTotal3, 4)},
        .eventIds = s->g.formationEventIds, .eventFlags = s->g.formationEventFlags,
        .playerCounters = (uint8_t *)(void *)PLAYER_FIELD(s, militaryCounts),
        .events = manager != NULL ? (ScenarioEvent *)(void *)(manager + 4) : NULL,
        .eventCount = (const int32_t *)(const void *)manager};
}

/* Native 0x005CD6F8: 17 formation layouts of 16 spots, DWORD x and y. */
static const int32_t soldierLayouts[17 * 16][2] = {
    {0,0},{1,0},{0,1},{1,1},{-1,0},{-1,1},{0,-1},{1,-1},{-1,-1},{2,-1},{2,0},{2,1},{0,2},{1,2},{-1,2},{2,2},
    {0,0},{0,1},{-1,0},{1,0},{-1,1},{1,1},{-2,0},{-2,1},{2,0},{2,1},{-3,0},{-3,1},{3,0},{3,1},{-4,0},{-4,1},
    {0,0},{0,-1},{0,1},{1,0},{1,-1},{1,1},{0,-2},{1,-2},{0,2},{1,2},{0,-3},{1,-3},{0,3},{1,3},{0,-4},{1,-4},
    {0,0},{2,0},{-2,0},{1,1},{-1,1},{3,1},{-3,1},{4,0},{-4,0},{5,1},{6,0},{-5,1},{-6,0},{7,1},{8,0},{-7,1},
    {0,0},{0,-2},{0,2},{1,-1},{1,1},{1,-3},{1,3},{0,-4},{0,4},{1,-5},{0,-6},{1,5},{0,6},{1,-7},{0,-8},{1,7},
    {0,0},{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1},{1,-1},{1,1},{-1,1},{-1,-1},{1,0},{-1,0},{0,0},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{1,-1},{0,1},{0,0},{1,0},{-1,1},{2,1},{-1,-1},{1,-1},{0,1},{1,0},{0,2},{1,1},{-1,1},{1,-2},{-1,1},
    {0,0},{2,1},{-1,-1},{1,1},{1,0},{-1,1},{3,1},{-2,-1},{0,2},{-4,0},{-1,3},{0,3},{1,4},{4,0},{2,3},{-3,2},
    {0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},
    {0,0},{2,0},{0,2},{2,2},{-2,0},{-2,2},{0,-2},{2,-2},{-2,-2},{4,-2},{4,0},{4,2},{0,4},{2,4},{-2,4},{4,4},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{0,2},{-1,0},{1,0},{-1,2},{1,2},{-2,0},{-2,2},{2,0},{2,2},{-3,0},{-3,2},{3,0},{3,2},{-4,0},{-4,2},
    {0,0},{0,-1},{0,1},{2,0},{2,-1},{2,1},{0,-2},{2,-2},{0,2},{2,2},{0,-3},{2,-3},{0,3},{2,3},{0,-4},{2,-4},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
    {0,0},{1,0},{0,1},{1,1},{2,0},{2,1},{1,2},{0,2},{2,2},{3,0},{3,1},{3,2},{1,3},{2,3},{0,3},{3,3},
};
/* Native 0x005D048C and 0x005D058C, read from the pinned EXE. */
static const uint8_t walkerCorpseOffsets[64] = {
    0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const uint8_t walkerMissileOffsets[128] = {0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5};
/* Native 0x00605490 holds 9876; only the error path of the CRT asin reads it. */
static const uint32_t walkerMathHook = 9876;

static void SoldierTickAction(void *data)
{
    SoldierTickLive(&((WindowsSimulation *)data)->soldier);
}

static int32_t SoldierFindTarget(void *data, int32_t walker, int32_t distance)
{
    return WalkerSelectProjectileTarget(&((WindowsSimulation *)data)->rangedTarget,
        walker, distance);
}

static uint8_t SoldierTargetDirection(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY)
{
    (void)data;
    return UnitTargetDirection(x, y, toX, toY).direction;
}

static void SoldierRemove(void *data, int32_t walker)
{
    WalkerSetStateDead(((WindowsSimulation *)data)->saved->view.walkers, walker);
}

/* 0x0053B4A0 reads the sidebar state, the city view and the walker catalog 0x00F54120;
   the gate stays closed until the catalog is loaded. */
static void WalkerSoundRefresh(WindowsSimulation *s)
{
    const CityViewContext *view = MissionSceneView(s->scene);
    const int32_t *samples = WindowsGameInputWalkerSounds(s->host->gameInput);
    const int32_t *collapsed = WindowsCityUiCollapsedCell(s->host);
    WindowsStartupHost *h = s->host;

    SidebarInitPositions((uint32_t)h->graphics.renderWidth, &s->g.sidebarEdges);
    if (samples == NULL || view == NULL) {
        s->walkerSound = (WalkerSoundContext){.walkers = s->saved->view.walkers,
            .enabled = (const int32_t *)(const void *)&s->g.walkerSoundEnabled};
        return;
    }
    s->walkerSound = (WalkerSoundContext){.walkers = s->saved->view.walkers,
        .cityView = view->state, .projection = view->projection, .mapBounds = view->mapBounds,
        .enabled = &h->sound.ready, .effectsEnabled = &h->settings.soundEffectsEnabled,
        .fullscreen = collapsed != NULL ? collapsed : &s->g.sidebarExpanded,
        .fullscreenWidth = (const int32_t *)(const void *)&s->g.sidebarEdges.selectorOneRightEdge,
        .windowWidth = (const int32_t *)(const void *)&s->g.sidebarEdges.selectorOtherRightEdge,
        .screenHeight = &h->graphics.renderHeight, .volume = &h->settings.soundEffectsVolume,
        .sampleIds = samples, .request = &s->g.walkerSoundRequest,
        .device = &h->sound.state, .operations = &h->sound.deviceOperations};
}

static void SoldierSound(void *data, int32_t walker, int32_t sound, int32_t variant)
{
    WalkerSoundRefresh(data);
    WalkerSoundPlay(&((WindowsSimulation *)data)->walkerSound, walker, sound,
        variant);
}

#define SOLDIER_ACTION(name, function, context) \
    static void name(void *data) { function(&((WindowsSimulation *)data)->context); }
SOLDIER_ACTION(enemyArcherAction, WalkerEnemyArcherActionLive, enemySoldier)
SOLDIER_ACTION(enemyInfantryAction, WalkerEnemyInfantryActionLive, enemySoldier)
SOLDIER_ACTION(enemyChariotAction, WalkerEnemyChariotActionLive, enemySoldier)
SOLDIER_ACTION(enemy46Action, WalkerEnemy46ActionLive, enemySoldier)
SOLDIER_ACTION(enemy47Action, WalkerEnemy47ActionLive, enemySoldier)
SOLDIER_ACTION(enemy48Action, WalkerEnemy48ActionLive, enemySoldier)
SOLDIER_ACTION(enemy49Action, WalkerEnemy49ActionLive, enemySoldier)
SOLDIER_ACTION(enemy50Action, WalkerEnemy50ActionLive, enemySoldier)
SOLDIER_ACTION(enemy51Action, WalkerEnemy51ActionLive, enemySoldier)
SOLDIER_ACTION(enemy52Action, WalkerEnemy52ActionLive, enemySoldier)
SOLDIER_ACTION(enemy53Action, WalkerEnemy53ActionLive, enemySoldier)
SOLDIER_ACTION(kingdomInfantryAction, WalkerKingdomInfantryActionLive, enemySoldier)
SOLDIER_ACTION(kingdomArcherAction, WalkerKingdomArcherActionLive, enemySoldier)
SOLDIER_ACTION(kingdomChariotAction, WalkerKingdomChariotActionLive, enemySoldier)
SOLDIER_ACTION(bedouinAction, WalkerBedouinActionLive, bedouin)
SOLDIER_ACTION(formationSentryAction, WalkerFormationSentryActionLive, formationSentry)
SOLDIER_ACTION(mapFlagAction, WalkerMapFlagActionLive, mapFlag)
SOLDIER_ACTION(waterDriftAction, WalkerWaterDriftActionLive, waterDrift)
SOLDIER_ACTION(riverBoatAction, WalkerRiverBoatActionLive, riverBoat)

static const int32_t riverBoatSailFrames[12] = {0, 1, 2, 3, 4, 4, 4, 3, 2, 1, 0, 0}; /* 0x005DC7EC */
static const int32_t riverBoatRowFrames[24] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 3, 2,
    1, 0, 0, 1, 1, 2, 2, 1, 1, 0, 0, 0}; /* 0x005DC81C */
static const int32_t riverBoatRaftFrames[24] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 4, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; /* 0x005DC87C */

static int32_t RiverBoatRandom(void *data) /* 0x00562348 */
{
    return (int32_t)CrtRandomNext(((WindowsSimulation *)data)->random);
}

static int32_t DriftFreeWater(void *data, int32_t walker) /* 0x00480E90 */
{
    return WaterFindUnoccupiedCross(&((WindowsSimulation *)data)->driftWater, walker);
}

/* Types 43-56 and 99 of table 0x005DC28C share the soldier tick 0x004991A0. */
/* ---- gatherers: lumberjack 75 (0x004A3070), reed gatherer 90 (0x004AC9F0) ---- */

static void GathererWait(void *data, int32_t walker) /* 0x004B1D50 */
{
    WalkerWaitTick(((WindowsSimulation *)data)->saved->view.walkers, walker);
}

static int32_t GathererFind(void *data, int32_t x, int32_t y, int32_t reserved,
    int32_t mask) /* 0x004867E0 */
{
    return (int32_t)MapFindTerrainTarget(
        &((WindowsSimulation *)data)->terrainTargets, x, y, (uint32_t)reserved,
        (uint32_t)mask);
}

static void GathererMove(void *data, int32_t walker, int32_t speed) /* 0x004A5DA0 */
{
    WalkerSpeedScheduleLive(&((WindowsSimulation *)data)->walkerSpeed, walker,
        (uint32_t)speed);
}

static uint8_t GathererResting(void *data, int32_t walker) /* 0x004A35E0 */
{
    WindowsSimulation *s = data;
    return WalkerIsQueuedForFerry(s->saved->view.walkers,
        s->walkerCreate.ferryQueues, walker) ? 1u : 0u;
}

static void HostLumberjackAction(void *data)
{
    WalkerLumberjackActionLive(&((WindowsSimulation *)data)->lumberjack);
}

static void HostReedGathererAction(void *data)
{
    WalkerReedGathererActionLive(&((WindowsSimulation *)data)->reedGatherer);
}

/* ---- route to the closest target 0x004B28F0 ---- */

#define CLOSEST_FIND(name, function, context) \
    static int32_t name(void *data, int32_t x, int32_t y, const int32_t *targets, int32_t count) \
    { return function(&((WindowsSimulation *)data)->context, x, y, targets, count); }
CLOSEST_FIND(closestRoad, MapRouteFindRoad, landRouting)              /* 0x00519E30 */
CLOSEST_FIND(closestSecondary, MapFindSecondaryRoadTarget, secondaryRoad) /* 0x0051A220 */
CLOSEST_FIND(closestFallback3, MapRouteFindLandFallback, landRouting) /* 0x005190A0 */
CLOSEST_FIND(closestFallback2, MapRouteFindCitizenFallback, landRouting) /* 0x0051B220 */
CLOSEST_FIND(closestMode9, MapFindLandExtendedTarget, landRouting)   /* 0x00518DD0 */
CLOSEST_FIND(closestMode10, MapFindLandCostSixTarget, landRouting)  /* 0x0051D6D0 */
#undef CLOSEST_FIND

static int32_t ClosestWeighted(void *data, int32_t x, int32_t y, const int32_t *targets,
    int32_t count, int32_t building, int32_t steps) /* 0x0051A9D0 */
{
    return MapFindWeightedTargetLive(&((WindowsSimulation *)data)->landRouting,
        x, y, targets, count, building, steps);
}

static void ClosestWaterDistances(void *data, int32_t x, int32_t y) /* 0x0051D160 */
{
    (void)PathWaterEight(data, x, y);
}

static int32_t ClosestSpecialShip(void *data, int32_t slot, int32_t x, int32_t y,
    int32_t toX, int32_t toY, uint32_t payload) /* 0x0051D980 */
{
    return PathDirectional(data, slot, x, y, toX, toY, (int32_t)payload);
}

static int32_t SearchNoFighting(void *data, int32_t tile) /* 0x0051AFF0 */
{
    return (int32_t)MapNoFightingFriendly(&((WindowsSimulation *)data)->fighting,
        tile);
}

/* ---- thief 23 (0x00492770) ---- */

static void CollapseMoneyValues(void *data);

static int32_t ThiefTarget(void *data, int32_t walker) /* 0x00492650 */
{
    return CriminalFindTarget(&((WindowsSimulation *)data)->criminalTarget,
        walker);
}

static void ThiefAction(void *data)
{
    WalkerThiefActionLive(&((WindowsSimulation *)data)->thief);
}

static void RobberKingdom(void *data, int32_t amount) /* 0x004E96C0 */
{
    CityRatingsChangeKingdom(PLAYER_FIELD((WindowsSimulation *)data, kingdomRating), amount);
}

static int32_t RobberTarget(void *data, int32_t walker) /* 0x00492D20 */
{
    return WalkerRobberTargetLive(&((WindowsSimulation *)data)->robberTarget,
        walker);
}

static void RobberConsume(void *data) /* 0x00492FC0 */
{
    WindowsSimulation *s = data;
    WindowsTombImages tombs[4];
    for (int32_t k = 0; k < 4; ++k)
        if (s->tombImages == NULL || !s->tombImages(s->tombImagesData, k, &tombs[k])) {
            WindowsDiagnosticLog("LostTomb: tomb robber consume skipped (tomb images unbound)\n");
            return;
        }
    const MonumentResourceConsumeContext c = {
        .amounts = Native(s, SceneNativeMonumentDelivered, 36u * 4u),
        .required = Native(s, SceneNativeMonumentRequired, 36u * 4u),
        .prices = s->tradePrices, .buildings = s->saved->view.buildings,
        .highestBuildingId = s->lifecycle.highestBuildingId,
        .tombE5 = &tombs[0].images, .tombEa = &tombs[1].images,
        .tombEb = &tombs[2].images, .tombEc = &tombs[3].images};
    if (c.amounts == NULL || c.required == NULL || c.prices == NULL ||
            c.highestBuildingId == NULL) return;
    MonumentConsumeMostValuableResource(&c);
}

static void RobberMausoleumEntry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E0CC0 */
{
    MausoleumEntryTile(((WindowsSimulation *)data)->saved->view.buildings, id, x, y);
}

static void RobberPyramidEntry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004F6420 */
{
    PyramidEntryRoadCoordinates(&((WindowsSimulation *)data)->robberPyramid,
        id, x, y);
}

static void RobberSmallTombEntry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00545A30 */
{
    (void)SmallRoyalTombGetAccessTile(((WindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void RobberMediumTombEntry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00558F00 */
{
    (void)MediumRoyalTombGetAccessTile(((WindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void RobberLargeTombEntry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00556230 */
{
    (void)LargeRoyalTombGetAccessTile(((WindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void RobberGrandTombEntry(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0054F8A0 */
{
    (void)GrandRoyalTombGetAccessTile(((WindowsSimulation *)data)->saved->view.buildings,
        id, x, y);
}

static void HostTombRobberAction(void *data)
{
    WalkerTombRobberActionLive(&((WindowsSimulation *)data)->tombRobber);
}

void WindowsSimulationSetTombImages(WindowsSimulation *simulation,
    WindowsTombImageBinder binder, void *data)
{
    if (simulation == NULL) return;
    simulation->tombImages = binder;
    simulation->tombImagesData = data;
}

static void BindTombRobber(WindowsSimulation *s, const int32_t (*groups)[2],
    const MapSurfaceContext *surface, const SavedGameGeometry *geometry)
{
    const SavedSceneViews *v = &s->saved->view;
    const int32_t *style = MissionScenePyramidStyle(s->scene); /* 0x005E4EF4 */
    const int32_t *delivered = Native(s, SceneNativeMonumentDelivered, 36u * 4u);
    if (style == NULL || delivered == NULL || s->lifecycle.highestBuildingId == NULL) return;
    s->robberPyramid = (SpecialEntryMap){.buildings = v->buildings,
        .mastabaEntries = (const MastabaEntranceRow *)(const void *)
            &pyramidEntranceWords[MastabaEntranceFirstWord], /* 0x005F5498 */
        .pyramidEntries = (const PyramidEntranceRow *)(const void *)
            pyramidEntranceWords, /* 0x005F3878 */
        .layoutDirections = (const PyramidEntranceDirection *)(const void *)
            &pyramidImageInitialData.regular[0][0], /* 0x005E4EF8 */
        .pyramidStyle = style, .origin = &geometry->gridStart};
    s->robberTarget = (RobberTargetContext){.buildings = v->buildings,
        .highest = (const int32_t *)(const void *)s->lifecycle.highestBuildingId,
        .warningEntry = &s->host->settings.missionId, .resourceAmounts = delivered,
        .count = &s->g.candidateCount, .tiles = s->g.candidateTiles,
        .buildingTargets = s->g.candidateBuildings, .gridOrigin = &geometry->gridStart,
        .text = &s->host->textSelection, .pyramid = &s->robberPyramid,
        .route = &s->closestRoute};
    s->tombRobber = (TombRobberLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .findTarget = RobberTarget, .moveTicks = GathererMove,
        .changeKingdom = RobberKingdom, .postWarning = SentimentPostWarning,
        .consumeResource = RobberConsume, .mausoleumEntry = RobberMausoleumEntry,
        .pyramidEntry = RobberPyramidEntry, .smallTombEntry = RobberSmallTombEntry,
        .mediumTombEntry = RobberMediumTombEntry, .largeTombEntry = RobberLargeTombEntry,
        .grandTombEntry = RobberGrandTombEntry,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .difficulty = (const uint32_t *)(const void *)&s->host->settings.difficulty,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .players = (uint8_t *)(void *)v->players,
        .walkImage = &groups[687][0], .deathImage = &groups[688][0], /* 0x00F5712C, 0x00F57134 */
        .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .random = s->host->gameRandomGenerator, .buildings = v->buildings,
        .walkers = v->walkers};
    walkerActions[24] = HostTombRobberAction;
}

static void BindTombWorks(WindowsSimulation *s, const int32_t (*groups)[2],
    const MapSurfaceContext *surface);

static void BindCriminals(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    RoutingSearchState *search = MissionSceneRouteSearch(s->scene);
    const int16_t *river = Native(s, SceneNativeRiverEntry, 4);
    if (search == NULL || river == NULL) return;
    search->gridStart = geometry->gridStart;
    search->noFightingFriendly = SearchNoFighting;
    search->userData = s;
    s->closestRoute = (ClosestRouteContext){.walkers = v->walkers,
        .routeOwners = s->ferry.slotWalkers, .gridOrigin = &geometry->gridStart,
        .suppressFlood = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
        .riverX = river, .riverY = river + 1, .citizen = search, .water = &s->waterRouting,
        .userData = s, .findRoad = closestRoad, .findMode4 = closestSecondary,
        .findFallback3 = closestFallback3, .findFallback2 = closestFallback2,
        .findMode9 = closestMode9, .findMode10 = closestMode10,
        .findMode2 = ClosestWeighted, .buildLand = PathLand,
        .buildWaterDistances = ClosestWaterDistances, .buildWater = PathWater,
        .buildSpecialShip = ClosestSpecialShip};
    s->criminalTarget = (CriminalTargetLive){.players = (const uint8_t *)v->players,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .buildings = v->buildings, .count = &s->g.candidateCount, .tiles = s->g.candidateTiles,
        .buildingIds = s->g.candidateBuildings, .gridOrigin = &geometry->gridStart,
        .route = &s->closestRoute};
    s->thief = (ThiefLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .findTarget = ThiefTarget, .moveTicks = GathererMove,
        .refreshMoneyValues = CollapseMoneyValues, .postWarning = SentimentPostWarning,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .difficulty = (const uint32_t *)(const void *)&s->host->settings.difficulty,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .players = (uint8_t *)(void *)v->players,
        .moneyPopup = (int32_t *)(void *)&s->g.eventPopup,
        .walkImage = &groups[71][0], .deathImage = &groups[72][0],
        .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .random = s->host->gameRandomGenerator, .buildings = v->buildings,
        .walkers = v->walkers};
    walkerActions[23] = ThiefAction;
    BindTombRobber(s, groups, surface, geometry);
    BindTombWorks(s, groups, surface);
}

/* ---- hunter 73 (0x004A2430), hunter spear 74 (0x004A2E90), carrier 66
   (0x0049B400), spear 71 (0x004A1EF0) ---- */

static int32_t HunterPrey(void *data, int32_t x, int32_t y, int32_t length) /* 0x004A2320 */
{
    return HerdFindReachableTarget(&((WindowsSimulation *)data)->hunterPrey,
        x, y, length);
}

static int32_t HunterDirection(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY)
{
    return (int32_t)SoldierTargetDirection(data, x, y, toX, toY); /* 0x0051CD80 */
}

static int32_t HunterProjectile(void *data, int32_t owner, int32_t x, int32_t y,
    int32_t toX, int32_t toY, int32_t kind) /* 0x004B45C0 */
{
    WindowsSimulation *s = data;
    WalkerSoundRefresh(s);
    return WalkerProjectileCreate(&s->projectiles, owner, x, y, toX, toY, kind);
}

static int32_t HunterFerry(void *data, int32_t walker) /* 0x004A35E0 */
{
    return (int32_t)GathererResting(data, walker);
}

static int32_t SpearAdvance(void *data, int32_t walker, int32_t steps) /* 0x004B3FF0 */
{
    return WalkerCrossCountryAdvance(&((WindowsSimulation *)data)->walkerMotion,
        walker, steps);
}

static int32_t SpearHit(void *data, int32_t walker) /* 0x004B5770 */
{
    WindowsSimulation *s = data;
    return WalkerFindProjectileVictimOnTile(s->saved->view.walkers,
        s->saved->view.walkerIds, walker);
}

static int32_t SpearFacing(void *data, int32_t first, int32_t second) /* 0x004B1D10 */
{
    (void)data;
    return DirectionIsSameOrAdjacent(first, second);
}

static void SpearKilled(void *data, int32_t formation) /* 0x004B7AB0 */
{
    WindowsSimulation *s = data;
    WalkerSoundRefresh(s);
    FormationContactLoss(&s->walkerContact, formation);
}

static void SpearSound(void *data, int32_t walker) /* 0x0047D350 returns at once */
{
    (void)data;
    (void)walker;
}

static void HostHunterAction(void *data)
{
    WalkerSoundRefresh(data);
    WalkerHunterActionLive(&((WindowsSimulation *)data)->hunter);
}

static int32_t ArrowVictim(void *data, int32_t walker) /* 0x004B56D0 */
{
    WindowsSimulation *s = data;
    return WalkerFindCombatTargetOnTile(s->saved->view.walkers,
        s->saved->view.walkerIds, walker);
}

static void ArrowAction(void *data)
{
    WalkerArrowActionLive(&((WindowsSimulation *)data)->arrow);
}

static uint8_t JavelinDangerousAnimal(void *data, int32_t type) /* 0x004EA9C0 */
{
    (void)data;
    return WalkerTypeIsDangerousAnimal(type);
}

static uint8_t JavelinHerdAnimal(void *data, int32_t type) /* 0x004EA9A0 */
{
    (void)data;
    return WalkerTypeIsHerdAnimal(type);
}

static void JavelinAction(void *data)
{
    WalkerJavelinActionLive(&((WindowsSimulation *)data)->javelin);
}

static int32_t BallistaTarget(void *data, int32_t walker, int32_t distance) /* 0x00499B50 */
{
    return WalkerCombatTargetLive(&((WindowsSimulation *)data)->combatTarget,
        walker, distance);
}

static void BallistaAction(void *data)
{
    WalkerBallistaActionLive(&((WindowsSimulation *)data)->ballista);
}

static void EnemyArrowAction(void *data)
{
    WalkerEnemyArrowActionLive(&((WindowsSimulation *)data)->arrow);
}

static void SpearAction(void *data)
{
    WalkerSoundRefresh(data);
    WalkerSpearActionLive(&((WindowsSimulation *)data)->spear);
}

static void HunterSpearAction(void *data)
{
    WalkerHunterSpearTick(&((WindowsSimulation *)data)->chainCallbacks);
}

static void CarrierAction(void *data)
{
    WalkerCarrierTick(&((WindowsSimulation *)data)->chainCallbacks);
}

static void FishingSpotAction(void *data) /* type 95 */
{
    WalkerFishingSpotActionLive(&((WindowsSimulation *)data)->fishingSpot);
}

static void ExplosionAction(void *data) /* type 6 */
{
    WalkerExplosionActionLive(&((WindowsSimulation *)data)->explosion);
}

static void NobleRoam(void *data) /* 0x00493610 */
{
    WalkerUpdateServiceRoaming(&((WindowsSimulation *)data)->roaming);
}

static void NobleAction(void *data) /* type 40 */
{
    WalkerNobleActionLive(&((WindowsSimulation *)data)->noble);
}

static int32_t SentryFreeTile(void *data, int32_t x, int32_t y, int32_t size) /* 0x004807D0 */
{
    return MapFindPermittedNeighbor(&((WindowsSimulation *)data)->sentryTiles,
        x, y, size);
}

static int32_t MarketFoodStock(void *data, int32_t building) /* 0x004578B0 */
{
    WindowsSimulation *s = data;
    const int32_t *count = MissionSceneFoodCount(s->scene); /* 0x00F53DD8 */
    const int32_t *foods = MissionSceneFoodIds(s->scene); /* 0x00F53DDC */
    return count != NULL && foods != NULL ? BuildingMarketMaxFoodStock(
        s->saved->view.buildings, building, foods, *count) : 0;
}

static int32_t MarketGoodsStock(void *data, int32_t building) /* 0x004579D0 */
{
    return BuildingMarketMaxGoodsStock(
        ((WindowsSimulation *)data)->saved->view.buildings, building);
}

static void MarketTraderAction(void *data) /* type 26 */
{
    WalkerMarketTraderActionLive(&((WindowsSimulation *)data)->marketTrader);
}

static void PriestAction(void *data) /* type 27 */
{
    WalkerPriestActionLive(&((WindowsSimulation *)data)->priest);
}

static int32_t DonkeyCaravan(void *data, int32_t walker) /* 0x00492360 */
{
    return CaravanLeaderOfDonkey(((WindowsSimulation *)data)->saved->view.walkers,
        walker);
}

static void DonkeyFollow(void *data, int32_t walker, int32_t leader, int32_t steps) /* 0x004B22E0 */
{
    WalkerFollowChainSteps(&((WindowsSimulation *)data)->walkerMotion, walker,
        leader, steps);
}

static void CaravanDonkeyAction(void *data) /* type 21 */
{
    WalkerCaravanDonkeyActionLive(&((WindowsSimulation *)data)->caravanDonkey);
}

static void StandardBearerAction(void *data) /* type 14 */
{
    WalkerStandardBearerActionLive(&((WindowsSimulation *)data)->standardBearer);
}

static void TeacherAction(void *data) /* type 29 */
{
    WalkerTeacherActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void LibrarianAction(void *data) /* type 30 */
{
    WalkerLibrarianActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void DentistAction(void *data) /* type 31 */
{
    WalkerDentistActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void PhysicianAction(void *data) /* type 32 */
{
    WalkerPhysicianActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void ApothecaryAction(void *data) /* type 33 */
{
    WalkerApothecaryActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void EmbalmerAction(void *data) /* type 34 */
{
    WalkerEmbalmerActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void MissionaryAction(void *data) /* type 64 */
{
    WalkerMissionaryActionLive(&((WindowsSimulation *)data)->serviceRoamer);
}

static void StaticImageAction(void *data) /* type 63 */
{
    WalkerStaticImageActionLive(&((WindowsSimulation *)data)->staticImage);
}

static void TowerSentryAction(void *data) /* type 41 */
{
    WalkerTowerSentryActionLive(&((WindowsSimulation *)data)->towerSentry);
}

static void BindNaval(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindMisc(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindLaw(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindSleds(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindGuildBuilders(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindFerry(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindCart(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindCrossRoamers(WindowsSimulation *s, const int32_t (*groups)[2]);
static void BindFireman(WindowsSimulation *s, const int32_t (*groups)[2]);

static void BindHunters(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    const uint8_t *climate = Native(s, SceneNativeSavedDifficulty, 1); /* 0x00784CB0 */
    NativeLegionRecord *formations = Native(s, SceneNativeFormations, 50u * 144u);
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figureModels + 4); /* 0x007090D0 */
    if (climate == NULL || formations == NULL || s->walkerCreate.ferryQueues == NULL) return;
    s->hunterPrey = (HerdTargetContext){.walkers = v->walkers,
        .currentWalker = s->walkerCycle.currentWalker, .mapOrigin = &geometry->gridStart,
        .slotWalkers = s->ferry.slotWalkers, .routing = &s->landRouting};
    s->hunter = (HunterLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .findPrey = HunterPrey, .removeRoute = WalkerDetachSlot,
        .moveTicks = GathererMove, .targetDirection = HunterDirection,
        .playSound = SoldierSound, .createProjectile = HunterProjectile,
        .queuedForFerry = HunterFerry, .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .palette = climate, .distanceX = &s->g.distanceX, .distanceY = &s->g.distanceY,
        .imageGroups = &groups[0][0], .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = stats, .buildings = v->buildings, .walkers = v->walkers};
    s->spear = (SpearLive){.userData = s, .moveCrossCountry = SpearAdvance,
        .hitTarget = SpearHit, .facingAway = SpearFacing, .die = HerdDieSound,
        .killed = SpearKilled, .playSound = SpearSound,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .walkerTypeStats = stats,
        .enemySpearImage = &groups[621][0], .enemySpearShadow = &groups[620][0],
        .spearImage = &groups[39][0], .spearShadow = &groups[40][0],
        .formations = formations, .walkers = v->walkers};
    s->arrow = (ArrowLive){.userData = s, .moveCrossCountry = SpearAdvance,
        .findInvader = ArrowVictim, .findPlayerWalker = SpearHit,
        .facingAway = SpearFacing, .die = HerdDieSound,
        .contactLoss = SpearKilled, .playSound = SpearSound,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .walkerTypeStats = stats, .imageGroups = groups,
        .formations = formations, .walkers = v->walkers};
    s->javelin = (JavelinLive){.userData = s, .moveCrossCountry = SpearAdvance,
        .findInvader = ArrowVictim, .die = HerdDieSound, .contactLoss = SpearKilled,
        .isDangerousAnimal = JavelinDangerousAnimal, .isHerdAnimal = JavelinHerdAnimal,
        .playSound = SpearSound, .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .walkerTypeStats = stats, .imageGroups = groups,
        .formations = formations, .walkers = v->walkers};
    walkerActions[59] = EnemyArrowAction;
    walkerActions[60] = JavelinAction;
    walkerActions[61] = ArrowAction;
    s->chainCallbacks = (WalkerChainCallbackContext){.motion = &s->walkerMotion,
        .buildings = v->buildings, .currentWalkerId = s->walkerCycle.currentWalker,
        .orientation = (const volatile uint32_t *)(const void *)surface->orientation,
        .relativeDirection = &s->g.walkerDirection, .rotateSpear = climate,
        .spearSprite = (const volatile uint32_t *)(const void *)&groups[50][0],
        .spearRotatedSprite = (const volatile uint32_t *)(const void *)&groups[39][0],
        .spearRotatedCart = (const volatile uint32_t *)(const void *)&groups[40][0],
        .carrierSprite = (const volatile uint32_t *)(const void *)&groups[48][0],
        .corpseFrames = walkerCorpseOffsets};
    walkerActions[66] = CarrierAction;
    walkerActions[71] = SpearAction;
    walkerActions[73] = HostHunterAction;
    walkerActions[74] = HunterSpearAction;
    s->fishingSpot = (FishingSpotLive){.currentWalker = s->walkerCycle.currentWalker,
        .spotImage = &groups[585][0], .random = s->host->gameRandomGenerator,
        .crtRandom = s->random, .walkers = v->walkers};
    walkerActions[95] = FishingSpotAction;
    s->explosion = (ExplosionLive){.userData = s, .moveCrossCountry = SpearAdvance,
        .currentWalker = s->walkerCycle.currentWalker, .imageGroups = &groups[0][0],
        .walkers = v->walkers};
    walkerActions[6] = ExplosionAction;
    s->noble = (NobleLive){.userData = s, .roam = NobleRoam,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .walkImage = &groups[238][0],
        .corpseImage = &groups[239][0], .corpseOffsets = walkerCorpseOffsets,
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[40] = NobleAction;
    s->mapFlag = (MapFlagLive){.userData = s, .detachFromTile = WalkerDetachTile,
        .attachToTile = TickAttach, .currentWalker = s->walkerCycle.currentWalker,
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart,
        .scenario = (const uint8_t *)(const void *)ScenarioRecord(s), .imageGroups = groups, .walkers = v->walkers};
    walkerActions[36] = mapFlagAction;
    s->riverBoat = (RiverBoatLive){.userData = s, .detachFromTile = WalkerDetachTile,
        .move = GathererMove, .random = RiverBoatRandom,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .players = (uint8_t *)(void *)v->players, .editorActive = &s->host->editorFlag605a3c,
        .scenario = (const uint8_t *)(const void *)ScenarioRecord(s),
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart,
        .imageGroups = groups, .sailFrames = riverBoatSailFrames,
        .rowFrames = riverBoatRowFrames, .raftFrames = riverBoatRaftFrames,
        .walkers = v->walkers};
    walkerActions[37] = riverBoatAction;
    s->driftWater = (WaterTargetContext){.walkers = v->walkers,
        .walkerHeads = v->walkerIds, .terrain = v->terrain,
        .width = &s->g.mapWidth, .height = &s->g.mapHeight,
        .origin = (const uint32_t *)(const void *)&geometry->gridStart,
        .resultX = (uint32_t *)(void *)ResultCellX(s),
        .resultY = (uint32_t *)(void *)ResultCellY(s)};
    s->waterDrift = (WaterDriftLive){.userData = s, .detachFromTile = WalkerDetachTile,
        .attachToTile = TickAttach, .findFreeWater = DriftFreeWater,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart,
        .imageGroups = groups, .walkers = v->walkers};
    walkerActions[67] = waterDriftAction;
    {
        const RoadAccessContext *road = MissionSceneRoadAccess(s->scene);
        if (road == NULL) return;
        s->sentryTiles = (WaterTargetContext){.terrain = v->terrain,
            .origin = (const uint32_t *)(const void *)&geometry->gridStart,
            .perimeterOffsets = (const int32_t (*)[24])(const void *)road->ringOffsets,
            .coordinateOffsets = (const int32_t (*)[24][2])(const void *)road->ringXy,
            .resultX = (uint32_t *)(void *)ResultCellX(s),
            .resultY = (uint32_t *)(void *)ResultCellY(s)};
    }
    s->towerSentry = (TowerSentryLive){.userData = s, .setDead = SoldierRemove,
        .melee = WalkerMelee, .wait = GathererWait, .move = GathererMove,
        .detach = WalkerDetachSlot, .findFreeTile = SentryFreeTile,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .sentryImage = &groups[257][0], .corpseOffsets = walkerCorpseOffsets,
        .terrain = (const uint32_t *)(const void *)v->terrain,
        .freeTileX = ResultCellX(s), .freeTileY = ResultCellY(s),
        .alertPoint = &((const ArmyFormation *)(const void *)formations)->destinationX, /* 0x00BCBA02 */
        .players = (uint8_t *)(void *)v->players,
        .properties = (const WalkerTypeProperties *)(const void *)s->host->figureModels,
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[41] = TowerSentryAction;
    s->marketTrader = (MarketTraderLive){.userData = s,
        .foodStock = MarketFoodStock, .goodsStock = MarketGoodsStock, .roam = NobleRoam,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .walkImage = &groups[57][0],
        .corpseImage = &groups[58][0], .corpseOffsets = walkerCorpseOffsets,
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[26] = MarketTraderAction;
    s->priest = (PriestLive){.userData = s, .roam = NobleRoam,
        .godIndex = ProductionGodGroup, .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .imageGroups = &groups[0][0], .corpseOffsets = walkerCorpseOffsets,
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[27] = PriestAction;
    s->caravanDonkey = (CaravanDonkeyLive){.userData = s,
        .caravanLeader = DonkeyCaravan, .follow = DonkeyFollow,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .walkImage = &groups[91][0],
        .corpseImage = &groups[92][0], .corpseOffsets = walkerCorpseOffsets,
        .walkers = v->walkers};
    walkerActions[21] = CaravanDonkeyAction;
    s->standardBearer = (StandardBearerLive){.userData = s,
        .detachTile = WalkerDetachTile, .attachTile = TickAttach,
        .currentWalker = s->walkerCycle.currentWalker, .gridStart = &geometry->gridStart,
        .flagImage = &groups[323][0], .poleImage = &groups[395][0],
        .formations = formations, .walkers = v->walkers};
    walkerActions[14] = StandardBearerAction;
    s->serviceRoamer = (ServiceRoamerLive){.userData = s, .roam = NobleRoam,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .imageGroups = &groups[0][0],
        .corpseOffsets = walkerCorpseOffsets, .buildings = v->buildings,
        .walkers = v->walkers};
    walkerActions[29] = TeacherAction;
    walkerActions[30] = LibrarianAction;
    walkerActions[31] = DentistAction;
    walkerActions[32] = PhysicianAction;
    walkerActions[33] = ApothecaryAction;
    walkerActions[34] = EmbalmerAction;
    walkerActions[64] = MissionaryAction;
    s->staticImage = (StaticImageLive){.currentWalker = s->walkerCycle.currentWalker,
        .image = &groups[62][0], .walkers = v->walkers};
    walkerActions[63] = StaticImageAction;
}

static void BindGatherers(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figureModels + 4); /* 0x007090D0 */
    const int32_t *blocked = Native(s, SceneNativeSweepCountdown, 4); /* 0x0078D7B0 */
    if (s->walkerCreate.ferryQueues == NULL || blocked == NULL) return;
    s->terrainTargets = (TerrainTargetSearch){
        .available40000 = &s->g.vegetationFound[2], .availableOther = &s->g.vegetationFound[0],
        .rowLeft = surface->rowXStart, .rowRight = surface->rowXEnd,
        .rowStart = (const uint32_t *)(const void *)surface->rowStartOffset,
        .origin = &geometry->gridStart, .mapWidth = &s->g.mapWidth,
        .mapHeight = &s->g.mapHeight, .terrain = v->terrain, .walkerIds = v->walkerIds,
        .walkers = v->walkers, .nativeTileBytes = v->variationTag,
        .candidates = s->g.candidateTiles, .resultX = ResultCellX(s),
        .resultY = ResultCellY(s), .routing = &s->landRouting};
    s->lumberjack = (LumberjackLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .findTree = GathererFind, .moveTicks = GathererMove,
        .updateTreeImage = VegetationImage, .removeRoute = WalkerDetachSlot,
        .keepResting = GathererResting, .currentWalker = s->walkerCycle.currentWalker,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .gridBase = &geometry->gridStart, .treeGrowth = v->variationTag,
        .walkerGrid = v->walkerIds, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[112][0], .deathImage = &groups[113][0],
        .workImage = &groups[114][0], .carryImage = &groups[115][0],
        .corpseOffsets = walkerCorpseOffsets, .walkerTypeStats = stats,
        .buildings = v->buildings, .walkers = v->walkers};
    s->reedGatherer = (ReedGathererLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .findReeds = GathererFind, .detachTile = WalkerDetachTile,
        .moveTicks = GathererMove, .updateReedImage = VegetationImage,
        .removeRoute = WalkerDetachSlot, .keepResting = GathererResting,
        .currentWalker = s->walkerCycle.currentWalker, .gatheringBlocked = blocked,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .gridBase = &geometry->gridStart, .reedGrowth = v->variationTag,
        .walkerGrid = v->walkerIds, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[76][0], .deathImage = &groups[77][0],
        .workImage = &groups[78][0], .carryImage = &groups[79][0],
        .walkerTypeStats = stats, .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[75] = HostLumberjackAction;
    walkerActions[90] = HostReedGathererAction;
}

static int32_t WallCheckTarget(void *data, int32_t walker) /* 0x00497CF0 */
{
    return WalkerCheckTargetLive(&((WindowsSimulation *)data)->wallTarget, walker);
}

static int32_t WallRoamTile(void *data, int32_t walker) /* 0x00497A30 */
{
    return WalkerFindRoamTile(&((WindowsSimulation *)data)->navalNavigation, walker);
}

static void WallAdvanceTicks(void *data, int32_t walker, int32_t ticks) /* 0x004B28A0 */
{
    TowerSentryMovementTicks((WalkerMovementRecord *)(void *)
        ((WindowsSimulation *)data)->saved->view.walkers, walker, ticks);
}

static void HostWallSentryAction(void *data)
{
    WalkerWallSentryActionLive(&((WindowsSimulation *)data)->wallSentry);
}

/* Native 0x005D050C, read from the pinned EXE. */
static const uint8_t walkerShotOffsets[128] = {0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4};

static void BindSoldiers(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    NativeLegionRecord *formations = Native(s, SceneNativeFormations, 50u * 144u);
    uint8_t *manager = Native(s, SceneNativeEventManager, 4);
    const uint8_t *openPlay = SCENARIO_CELL(s, openPlay);
    const int32_t *current = (const int32_t *)(const void *)s->tick.currentPlayer;

    if (formations == NULL || manager == NULL || openPlay == NULL || s->walkerCreate.walkers == NULL)
        return;
    s->soldierFormations = FormationCounts(s, manager);
    WalkerSoundRefresh(s);
    s->walkerMath = (CrtMathEnvironment){&s->g.mathBypass, &walkerMathHook,
        &s->g.mathErrno};
    s->projectiles = (ProjectileCreateContext){&s->walkerCreate, &s->walkerSound,
        &s->walkerMath, current};
    s->projectilePath = (ProjectilePathContext){v->walkers, v->terrain,
        MissionSceneRouting(s->scene)->footprints, &geometry->gridStart};
    s->rangedTarget = (ProjectileTargetLive){.walkers = v->walkers,
        .players = (const ArmyPlayer *)(const void *)v->players, .currentPlayer = current,
        .distanceLimit = &s->g.rangedLimit, .distanceDx = &s->g.distanceX,
        .distanceDy = &s->g.distanceY, .resultX = ResultCellX(s),
        .resultY = ResultCellY(s), .path = &s->projectilePath};
    s->combatTarget = (CombatTargetContext){.walkers = v->walkers,
        .formations = (const ArmyFormation *)(const void *)formations,
        .projectile = &s->projectilePath, .distanceLimit = &s->g.rangedLimit,
        .distanceDx = &s->g.distanceX, .distanceDy = &s->g.distanceY,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s)};
    s->ballista = (BallistaLive){.userData = s, .detachFromTile = WalkerDetachTile,
        .attachToTile = TickAttach, .findTarget = BallistaTarget,
        .targetDirection = HunterDirection, .createProjectile = HunterProjectile,
        .playSound = SpearSound, .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .imageGroups = groups, .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[62] = BallistaAction;
    s->wallTarget = (WalkerTargetLive){.walkers = v->walkers,
        .properties = (const WalkerTypeProperties *)(const void *)s->host->figureModels,
        .enabled = (const int32_t *)(const void *)s->soldierFormations.totals[3], /* 0x00D0563C */
        .distance = &s->g.rangedLimit, .user = s, .findTarget = BallistaTarget};
    s->wallSentry = (WallSentryLive){.userData = s, .checkTarget = WallCheckTarget,
        .playSound = SoldierSound, .melee = WalkerMelee, .corpseTick = GathererWait,
        .findRoamTile = WallRoamTile, .move = GathererMove,
        .detachFromTile = WalkerDetachTile, .attachToTile = TickAttach,
        .detachSlot = WalkerDetachSlot, .advanceTicks = WallAdvanceTicks,
        .findTarget = BallistaTarget, .targetDirection = HunterDirection,
        .createProjectile = HunterProjectile, .queuedForFerry = HunterFerry,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart,
        .terrain = v->terrain, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .corpseOffsets = walkerCorpseOffsets, .shotOffsets = walkerShotOffsets,
        .imageGroups = groups, .buildings = v->buildings, .walkers = v->walkers};
    s->soldier = (SoldierTickContext){.walkers = v->walkers,
        .currentWalker = s->walkerCycle.currentWalker, .currentPlayer = current,
        .players = (SoldierTickPlayer *)(void *)v->players, .formations = formations,
        .properties = (const SoldierTickProperty *)(const void *)
            &s->host->figureModels[0].missileRange, /* 0x007090E4 */
        .layout = (const SoldierLayoutSpot *)(const void *)soldierLayouts,
        .targetX = ResultCellX(s), .targetY = ResultCellY(s),
        .slotWalkers = s->ferry.slotWalkers, .melee = &s->roamMelee,
        .tileChain = &s->tileChain, .projectiles = &s->projectiles,
        .bestDistance = (uint32_t *)(void *)&s->g.rangedLimit,
        .distanceDx = (uint32_t *)(void *)&s->g.distanceX,
        .distanceDy = (uint32_t *)(void *)&s->g.distanceY, .user = s,
        .findRangedTarget = SoldierFindTarget, .move = RoamMove,
        .targetDirection = SoldierTargetDirection};
    s->enemySoldier = (EnemySoldierLive){.userData = s, .removeWalker = SoldierRemove,
        .soldierTick = SoldierTickAction, .playSound = SoldierSound,
        .currentWalker = s->walkerCycle.currentWalker, .terrain = v->terrain,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .openPlay = openPlay, .imageGroups = groups,
        .corpseOffsets = walkerCorpseOffsets, .missileOffsets = walkerMissileOffsets,
        .formations = formations, .walkers = v->walkers};
    s->bedouin = (BedouinLive){.userData = s, .removeWalker = SoldierRemove,
        .soldierTick = SoldierTickAction, .playSound = SoldierSound,
        .currentWalker = s->walkerCycle.currentWalker, .terrain = v->terrain,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[590][0], .deathImage = &groups[591][0],
        .fightImage = &groups[592][0], .corpseOffsets = walkerCorpseOffsets,
        .formations = formations, .walkers = v->walkers};
    s->formationSentry = (FormationSentryLive){.userData = s, .setDead = SoldierRemove,
        .soldierTick = SoldierTickAction, .currentWalker = s->walkerCycle.currentWalker,
        .terrain = v->terrain, .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .players = (uint8_t *)(void *)v->players, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .imageGroups = groups,
        .corpseOffsets = walkerCorpseOffsets, .walkers = v->walkers};
    walkerActions[57] = formationSentryAction;
    BindPlayerSoldiers(s, groups, (uint8_t *)(void *)formations, surface, geometry, openPlay);
    walkerActions[43] = enemyArcherAction;
    walkerActions[44] = enemyInfantryAction;
    walkerActions[45] = enemyChariotAction;
    walkerActions[46] = enemy46Action;
    walkerActions[47] = enemy47Action;
    walkerActions[48] = enemy48Action;
    walkerActions[49] = enemy49Action;
    walkerActions[50] = enemy50Action;
    walkerActions[51] = enemy51Action;
    walkerActions[52] = enemy52Action;
    walkerActions[53] = enemy53Action;
    walkerActions[54] = kingdomInfantryAction;
    walkerActions[55] = kingdomArcherAction;
    walkerActions[56] = kingdomChariotAction;
    walkerActions[99] = bedouinAction;
}

static void BindServices(WindowsSimulation *s)
{
    const SavedSceneViews *v = &s->saved->view;
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const int32_t (*groups)[2] = s->migrants.imageGroups;

    s->houseService = (HouseServiceContext){
        .buildings = (NativeHouseServiceRecord *)(void *)v->buildings,
        .buildingGrid = v->buildingIds,
        .models = (const HouseServiceModel *)(const void *)
            &s->host->houseModels[0].crimeBase, /* 0x0070CE0C */
        .mapWidth = &s->g.mapWidth, .mapHeight = &s->g.mapHeight,
        .gridBase = (const uint32_t *)(const void *)&geometry->gridStart,
        .row = &s->g.serviceRow, .column = &s->g.serviceColumn, .cursor = &s->g.serviceCursor,
        .waterServiceBlocked = Native(s, SceneNativeSweepCountdown, 4),
        .maximumCrime = &s->g.maximumCrime, .maximumTaxMetric = &s->g.maximumTax,
        .marketContext = &s->economy};
    s->walkerService.players = (const FoodSupplyPlayer *)(const void *)v->players;
    s->walkerService.house = &s->houseService;
    s->walkerService.physicianAmount = ModelService(s, Physician);  /* 0x00707EF8 */
    s->walkerService.apothecaryAmount = ModelService(s, Apothecary);  /* 0x007065F8 */
    s->walkerService.templeCrime1 = ModelService(s, TempleComplexRa);     /* 0x00706918 */
    s->walkerService.templeCrime3 = ModelService(s, TempleComplexSeth);     /* 0x00706968 */
    s->walkerService.crime58 = ModelService(s, PoliceStation);           /* 0x00706760 */
    s->walkerService.crime59 = ModelService(s, Courthouse);          /* 0x00707B88 */
    s->walkerService.taxMetric = &s->g.maximumTax;
    s->walkerService.crimeMetric = (const uint8_t *)(const void *)&s->g.maximumCrime;
    /* Architect 0x00482C10 and firefighter 0x00483000 service reductions. */
    s->walkerWall = (WallServiceLive){.width = &s->g.mapWidth,
        .height = &s->g.mapHeight, .origin = &geometry->gridStart, .terrain = v->terrain,
        .buildingIds = v->buildingIds, .wallValues = (int16_t *)(void *)v->heatGrid,
        .buildings = v->buildings, .models = s->host->buildingModels,
        .maximum = &s->g.maximumWall, .tile = (int32_t *)(void *)surface->currentTile,
        .x = ResultCellX(s), .y = ResultCellY(s)};
    s->walkerNearby = (NearbyServiceContext){.buildings = v->buildings,
        .models = s->host->buildingModels, .buildingGrid = v->buildingIds,
        .width = &s->g.mapWidth, .height = &s->g.mapHeight, .origin = &geometry->gridStart,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .cursor = (int32_t *)(void *)surface->currentTile, .maximum = &s->g.maximumNearby};
    s->walkerService.wall = &s->walkerWall;
    s->walkerService.nearby = &s->walkerNearby;
    s->walkerService.wallMax = &s->g.maximumWall;
    /* Plague, malaria and disease spread 0x004302B0 family. */
    s->disease = (DiseaseUpdateContext){.buildings = v->buildings,
        .buildingGrid = v->buildingIds,
        .highestBuildingId = Native(s, SceneNativeHighestBuilding, 4),
        .mapWidth = &s->g.mapWidth, .mapHeight = &s->g.mapHeight,
        .mapOrigin = &geometry->gridStart,
        .currentMonth = (const uint8_t *)(const void *)s->day.month,
        .scanX = ResultCellX(s), .scanY = ResultCellY(s),
        .scanTile = (int32_t *)(void *)surface->currentTile,
        .plagueHouse = &s->g.plagueHouse, .malariaHouse = &s->g.malariaHouse,
        .diseaseHouse = &s->g.diseaseHouse, .plaguePending = &s->g.plagueActive,
        .malariaPending = &s->g.malariaPending, .diseasePending = &s->g.diseasePending,
        .messagePopup = (int32_t *)(void *)&s->g.eventPopup, .infectHouse = DiseaseInfect,
        .cityHealth = &v->players->healthRating,
        .currentPlayer = s->tick.currentPlayer, .publishMessage = DiseasePublish, .userData = s};
    s->walkerService.disease = &s->disease;
    s->walkerService.musicianWithMode = MusicianService;
    s->walkerService.dancerWithMode = DancerService;
    s->roamMelee = (WalkerMeleeContext){&s->walkerContact, s->ferry.slotWalkers};
    s->roamChoices = (ServiceChoicesContext){v->walkers, v->buildings, v->terrain,
        v->buildingIds, s->g.roamChoices, v->serviceVisits, walkerServiceChannels};
    s->roadTurn = (WalkerRoadTurnContext){v->walkers, &geometry->gridStart, v->terrain,
        walkerSteps};
    s->roam = (ServiceRoamContext){.walkers = v->walkers,
        .movement = WalkerMovement(v->walkers),
        .currentWalker = s->walkerCycle.currentWalker,
        .movementScratch = (uint32_t *)(void *)&s->g.walkerMoveMode,
        .properties = s->walkerContact.properties, .tileRandom = v->random, .choices = &s->roamChoices,
        .speed = &s->walkerSpeed, .roadTurn = &s->roadTurn, .motion = &s->walkerMotion,
        .userData = s, .prepareEax = RoamPrepare};
    s->roamOps = (ServiceRoamingOperations){s, RoamUpdate, RoamMove};
    s->roaming = (ServiceRoamingContext){.walkers = v->walkers, .buildings = v->buildings,
        .properties = s->walkerContact.properties,
        .currentWalkerId = s->walkerCycle.currentWalker,
        .roadAccess = MissionSceneAccessMap(s->scene), .melee = &s->roamMelee,
        .slotWalkers = s->ferry.slotWalkers, .operations = &s->roamOps};
    s->services = (ServiceActionContext){.walkers = v->walkers, .buildings = v->buildings,
        .currentWalker = s->walkerCycle.currentWalker, .viewOrientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .imageGroups = groups, .user = s,
        .roam = ServiceRoam};
    {
        const uint8_t *climate = Native(s, SceneNativeSavedDifficulty, 1); /* 0x00784CB0 */
        const int16_t *predator = Native(s, SceneNativePredatorKind, 2);
        const uint8_t *formations = Native(s, SceneNativeFormations, 50u * 144u);

        if (climate != NULL && predator != NULL && formations != NULL) {
            s->animalTerrain = (EditorTerrainKindContext){.modeAllowed = preyTerrain,
                .defaultAllowed = predatorTerrain, .scene = climate,
                .alternateIndex = predator, .ruleMode = &s->host->editorFlag605a3c};
            s->landRouting.terrainKind = &s->animalTerrain;
            s->animalCandidate = (AnimalCandidateContext){&s->landRouting, animalSpots,
                v->walkerIds, climate, predator,
                (const uint8_t *)(const void *)&((const HostAnimalTerrainRow *)(const void *)preyTerrain)->amphibious,
                (const uint8_t *)(const void *)&((const HostAnimalTerrainRow *)(const void *)predatorTerrain)->amphibious};
            s->animalNeighbor = (AnimalNeighborLive){&s->landRouting, AnimalDivideFault};
            s->animalSearch = (MapRingActorSearchContext){v->terrain, v->walkerIds, v->walkers,
                &s->g.searchTile, geometry->gridStart, geometry->width, geometry->height};
            s->herdReact = (HerdActionLive){.walkers = v->walkers,
                .slotWalkers = s->ferry.slotWalkers, .search = &s->animalSearch,
                .approachKinds = herdApproachKinds, .herdKinds = herdPredatorKinds,
                .searchResultY = &s->g.animalResultY, .random = s->host->gameRandomGenerator,
                .crtRandom = s->random, .user = s, .milliseconds = HerdMilliseconds,
                .findMeetingTile = HerdMeetingTile};
            s->herd = (HerdAnimalContext){.walkers = v->walkers, .buildings = v->buildings,
                .currentWalker = s->walkerCycle.currentWalker,
                .properties = s->walkerContact.properties,
                .players = (uint8_t *)(void *)v->players, .currentPlayer = s->tick.currentPlayer,
                .formations = formations, .viewOrientation = surface->orientation,
                .imageDirection = &s->g.walkerDirection, .imageGroups = groups,
                .random = s->host->gameRandomGenerator, .slotWalkers = s->ferry.slotWalkers,
                .speed = &s->walkerSpeed, .candidate = &s->animalCandidate, .user = s,
                .melee = WalkerMelee, .react = HerdReact, .dieSound = HerdDieSound};
            s->bird = (BirdLive){.userData = s, .corpseTick = GathererWait,
                .melee = WalkerMelee, .move = GathererMove, .detachSlot = WalkerDetachSlot,
                .react = HerdReact, .die = HerdDieSound, .findSpot = BirdSpot,
                .currentWalker = s->walkerCycle.currentWalker,
                .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
                .players = (uint8_t *)(void *)v->players, .orientation = surface->orientation,
                .imageDirection = &s->g.walkerDirection,
                .walkerTypeStats = (const int32_t *)(const void *)
                    ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
                .imageGroups = groups, .spotOffsets = s->animalCandidate.offsets,
                .random = s->host->gameRandomGenerator, .formations = formations,
                .buildings = v->buildings, .walkers = v->walkers};
            walkerActions[68] = BirdAction;
            s->locust = (LocustLive){.userData = s, .corpseTick = GathererWait,
                .routeStart = WalkerRouteStart, .move = GathererMove,
                .detachSlot = WalkerDetachSlot, .currentWalker = s->walkerCycle.currentWalker,
                .locustCountdown = Native(s, SceneNativeLocustCountdown, 4),
                .mapWidth = &s->g.mapWidth,
                .walkerTypeStats = (const int32_t *)(const void *)
                    ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
                .imageGroups = groups, .random = s->host->gameRandomGenerator,
                .buildings = v->buildings, .walkers = v->walkers};
            if (s->locust.locustCountdown != NULL) walkerActions[107] = HostLocustAction;
            walkerActions[69] = OstrichAction;
            walkerActions[70] = AntelopeAction;
            BindPredators(s, groups, formations, surface);
        }
    }
    BindSoldiers(s, groups);
    BindGatherers(s, groups);
    BindCriminals(s, groups);
    BindHunters(s, groups);
    BindNaval(s, groups);
    BindMisc(s, groups);
    BindLaw(s, groups);
    BindSleds(s, groups);
    BindGuildBuilders(s, groups);
    BindFerry(s, groups);
    BindCart(s, groups);
    BindCrossRoamers(s, groups);
    BindFireman(s, groups);
    walkerActions[5] = ServiceAction;
    walkerActions[87] = WaterCarrierAction;
    walkerActions[28] = SchoolchildAction;
    walkerActions[35] = WorkerAction;
    walkerActions[65] = SeagullsAction;
}

/* Fort placement (0x0047xxxx construction add-to-map) creates a legion and
   its saved soldiers; the construction owner passes its own user data. */
static WindowsSimulation *constructionOwner;

static int32_t ConstructionLegionCreate(void *data, int32_t building) /* 0x004B6E10 */
{
    WindowsSimulation *s = constructionOwner;
    const uint32_t *started = Native(s, SceneNativeLegionStarts, 36u); /* three saved legions, stride 12 */
    FormationCreateLive c = {
        .formations = Native(s, SceneNativeFormations, 50u * 144u),
        .walkers = s->saved->view.walkers, .buildings = s->saved->view.buildings,
        .create = &s->walkerCreate,
        .legionCount = Native(s, SceneNativeLegionCount, 4),
        .lastLegionId = Native(s, SceneNativeLastLegionId, 4),
        .kind13Count = PLAYER_FIELD(s, kind13Formations),
        .highestFormationId = Native(s, SceneNativeHighestFormationId, 4),
        .reservedLegionId0 = started, .reservedLegionId1 = started + 3,
        .reservedLegionId2 = started + 6,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer};
    (void)data;
    return FormationCreateLegionLive(&c, building);
}

static void ConstructionLegionSoldiers(void *data, int32_t count, int32_t formation,
    int32_t x, int32_t y) /* 0x00472790 */
{
    WindowsSimulation *s = constructionOwner;
    FormationSpawnContext c = {
        .formations = Native(s, SceneNativeFormations, 50u * 144u),
        .buildings = s->saved->view.buildings, .walkers = s->saved->view.walkers,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .route = &s->legionRoute, .create = &s->walkerCreate, .counts = &s->soldierFormations};
    (void)data;
    FormationSpawnMembers(&c, count, formation, x, y);
}

static void ConstructionClearRect(void *data, int32_t building, int32_t x, int32_t y,
    int32_t width, int32_t height) /* 0x0047C2B0 */
{
    (void)data;
    MapClearBuildingRect(&constructionOwner->lifecycle, building, x, y, width, height);
}

static void BindWalkers(WindowsSimulation *s)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    RoutingSearchState *search = MissionSceneRouteSearch(s->scene);
    uint8_t *routeBytes = Native(s, SceneNativeRouteBytes, 500000);
    int16_t *river = Native(s, SceneNativeRiverEntry, 4);

    /* Melee damage (state 19) also needs sound, random and formations; migrants
       never carry that state. */
    s->walkerContact = (WalkerContactContext){.walkers = v->walkers,
        .properties = (const WalkerTypeProperties *)(const void *)s->host->figureModels,
        .buildings = v->buildings,
        .players = (WalkerContactPlayerRecord *)(void *)
            &v->players->walkerContactCounter, /* 0x00EA5C88 */
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .formations = Native(s, SceneNativeFormations, 50u * 144u),
        .formationCounts = &s->soldierFormations, .sound = &s->walkerSound,
        .random = s->random, .gridHeads = v->walkerIds, .adjacentGridOffsets = walkerSteps};
    s->walkerMotion = (WalkerMotionContext){.tileChain = &s->tileChain,
        .terrain = v->terrain, .bridgeSprites = v->buildingDamageGrid, /* 0x00ADC36C */
        .tileGridBaseOffset = &geometry->gridStart, .contact = &s->walkerContact};
    s->secondaryRoad = (SecondaryRoadContext){&s->landRouting,
        (const int8_t *)(const void *)routing->walls}; /* 0x00EBAB20 */
    s->routePaths = (RoutePathBindings){.distance = search->distance,
        .origin = &geometry->gridStart, .source = &s->g.routeSource, .neighbors = walkerSteps,
        .reversePath = s->g.reversePath, .routes = (uint8_t (*)[500])(void *)routeBytes,
        .terrain = v->terrain,
        .randomState = &s->host->gameRandomGenerator.values->random1_7Bit,
        .tileRandom = v->random};
    s->routeBacktrack = (RouteBacktrackContext){.distance = search->distance,
        .source = &s->g.routeSource, .origin = &geometry->gridStart,
        .directionSteps = walkerSteps, .scratch = s->g.reversePath,
        .routes = (uint8_t (*)[500])(void *)routeBytes};
    s->routeDestination = (RouteDestinationLive){.walkers = v->walkers,
        .routeOwners = s->ferry.slotWalkers,
        .suppressFlood = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
        .floodX = river, .floodY = river != NULL ? river + 1 : NULL,
        .animal = &s->landRouting, .water = &s->waterRouting, .user = s,
        .citizen = reachCitizen, .secondaryRoad = reachSecondary, .landRoad = reachRoad,
        .landExcludeThree = reachExcludeThree, .landRoadOrFive = reachRoadOrFive,
        .landExtended = reachExtended, .landExtendedExcludeThree = reachExtendedThree,
        .landOpenTerrain = reachOpen, .unrestricted = reachAny, .landCostSix = reachCostSix,
        .waterEight = PathWaterEight, .landPath = PathLand, .waterPath = PathWater,
        .directionalPath = PathDirectional, .legion = &s->legionRoute};
    s->legionRoute = (NativeOrderRouteContext){search, &s->fighting};
    s->routeDirection = (WalkerRouteDirectionContext){v->walkers, s->ferry.slotWalkers,
        routeBytes};
    s->terrainCheck = (TerrainCheckLive){.walkers = v->walkers, .buildings = v->buildings,
        .directionOffsets = walkerSteps, .buildingIds = v->buildingIds, .terrain = v->terrain,
        .boatRoutes = (const int8_t *)(const void *)routing->water,
        .militaryRoutes = (const int8_t *)(const void *)routing->noncitizen,
        .restrictedRoutes = (const int8_t *)(const void *)routing->walls,
        .landRoutes = (const int8_t *)(const void *)routing->citizen,
        .tick = (const uint8_t *)(const void *)s->tick.tick, .mapOrigin = &geometry->gridStart,
        .mode = &s->g.walkerMoveMode, .user = s, .heat = WalkerHeat, .nearest = WalkerNearest,
        .detachTile = WalkerDetachTile, .attachTile = TickAttach,
        .detachSlot = WalkerDetachSlot, .findFerry = WalkerFindFerry,
        .queueFull = WalkerQueueFull, .queuePush = WalkerQueuePush,
        .routeStep = WalkerRouteStep, .moveNext = WalkerMoveNext};
    /* Migrants take the default branch of 0x004BAA10: only the visit channel. */
    s->walkerService = (WalkerServiceDispatch){.walkers = v->walkers,
        .buildings = v->buildings, .serviceChannels = walkerServiceChannels,
        .serviceGrid = v->serviceVisits,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer};
    s->routeTick = (WalkerRouteTickLive){.walkers = v->walkers,
        .movement = WalkerMovement(v->walkers),
        .movementScratch = (uint32_t *)(void *)&s->g.walkerMoveMode,
        .motion = &s->walkerMotion, .user = s, .prepare = WalkerPrepare,
        .routeStart = WalkerRouteStart, .routeStep = WalkerRouteStep,
        .routeDirection = WalkerRouteCheck};
    s->walkerSpeed = (SpeedScheduleContext){v->walkers, s, WalkerAdvance};
    s->migrants = (MigrantActionContext){.walkers = v->walkers,
        .currentWalker = s->walkerCycle.currentWalker, .buildings = v->buildings,
        .highestBuilding = s->lifecycle.highestBuildingId,
        .distanceX = &s->g.distanceX, .distanceY = &s->g.distanceY, .terrain = v->terrain,
        .waterTileByte = v->buildingDamageGrid, .properties = s->walkerContact.properties,
        .houseModels = s->host->houseModels,
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .viewOrientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .cartDirection = &s->g.walkerCartDirection,
        .sweepCountdown = surface->sweepCountdown, .sweepStart = surface->sweepStart,
        .housesFrozen = s->imageRefresh.housesFrozen,
        .imageGroups = (const int32_t (*)[2])(const void *)&s->host->spriteTags[0].imageIndex,
        .road = MissionSceneAccessMap(s->scene),
        .slotWalkers = s->ferry.slotWalkers, .motion = &s->walkerMotion,
        .speed = &s->walkerSpeed, .user = s, .melee = WalkerMelee,
        .houseType = MigrantHouseType, .populationChange = MigrantPopulation,
        .addDisplaced = MigrantDisplaced};
    s->walkersOk = routeBytes != NULL && s->ferry.slotWalkers != NULL && s->ferry.queues != NULL
        && s->landRouting.searchCount != NULL;
    if (s->walkersOk) {
        walkerActions[1] = ImmigrantAction;
        walkerActions[2] = EmigrantAction;
        walkerActions[3] = HomelessAction;
        BindServices(s);
    }
    {
        ConstructionLoadOperations *ops = MissionSceneConstructionOperations(s->scene);
        const uint32_t *started = Native(s, SceneNativeLegionStarts, 36u);
        if (ops != NULL && started != NULL &&
                Native(s, SceneNativeFormations, 50u * 144u) != NULL &&
                Native(s, SceneNativeHighestFormationId, 4) != NULL) {
            constructionOwner = s;
            ops->legionCreate = ConstructionLegionCreate;
            ops->legionAddSoldiers = ConstructionLegionSoldiers;
            ops->clearBuildingRectangle = ConstructionClearRect;
        }
    }
}

static void BindNativeTick(WindowsSimulation *s)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    const MapBuildingUndo *undo = MissionSceneUndo(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    FloodWorld *world = MissionSceneFloodWorld(s->scene);
    uint8_t *manager = Native(s, SceneNativeEventManager, 0x48b6);
    const int32_t *current = (const int32_t *)(const void *)s->tick.currentPlayer;
    uint8_t *players = (uint8_t *)(void *)v->players;

    s->g.recedeTick = s->g.lastRecedeTick = -1;
    FloodSimulationInitializeScale(&s->g.floodYearScale);
    s->floodSearch = (MapWaterSearch){
        .water = (const int8_t *)(const void *)routing->water, .walkerIds = v->walkerIds,
        .origin = geometry->gridStart, .minimumX = surface->geometry->diamondXMin,
        .minimumY = surface->geometry->diamondYMin,
        .maximumX = surface->geometry->diamondXMax,
        .maximumY = surface->geometry->diamondYMax};
    s->floodEnd = (FloodEndContext){.world = world, .walkers = v->walkers,
        .floodDepth = (const int8_t *)(const void *)routing->water, .water = &s->floodSearch,
        .tileChain = &s->tileChain};
    s->floodTile = (FloodTileLiveContext){
        .terrain = v->terrain, .fertility = v->meadowValue, .footprint = v->properties,
        .nativeTileByte = v->buildingDamageGrid, .buildingIds = v->buildingIds,
        .buildings = v->buildings, .chain = &s->tileChain,
        .players = (FloodTilePlayer *)(void *)v->players, .currentPlayer = current,
        .mapOrigin = &geometry->gridStart, .adjacentTile = &s->g.adjacentTile,
        .adjacentFlags = s->g.adjacentFlags, .routing = routing, .surface = surface,
        .occupancy = MissionSceneOccupancy(s->scene), .numericUser = s,
        .fertilityX87 = FloodFertility};
    s->floodProcess = (FloodProcessOperations){.userData = s, .scale = &floodListScale,
        .divisor = &floodListDivisor, .scaledCount = FloodScaledCount,
        .processTile = FloodProcessTile};
    s->floodNumeric = (FloodSeasonNumeric){s, FloodFromInt, FloodFromDouble,
        FloodMultiply, FloodDivide, FloodSubtract, FloodCompare, FloodTruncate};
    s->floodBegin = (FloodSeasonContext){.world = world,
        .settings = &world->settings,
        .players = (const FloodPlayer *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .buildings = v->buildings,
        .random = &s->host->gameRandomGenerator, .crtRandom = s->random};
    s->floodSeason = (FloodSeasonLive){.world = world,
        .scenarioStartYear = Native(s, SceneNativeScenarioStartYear, 2),
        .year = (const int32_t *)(const void *)s->day.year,
        .month = (const int32_t *)(const void *)s->day.month,
        .day = (const int32_t *)(const void *)s->day.day, .tick = s->tick.tick,
        .yearScale = &s->g.floodYearScale,
        .recalculate = MissionSceneInitialize(s->scene)->healthRecomputeDistances,
        .recedeTick = &s->g.recedeTick, .lastRecedeTick = &s->g.lastRecedeTick,
        .processed = (int32_t *)(void *)MissionSceneUndo(s->scene)->available, .numeric = &s->floodNumeric, .user = s,
        .farmWarning = FloodFarmWarning, .beginFlood = FloodBegin,
        .endFlood = &s->floodEnd, .clearList = FloodClearList,
        .processList = FloodProcessList, .divideFault = FloodDivideFault};
    s->undoTimer = (UndoTickLive){.active = (int32_t *)(void *)undo->available,
        .enabled = &s->g.undoReady, .ticks = s->lifecycle.undoTicks,
        .kind = s->lifecycle.buildingTool, .count = (const int32_t *)(const void *)undo->count,
        .earthquake = manager != NULL ? &((ScenarioEventObject *)(void *)manager)->earthquakeDue :
            &s->g.zeroByte,
        .redraw = &s->host->graphics.redrawRequested, .snapshot = undo->backup, .ids = undo->ids,
        .buildings = v->buildings};
    for (int32_t i = 0; i < 256; ++i) {
        walkerActions[i] = i == 0 || i == 72 || i == 94 ? WalkerActionNone : WalkerActionUnbound;
    }
    s->walkerCycle = (WalkerUpdateCycleLiveState){.players = players, .currentPlayer = current,
        .walkers = v->walkers,
        .currentWalker = NativeOr(s, SceneNativeCurrentWalker, 4,
            &s->g.currentWalkerId),
        .activeCount = &s->g.activeWalkers,
        .profile = MissionSceneWalkerProfile(s->scene), .lifecycle = &s->lifecycle,
        .user = s, .actions = walkerActions};
    s->outcome = (MissionOutcomeLive){.players = players, .currentPlayer = current,
        .disabled = SCENARIO_CELL(s, kingdomFixed), .populationFailure = &s->g.populationFailure,
        .outcome = &s->g.outcome, .ratingEnabled = SCENARIO_CELL(s, ratingGoalEnabled),
        .ratingThreshold = SCENARIO_CELL(s, ratingGoals),
        .populationEnabled = SCENARIO_CELL(s, populationGoalEnabled),
        .populationThreshold = SCENARIO_CELL(s, populationGoal),
        .buildingCount = SCENARIO_CELL(s, houseGoal), .buildingKind = SCENARIO_CELL(s, houseLevel),
        .survivalMode = SCENARIO_CELL(s, survivalMode), .deadlineMode = SCENARIO_CELL(s, deadlineMode),
        .deadlineYear = Native(s, SceneNativeDeadlineYear, 4),
        .year = (const int32_t *)(const void *)s->day.year,
        .missionId = &s->host->settings.missionId,
        .advisorOverride = &s->host->settings.isCustomScenario,
        .tutorialMission = &outcomeTutorialMission,
        .tutorialRequired = s->tutorial.flags + 10, .tutorialCompleted = s->tutorial.flags + 11,
        .suppressOutcome = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
        .forceWin = &s->g.forceWin, .gameSpeedFlag = &s->g.autosaveDone,
        .windowId = &s->host->currentWindowId, .redraw = &s->host->graphics.redrawRequested,
        .constructionTool = &s->g.outcomeTool, .popup = (int32_t *)(void *)&s->g.eventPopup,
        .videoFlagA = &s->g.outcomeFlags[0], .videoFlagB = &s->g.outcomeFlags[1],
        .videoFlagC = &s->g.outcomeFlags[2], .videoMode = &s->g.outcomeVideo,
        .victoryAlternate = &s->g.victoryAlternate,
        .screenWidth = &s->host->graphics.screenWidth,
        .screenHeight = &s->host->graphics.screenHeight,
        .buildings = v->buildings, .tutorial = &s->tutorial, .messages = &s->messages.publish,
        .user = s, .resourcesComplete = OutcomeResources, .checkSlot = OutcomeSlot,
        .losePrepare = OutcomeLosePrepare, .timedTransition = OutcomeTransition,
        .clearVideo = OutcomeClearVideo, .startVideo = OutcomeVideo};
    s->nativeOps = (SimulationTickOperations){.userData = s,
        .reduceUndoTime = NativeUndo, .dispatchCitySimulation = NativeCity,
        .updateFloods = NativeFloods, .updateWalkers = NativeWalkers,
        .animateMonuments = NativeMonuments, .processEarthquakes = NativeEarthquakes,
        .checkCityVictory = NativeOutcome};
    s->nativeTick = (SimulationTickContext){
        .randomGenerator = &s->host->gameRandomGenerator,
        .animationCounters = &s->g.animation,
        .suppressFloodEvent = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
        .floodState = &world->state,
        .osirisFloodDestroysFarms = PLAYER_FIELD(s, osirisFloodDestroysFarms),
        .cityPlayerOneCountdown = &v->players[1].floodCityCountdown, /* 0x00EA89DC */
        .operations = &s->nativeOps};
}

static void FindHighestWalker(WindowsSimulation *s)
{
    const SavedSceneViews *v = &s->saved->view;
    s->g.highestWalker = 0;
    for (int32_t id = 1; id < WalkerRecordCount; ++id) {
        if (v->walkers[id].state != WalkerStateUnused) s->g.highestWalker = id;
    }
}

static void Bind(WindowsSimulation *s)
{
    const SavedSceneViews *v = &s->saved->view;
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    const MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    uint8_t *players = (uint8_t *)(void *)v->players;
    const uint32_t *currentPlayer = (const uint32_t *)(const void *)v->currentPlayer;

    s->g.mapWidth = geometry->width;
    s->g.mapHeight = geometry->height;
    s->lifecycle.buildings=(LifecycleBuilding *)(void *)v->buildings;
    s->lifecycle.highestBuildingId=Native(s,SceneNativeHighestBuilding,4);
    s->lifecycle.cities=(LifecycleCity *)(void *)v->players;
    s->lifecycle.currentPlayer=currentPlayer;
    s->lifecycle.roadAccess=MissionSceneRoadAccess(s->scene);
    MissionSceneBindMapLeaf(s->scene, &s->mapLeaf);
    /* The rotation 0x00409EB0 writes the bridge turn the bridge pass 0x0047FB70
       reads; neither is saved. */
    s->mapLeaf.bridgeTurn = &s->g.bridgeTurn;
    s->mapLeaf.cursor = &s->g.serviceCursor;
    s->lifecycle.terrain=surface->map;
    s->lifecycle.mapLeaf=&s->mapLeaf;
    s->lifecycle.wellList=Native(s,SceneNativeWellList,2);
    s->lifecycle.wellCount=NativeOr(s,SceneNativeWellCount,4,&s->g.wellCount);
    s->lifecycle.wellIndex=NativeOr(s,SceneNativeWellIndex,4,&s->g.wellIndex);
    s->desirabilityRings=(DesirabilityRingContext){
        .rings=surface->rings,.distanceGridOffsets=surface->distanceOffsets,
        .desirability=Native(s,SceneNativeDesirabilityGrid,1),.markCursor=&s->g.desirabilityMark,
        .gridStart=&geometry->gridStart,.mapWidth=&s->g.mapWidth,.mapHeight=&s->g.mapHeight};
    s->desirability=(DesirabilityRebuildContext){
        .rings=&s->desirabilityRings,.buildings=(const uint8_t *)(const void *)v->buildings,
        .highestBuilding=s->lifecycle.highestBuildingId,
        .models=(const uint8_t *)(const void *)s->host->buildingModels,
        .terrain=v->terrain,.footprint=Native(s,SceneNativeBuildingFootprints,1),
        .gridRowSkip=&geometry->gridBorder};
    {
        const BuildingImageProperty *properties =
            MissionSceneBuildingProperties(s->scene);
        ScenarioPlayerRuntime *city=&v->players[*currentPlayer];
        for (int32_t type = 0; type < BuildingModelRecordCount; ++type) {
            /* Native 0x005D06EC: DWORD +0x10 of each 0x005D06DC row. */
            memcpy(&s->laborTypes[type].category, properties[type].native0c + 4, 4);
            s->laborModels[type].workers = s->host->buildingModels[type].laborers;
        }
        s->labor=(CityLaborContext){
            .categories=city->laborCategories,
            .available=&city->laborAvailable,
            .employed=&city->laborEmployed,
            .freeWorkers=&city->laborFreeWorkers,
            .unemploymentRate=&city->unemploymentRate,
            .unfilled=&city->laborUnfilled,
            .weights=laborWeights,.typeCategories=s->laborTypes,.models=s->laborModels,
            .buildings=v->buildings,.highestBuildingId=s->lifecycle.highestBuildingId,
            .resourceFlags=city->resourcePermissions,
            .industry=MissionSceneFarmQuery(s->scene)};
    }
    FindHighestWalker(s);
    /* Walker creation and the fire spread borrow these, so they are bound first. */
    s->fireSpreadDirection=NativeOr(s,SceneNativeFireDirection,4,&s->g.fireSpreadDirection);
    s->random=MissionSceneRandom(s->scene);
    s->tileChain=(WalkerTileChainContext){v->walkers,v->walkerIds};
    s->walkerCreate=(WalkerCreateContext){
        .walkers=v->walkers,
        .ferryQueues=(const FerryQueueRecord *)Native(s,SceneNativeFerryQueues,
            50u*(uint32_t)sizeof(FerryQueueRecord)),
        .groupChildren=(const GroupChildrenRecord *)Native(s,SceneNativeGroupChildren,
            50u*(uint32_t)sizeof(GroupChildrenRecord)),
        .formations=(const FormationTotalsRecord *)Native(s,SceneNativeFormations,
            50u*(uint32_t)sizeof(FormationTotalsRecord)),
        .nameCounters=&s->nameCounters,
        .random=s->random,.tileChain=&s->tileChain,
        .traderRecords=Native(s,SceneNativeTraders,(uint32_t)sizeof(TraderRecord)),
        .nextTraderRecord=Native(s,SceneNativeTraderNext,4),
        .createdSequence=Native(s,SceneNativeWalkerSequence,4),
        .highestWalkerId=&s->g.highestWalker,
        .tileGridBaseOffset=geometry->gridStart};
    s->namesOk = 1;
    for (uint32_t i = 0; i < WalkerNameCounterCount; ++i) {
        s->nameSlots[i] = SavedSceneNativeSymbolElement(s->saved,
            SceneNativeWalkerNameCounters,i,4,4);
        if (s->nameSlots[i] == NULL) s->namesOk = 0;
    }
    MissionSceneBindInfoIndustryWorld(s->scene, &s->industryInfo, &s->food,
        &s->houseWater);
    s->farmGrowth=(FarmGrowthContext){.buildings=v->buildings,
        .maxProgress=MissionSceneProgram(s->scene)->farmProgressMax,
        .food=&s->food,.draw=NULL};
    s->production=(IndustryProductionContext){
        .buildings=(uint8_t *)(void *)v->buildings,.highestBuilding=s->lifecycle.highestBuildingId,
        .modelWorkers=(const uint8_t *)(const void *)&s->host->buildingModels[0].laborers,
        .players=players,.currentPlayer=currentPlayer};
    s->productionOps=(IndustryProductionOperations){.userData=s,
        .prepareFarms=ProductionPrepareFarms,.isFloodplainFarm=ProductionFloodplainFarm,
        .resourceBlocked=ProductionResourceBlocked,.productionPaused=ProductionPaused,
        .godGroup=ProductionGodGroup,.templeUpgradePresent=ProductionTempleUpgrade,
        .isFarm=ProductionIsFarm};
    {
        const RoadAccessMap *access = MissionSceneAccessMap(s->scene);
        s->criminals=(CriminalContext){
            .buildings=(uint8_t *)(void *)v->buildings,.walkers=(uint8_t *)(void *)v->walkers,
            .highestBuilding=s->lifecycle.highestBuildingId,
            /* 0x0070CDF8: the pottery need of house model 0. */
            .houseModels=(const uint8_t *)(const void *)&s->host->houseModels[0].pottery,
            .players=players,.currentPlayer=currentPlayer,
            .tick=NativeOr(s,SceneNativeCriminalTick,4,&s->g.criminalTick),
            /* 0x00E20768 is the selected text pointer; 0x00E38EA8 the mission id. */
            .scenario=(const uint8_t *const *)(const void *)&s->host->textSelection.current,
            .robberWarning=&s->host->settings.missionId,
            .resources=Native(s,SceneNativeResourceFlags,35u*4u),
            .roadX=access->resultX,.roadY=access->resultY,
            .user=s,.selectText=CriminalSelectText,.roadWithin=CriminalRoadWithin,
            .createWalker=CreateWalker};
    }
    s->elevation=s->saved->view.elevationGrid;
    {
        MapSurfaceContext *surfaceLive = MissionSceneSurface(s->scene);
        const MapBuildingUndo *undo = MissionSceneUndo(s->scene);
        s->tiles=(MapBuildingTilesContext){surfaceLive,
            (const SunTemplePartDefinition *)(const void *)
                &sunTempleParts[0].size, /* 0x00601DE0 */
            &s->g.tileRows,
            &s->g.tileColumns,s->saved->view.buildingTypeGrid,
            s->saved->view.buildingDamageGrid,
            s->saved->view.heatGrid};
        s->health=(HouseHealthContext){.buildings=v->buildings,
            .houseModels=s->host->houseModels,
            .players=(const ScenarioPlayerRuntime *)(const void *)v->players,
            .currentPlayer=currentPlayer,.difficulty=Native(s,SceneNativeSavedDifficulty,1),
            .random=s->host->gameRandomGenerator,
            .search={v->terrain,v->walkerIds,v->walkers,&s->g.searchTile,
                geometry->gridStart,geometry->width,geometry->height}};
        s->allocation=(BuildingAllocationContext){.surface=surfaceLive,
            .players=(const ScenarioPlayerRuntime *)(const void *)v->players,
            .houseModels=s->host->houseModels,.definitions=buildingAllocationDefinitions,
            .waterPatterns=MissionSceneAccessMap(s->scene)->perimeterOffsets, /* 0x005CC9E0 */
            .currentPlayer=currentPlayer,.rotation=(const uint32_t *)(const void *)&s->g.buildRotation,
            .nextSerial=Native(s,SceneNativeNextBuildingSerial,4),.highestId=Native(s,SceneNativeHighestBuilding,4),
            .ferryState=&s->g.ferryState,.firstFerry=&s->g.firstFerry,
            .undo={&s->g.undoReady,(const int32_t *)(const void *)undo->available, /* 0x00BC968C/94 */
                (const int32_t *)(const void *)undo->count,undo->ids},
            .repairQueue=NativeOr(s,SceneNativeRepairQueue,(uint32_t)sizeof s->g.repairQueue,s->g.repairQueue),
            .outputDebug=DebugOutput,.debugUserData=s,.health=&s->health,
            .warnings=&s->messages.warnings,.occupancy=MissionSceneOccupancy(s->scene)};
        s->merge=(HouseMergeContext){.buildings=(uint8_t *)(void *)v->buildings,
            .terrain=v->terrain,.buildingIds=v->buildingIds,.tileVariant=v->random,
            .gridStart=&geometry->gridStart,.expansionX=&s->g.expansionX,
            .expansionY=&s->g.expansionY,.expansionDelta=expansionDeltas,
            .tileOffsets=expansionTiles,.stockTotals=(const int32_t *)(const void *)s->g.stockTotals,
            .imageGroups=(const int32_t *)(const void *)&s->host->spriteTags[0].imageIndex, /* 0x00F55BB4 */
            .levelGroup=(const int32_t *)(const void *)houseImageInitialData.imageGroups,
            .levelOffset=(const int32_t *)(const void *)houseImageInitialData.mergedVariants,
            .currentPlayer=currentPlayer,.user=s,.collectStock=MergeCollect,
            .clearTiles=MergeClear,.placeSquare=MergePlace,.allocate=MergeAllocate,
            .refreshGardens=RefreshGardens,.routingUpdateCitizenRect=MergeCitizenRect,
            .routingUpdateNoncitizenRect=MergeNoncitizenRect};
        s->imageRefresh=(HouseImageRefreshContext){
            NativeOr(s,SceneNativeHousesFrozen,4,&s->g.housesFrozen),
            NativeOr(s,SceneNativeHouseCursor,4,&s->g.houseCursor),v->buildings,surfaceLive,
            &houseImageInitialData};
        s->economy=(HouseEconomyContext){
            (HouseEconomyRecord *)(void *)v->buildings,s->host->houseModels,
            v->players,currentPlayer,
            MissionSceneFoodCount(s->scene),MissionSceneFoodIds(s->scene),
            NativeOr(s,SceneNativeNegativeInfluence,4,&s->g.negativeInfluence)};
        s->consumption=(HouseConsumptionContext){
            (HouseEconomyRecord *)(void *)v->buildings,s->host->houseModels,Native(s,SceneNativeDay,4)};
        s->lifecycle.houseCursor=NativeOr(s,SceneNativeHouseCursor,4,&s->g.houseCursor);
        s->lifecycle.houseTickScratch=NativeOr(s,SceneNativeHouseTickScratch,4,&s->g.houseStatus);
        s->lifecycle.routingDirty=NativeOr(s,SceneNativeRoutingDirty,4,&s->g.routingDirty);
        s->lifecycle.gameDay=Native(s,SceneNativeDay,4); /* s->day is bound below */
        s->lifecycle.evolveByType=houseEvolveByType;
        s->lifecycle.evolveUserData=&s->evolve;
        s->lifecycle.expansion=(HouseExpansionRecord *)(void *)v->buildings;
        s->lifecycle.grids.buildingIds=v->buildingIds;
        s->lifecycle.grids.gridStart=&geometry->gridStart;
        s->lifecycle.gridWidth=geometry->width;
        s->lifecycle.gridHeight=geometry->height;
        s->lifecycle.gridBorder=geometry->gridBorder;
        s->lifecycle.repairAttempts=Native(s,SceneNativeRepairAttempts,4);
        s->lifecycle.repairFailures=Native(s,SceneNativeRepairFailures,4);
        s->lifecycle.consumption=&s->consumption;
        s->lifecycle.routing=MissionSceneRouting(s->scene);
        {
            LifecycleContext *l = &s->lifecycle;
            LifecycleGrids *grid = &l->grids;
            ConstructionLoadContext *load = MissionSceneConstruction(s->scene);
            ScenarioPlayerRuntime *bank = &v->players[*currentPlayer];
            if (load->buildingTiles == NULL) load->buildingTiles = &s->tiles;
            s->ferry=(FerryContext){v->buildings,v->walkers,Native(s,SceneNativeSlotWalkers,2),
                Native(s,SceneNativeFerryQueues,50u*(uint32_t)sizeof(FerryQueueRecord)),NULL};
            {
                SceneRouting *routing=MissionSceneRouting(s->scene);
                RoutingSearchState *search=MissionSceneRouteSearch(s->scene);
                const RoadAccessContext *road=MissionSceneRoadAccess(s->scene);
                uint8_t *routeBytes=Native(s,SceneNativeRouteBytes,500000);
                if(road!=NULL&&search!=NULL&&routeBytes!=NULL) {
                    s->ferryMap=(FerryMapContext){
                        .origin=(const uint32_t *)(const void *)&geometry->gridStart,
                        .orientation=(const uint32_t *)(const void *)v->cityOrientation,
                        .terrain=v->terrain,.waterCost=routing->water,.tileRandom=v->random,
                        .landRouting=routing->citizen,
                        .shorePatterns=constructionFootprintTables.waterSize2,
                        .cornerOffsets=(const int32_t *)(const void *)
                            constructionFootprintTables.offsetsSize2,
                        .ringOffsets=road->ringOffsets,
                        .ringXy=(const int32_t (*)[2])(const void *)road->ringXy,
                        .directionOffsets=lifecycleNeighbourOffsets,
                        .currentTile=surfaceLive->currentTile,
                        .adjacentFlags=surfaceLive->adjacent,
                        .resultX=surfaceLive->areaX,.resultY=surfaceLive->areaY,
                        .distances=(uint32_t *)(void *)search->distance,
                        .queue=(uint32_t *)(void *)search->queueItems,
                        .activeTile=(uint32_t *)(void *)&s->g.routeSource,
                        .queueHead=(uint32_t *)(void *)&s->g.routeHead,
                        .queueTail=(uint32_t *)(void *)&s->g.routeTail,
                        .randomSecond7=&s->host->gameRandomGenerator.values->random1_7Bit,
                        .temporaryPath=s->g.reversePath,.routeSlots=routeBytes};
                    s->ferry.map=&s->ferryMap;
                }
                /* Route rebuilds 0x00517370 update and release ferry landings 0x004A36B0. */
                FerryBindSceneRouting(routing,&s->ferry);
            }
            s->roads=(RouteTilePlacementContext){surfaceLive,
                &surfaceLive->geometry->diamondXMin,  /* 0x00BCA2E8/EC */
                &surfaceLive->geometry->diamondYMin,&s->g.roadsPlaced};
            /* Only the gatehouse parts and routing members are read by the
               venue/gatehouse removal children (0x004BFEE0 family). */
            s->undoCommit.gatehouseParts=templeImageTables.gateParts; /* 0x005DF818 */
            s->undoCommit.routing=MissionSceneRouting(s->scene);
            s->undoLive.load=load;
            s->undoLive.commit=&s->undoCommit;
            s->undoLive.roads=&s->roads;
            s->undoLive.pavedRefreshPending=NativeOr(s,SceneNativePavedRefresh,4,&s->g.pavedRefreshPending);
            s->undoLive.redraw=&s->host->graphics.redrawRequested;
            /* Player records 0x00EA1870: only the saved ones have cells. */
            for (uint32_t i = 0; i < 8u; ++i) {
                ScenarioPlayerRuntime *const p = s->saved->view.players != NULL &&
                    i < SavedPlayerRecords ? &s->saved->view.players[i] : NULL;
                s->undoExtras[i] = p == NULL ? (CityUndoPlayerExtras){0} :
                    (CityUndoPlayerExtras){
                    .festivalX = &p->festivalSquareX,
                    .festivalY = &p->festivalSquareY,
                    .recruiterPlaced = &p->recruiterPlaced,
                    .sphinxStageBeforeDelete = &p->sphinxStageBeforeDelete,
                    .templeComplexUpgrades = &p->templeComplexUpgrades,
                    .templeGodBonus = &p->templeGodBonus};
            }
            s->undoLive.playerExtras=s->undoExtras;
            s->undoLive.support=MissionSceneConstructionSupport(s->scene);
            l->walkers=(LifecycleWalker *)(void *)v->walkers;
            l->currentWalkerId=NativeOr(s,SceneNativeCurrentWalker,4,&s->g.currentWalkerId); /* not saved */
            l->formations=Native(s,SceneNativeFormations,
                50u*(uint32_t)sizeof(FormationTotalsRecord));
            l->legionCount=Native(s,SceneNativeLegionCount,4);
            l->lastLegionId=Native(s,SceneNativeLastLegionId,4);
            l->kind13Count=(int32_t *)(void *)&bank->kind13Formations; /* 0x00EA5F08 */
            l->dockQueues=Native(s,SceneNativeDockQueues,4);
            l->routes=Native(s,SceneNativeRouteState,
                (uint32_t)sizeof(LifecycleRoute));
            l->boatSlots=Native(s,SceneNativeGroupChildren,4);
            l->storageSlots=Native(s,SceneNativeStorageSlots,4);
            l->ferrySlots=Native(s,SceneNativeFerryQueues,4);
            l->industry=MissionSceneFarmQuery(s->scene);
            l->slotWalkers=Native(s,SceneNativeSlotWalkers,2);
            l->tileChain=&s->tileChain;
            l->repairQueue=s->allocation.repairQueue;
            l->monumentAssets=MissionSceneMonumentAssets(s->scene);
            l->surface=surfaceLive;
            l->ferry=&s->ferry;
            l->undo=&s->undoLive;
            l->tiles=&s->tiles;
            BindMonumentTiles(s);
            grid->terrain=v->terrain; grid->footprint=v->properties; grid->edge=v->edges;
            grid->images=v->images; grid->buildingTypes=v->buildingTypeGrid;
            grid->gridA9cc1c=(int16_t *)(void *)s->saved->view.heatGrid;
            grid->gridAdc36c=v->buildingDamageGrid;
            grid->gridAe8e7c=v->canalWater; grid->random=v->random;
            grid->landImageBase=&s->host->spriteTags[500].imageIndex; /* 0x00F56B54 */
            grid->cornerOffsets=lifecycleCornerOffsets;
            grid->mask=lifecycleMonumentMask;
            l->randomPool=s->host->gameRandomGenerator.pool;          /* 0x00D3B1C8 */
            l->randomPoolIndex=s->host->gameRandomGenerator.poolIndex; /* 0x00D3B1C4 */
            l->dockCount=NativeOr(s,SceneNativeDockCount,4,&s->g.dockCount);
            l->obeliskState=NativeOr(s,SceneNativeObeliskState,4,&s->g.obeliskState);
            l->buildingTool=NativeOr(s,SceneNativeBuildingTool,4,&s->g.buildingTool);
            l->buildingToolPending=(int32_t *)(void *)MissionSceneUndo(s->scene)->available; /* 0x00BC9694 */
            l->floodRevalidation=NativeOr(s,SceneNativeFloodRevalidation,1,&s->g.floodRevalidation);
            l->placementCursor=NativeOr(s,SceneNativePlacementCursor,4,&s->g.placementCursor);
            l->undoCursor=NativeOr(s,SceneNativeUndoCursor,4,&s->g.undoCursor);
            l->undoTicks=NativeOr(s,SceneNativeUndoTicks,4,&s->g.undoTicks);
            l->undoReady=&s->g.undoReady;
            l->redrawRequested=&s->host->graphics.redrawRequested;
            l->allocation=&s->allocation;
            l->random=&s->host->gameRandomGenerator;
            l->models=s->host->buildingModels;
            l->sound=&s->messages.sound;
            l->soundOperations=&s->messages.soundOperations;
            l->tutorial=&s->tutorial;
            l->messages=&s->messages.publish;
            l->walkerCreate=&s->walkerCreate;
            l->viewOrientation=surfaceLive->orientation;
            l->complexParts=lifecycleComplexParts;
            l->partRects=lifecyclePartRects;
            l->squareOffsets=lifecycleSquareOffsets;
            l->tileRows=(const LifecycleTileRow *)(const void *)surfaceLive->footprints;
            l->mapWidth=&s->g.mapWidth; l->mapHeight=&s->g.mapHeight;
            l->tilesOutOfRange=NativeOr(s,SceneNativeTilesOutOfRange,4,&s->g.tilesOutOfRange);
            l->rubbleImageBase=&s->host->spriteTags[533].imageIndex;      /* 0x00F56C5C */
            l->houseRubbleImageBase=&s->host->spriteTags[532].imageIndex; /* 0x00F56C54 */
            l->clearedImageBase=&s->host->spriteTags[531].imageIndex;     /* 0x00F56C4C */
            l->neighbourOffsets=lifecycleNeighbourOffsets;
            l->spreadDirection=(const int32_t *)(const void *)s->fireSpreadDirection;
            l->burningList=Native(s,SceneNativeBurningList,2);
            l->burningCount=NativeOr(s,SceneNativeBurningCount,4,&s->g.burningCount);
            l->burningTotal=Native(s,SceneNativeBurningTotal,4);
            l->burningScratch=Native(s,SceneNativeBurningScratch,4);
            l->dustCenter=lifecycleDustCenter;
            l->dustPixel=lifecycleDustPixel;
            l->dustOffsets=lifecycleDustOffsets;
            l->dustFlags=lifecycleDustFlags;
            l->housesFrozen=s->imageRefresh.housesFrozen; /* 0x00978D70 */
            l->difficulty=Native(s,SceneNativeSavedDifficulty,1);
            l->gameTick=(const int32_t *)(const void *)&s->host->gameInput->mouse.currentTime;
            l->lastFireMessageTick=NativeOr(s,SceneNativeLastFireTick,4,&s->g.lastFireTick);
            l->lastCollapseMessageTick=NativeOr(s,SceneNativeLastCollapseTick,4,&s->g.lastCollapseTick);
            l->messageFlag=NativeOr(s,SceneNativeFireMessageFlag,4,&s->g.fireMessageFlag);
            l->fireMessageCooldown=&s->g.eventCounters[1];     /* 0x00E95128 */
            l->collapseMessageCooldown=&s->g.eventCounters[2]; /* 0x00E9512C */
            l->fireCount=NativeOr(s,SceneNativeFireCount,4,&s->g.fireCount);
            l->collapseCount=NativeOr(s,SceneNativeCollapseCount,4,&s->g.collapseCount);
        }
        s->evolve=(HouseEvolveContext){.buildings=(uint8_t *)(void *)v->buildings,
            .houseId=s->imageRefresh.houseId,
            .status=NativeOr(s,SceneNativeHouseTickScratch,4,&s->g.houseStatus),
            .routingDirty=NativeOr(s,SceneNativeRoutingDirty,4,&s->g.routingDirty),.user=s,
            .tryMerge=EvolveMerge,.refreshImage=EvolveRefresh,
            .checkDesirability=EvolveDesirability,.checkRequirements=EvolveRequirements,
            .changeType=EvolveChange,.canExpand=EvolveCanExpand,
            .splitNeighbours=EvolveSplitNeighbours,.collectStock=MergeCollect,
            .expand2x2=EvolveExpand2x2,.expand3x3=EvolveExpand3x3,
            .expand4x4=EvolveExpand4x4,.split2x2=EvolveSplit2x2,
            .shrink3x3=EvolveShrink3x3,.shrink4x4=EvolveShrink4x4,
            .refreshGardens=RefreshGardens};
    }
    {
        BuildMenuContext *menu = MissionSceneBuildMenuLive(s->scene);
        ScenarioPlayerRuntime *playerOne=&v->players[1];
        ScenarioPlayerRuntime *selected=&v->players[*currentPlayer];
        s->menuCounts=(TutorialMenuCountsContext){menu,
            NativeOr(s,SceneNativeMenuCounts,48,s->g.menuItemCounts)};
        s->tutorial=(TutorialCompletionContext){
            .flags=Native(s,SceneNativeTutorialFlags,26),.menuFlags=Native(s,SceneNativeMenuFlags,1),
            .missionId=&s->host->settings.missionId,
            .advisorOverride=&s->host->settings.isCustomScenario, /* 0x00E38EBC */
            .rules=MissionSceneProgram(s->scene)->menuTables->tutorialRules,
            .counts=&s->menuCounts,.messages=&s->messages.publish};
        s->tutorialMessages=(TutorialMissionMessagesContext){
            .completion=&s->tutorial,
            .allowedLegions=Native(s,SceneNativeAllowedLegions,6)};
        s->foodRequestedCity=(TempleWageBonusContext){v->buildings,
            (const uint16_t *)(const void *)&playerOne->templeComplexEnabled,
            &playerOne->templeComplexBuildingId};
        s->foodSelectedCity=(TempleWageBonusContext){v->buildings,
            (const uint16_t *)(const void *)&selected->templeComplexEnabled,
            &selected->templeComplexBuildingId};
        s->foodRate=(FoodRateContext){&s->foodRequestedCity,&s->foodSelectedCity};
        s->foodPlayerOne=(CityFoodContext){
            .buildings=v->buildings,.models=s->host->buildingModels,
            .buildingCount=s->lifecycle.highestBuildingId,
            .population=&playerOne->population,
            .editorActive=NativeOr(s,SceneNativeFoodEditor,4,&s->g.foodEditorActive),
            .stocks=(uint32_t *)(void *)playerOne->granaryFoodTotals,.totalStored=(uint32_t *)(void *)&playerOne->foodStoredTotal,.availableTypes=(uint32_t *)(void *)&playerOne->foodTypesAvailable,
            .months=(uint32_t *)(void *)&playerOne->foodMonths,.staffedGranaries=(uint32_t *)(void *)&playerOne->staffedGranaries,.under100=(uint32_t *)(void *)&playerOne->housesFoodUnder100,
            .under50=(uint32_t *)(void *)&playerOne->housesFoodUnder50,.under50WithFood=(uint32_t *)(void *)&playerOne->housesFoodUnder50WithFood,
            .monthlyNeed=&playerOne->foodMonthlyNeed,
            .road=s->lifecycle.roadAccess,.rate=&s->foodRate,.tutorial=&s->tutorial};
        s->warehouse=(WarehouseTradeContext){.buildings=v->buildings,
            .highestBuildingId=s->lifecycle.highestBuildingId,
            .cities=(WarehouseCity *)(void *)players,.currentPlayer=currentPlayer,
            .roadAccess=s->lifecycle.roadAccess,.tutorial=&s->tutorial};
        s->foodUpdate=(CityFoodUpdateContext){Native(s,SceneNativeFoodUpdateEditor,1),
            &s->foodPlayerOne,v->buildings,s->lifecycle.highestBuildingId,
            s->foodPlayerOne.editorActive};
    }
    s->unemployment=(UnemploymentContext){
        .cities=(UnemploymentCity *)(void *)v->players,.currentPlayer=currentPlayer,
        .labor=&s->labor,.scenarioStartYear=Native(s,SceneNativeScenarioStartYear,2),
        .currentYear=Native(s,SceneNativeCurrentYear,4),
        .workersMessageDelay=&s->g.eventCounters[8], /* 0x00E95144 */
        .messages=&s->messages.publish};
    s->migration.buildings=(MigrationHouse *)(void *)v->buildings;
    s->migration.highestBuildingId=s->lifecycle.highestBuildingId;
    s->migration.cities=(MigrationCity *)(void *)v->players;
    s->migration.currentPlayer=currentPlayer;
    s->migration.houseModels=s->host->houseModels;
    s->migration.houseIds=s->houseIds;
    s->migration.houseCount=&s->houseCount;
    s->migration.houseIndex=&s->houseIndex;
    s->migration.walkerCreate=&s->walkerCreate;
    s->migration.allocation=&s->allocation;
    s->migration.tiles=&s->tiles;
    s->migration.randomPool=s->host->gameRandomGenerator.pool;
    s->migration.randomPoolIndex=s->host->gameRandomGenerator.poolIndex;
    s->migration.birthRates=populationBirthRates;
    s->migration.deathRates=populationDeathRates;
    s->migration.populationMilestones=Native(s,
        SceneNativePopulationMilestones,9);
    s->migration.messages=&s->messages.publish;
    s->migration.warnings=&s->migrationWarnings;
    s->migrationWarnings=(HousingWarningContext){
        .editorActive=NativeOr(s,SceneNativeFoodEditor,4,
            &s->g.foodEditorActive),
        .scenarioMode=Native(s,SceneNativeScenarioMode,4),
        .currentPlayer=currentPlayer,.missionId=&s->host->settings.missionId,
        .cities=(const HousingWarningCity *)(const void *)v->players,
        .warnings=&s->messages.warnings};
    s->displaced=(DisplacedPopulationContext){
        .walkerCreate=&s->walkerCreate,
        .cities=(DisplacedPopulationCity *)(void *)v->players,
        .randomPool=s->host->gameRandomGenerator.pool,
        .randomPoolIndex=s->host->gameRandomGenerator.poolIndex,
        .mapOrigin=&geometry->gridStart};
    s->migration.displaced=&s->displaced;
    s->serviceDecay=(ServiceVisitDecayState){
        .grid=v->serviceVisits,.counter=&s->g.serviceDecayCounter,
        .rowCount=geometry->height,.rowOffsets=surface->rowStartOffset,
        .rowStart=surface->rowXStart,.rowEnd=surface->rowXEnd};
    s->yearlyImportsTotal=Native(s,SceneNativeYearImports,4);
    s->yearlyExportsTotal=Native(s,SceneNativeYearExports,4);
    {
        RoutingSearchState *search = MissionSceneRouteSearch(s->scene);
        SceneRouting *routing = MissionSceneRouting(s->scene);
        const int16_t *river = Native(s,SceneNativeRiverEntry,4);
        const int32_t *rates = Native(s,SceneNativeVegetationRates,16);
        s->waterRouting=(WaterRoutingContext){
            .routingTiles=routing->water,.distance=(uint32_t *)(void *)search->distance,
            .deferredVisits=s->g.deferredVisits,.queue=(uint32_t *)(void *)search->queueItems,
            .start=(uint32_t *)(void *)&s->g.routeSource,
            .queueHead=(uint32_t *)(void *)&s->g.routeHead,
            .queueTail=(uint32_t *)(void *)&s->g.routeTail,.origin=&geometry->gridStart};
        s->dockAccess=(DockAccessContext){
            .water=&s->waterRouting,.access=MissionSceneAccessMap(s->scene),
            .riverEntryX=river,.riverEntryY=river!=NULL?river+1:NULL,
            .buildings=v->buildings,.highestBuildingId=s->lifecycle.highestBuildingId};
        /* Only the walker list and tile heads are read by 0x0051AFF0. */
        s->fighting=(WaterTargetContext){.walkers=v->walkers,.buildings=v->buildings,
            .walkerHeads=v->walkerIds,.terrain=v->terrain};
        s->landRouting=(AnimalRoutingContext){
            .distance=search->distance,.queue=search->queueItems,
            .source=&s->g.routeSource,.queueTail=&s->g.routeTail,.queueHead=&s->g.routeHead,
            .searchCount=Native(s,SceneNativeRouteSearchCount,4),
            .weightedCount=&s->g.weightedRouteCount,
            .landRoutes=(const int8_t *)(const void *)routing->citizen,        /* 0x00EE0C50 */
            .citizenRoutes=(const int8_t *)(const void *)routing->noncitizen,  /* 0x00EC7630 */
            .buildingGrid=v->buildingIds,.gridOrigin=&geometry->gridStart,
            .fighting=&s->fighting,.mapWidth=&s->g.mapWidth,.mapHeight=&s->g.mapHeight,
            .cursor=&s->g.desirabilityMark,                                  /* 0x00BC9768 */
            .blocked=Native(s, SceneNativeDesirabilityGrid, 228u*228u),                           /* 0x00AC2D4C */
            .terrain=v->terrain};
        s->canals=(FloodCanalContext){
            .world=MissionSceneFloodWorld(s->scene),.buildings=v->buildings,
            .terrain=v->terrain,.tileImages=v->images,.buildingIds=v->buildingIds,
            .footprintFlags=v->properties,.visited=v->canalWater,
            .canalImageBase=(const int32_t *)(const void *)&s->host->spriteTags[506].imageIndex, /* 0x00F56B84 */
            .queue=s->g.canalQueue,.queueHead=&s->g.canalHead,.queueTail=&s->g.canalTail,
            .markCursor=&s->g.desirabilityMark,.neighborOffsets=canalNeighbors,
            .surface=MissionSceneSurface(s->scene),
            .footprintMap=&s->liftFootprint,.waterLift=&s->liftImage};
        s->liftPlacement=(ConstructionFootprintContext){
            .surface=MissionSceneSurface(s->scene),
            .rows=&s->g.tileRows,.columns=&s->g.tileColumns,
            .rawOrientation=&s->g.liftRawOrientation,
            .adjustedOrientation=&s->g.liftOrientation,
            .tables=&constructionFootprintTables};
        s->lifts=(WaterLiftContext){
            .terrain=v->terrain,.buildings=(uint8_t *)(void *)v->buildings,
            .highestBuilding=s->lifecycle.highestBuildingId,
            .workList=Native(s,SceneNativeWaterLiftList,8000),
            .workCount=&s->g.liftCount,.workCursor=&s->g.liftCursor,
            .liftsDisabled=Native(s,SceneNativeSweepCountdown,4),
            .liftOrientation=&s->g.liftOrientation,
            .frontOffsets=liftOffsets,.backOffsets=liftOffsets+4,
            .desirability=Native(s,SceneNativeDesirabilityGrid,1),
            .wellImage=(const int32_t *)(const void *)&s->host->spriteTags[292].imageIndex,      /* 0x00F564D4 */
            .fountainImage=(const int32_t *)(const void *)&s->host->spriteTags[338].imageIndex}; /* 0x00F56644 */
        s->liftOps=(WaterLiftOperations){.userData=s,
            .resetWaterTiles=LiftResetTiles,.liftHasSource=LiftHasSource,
            .liftStateChanged=LiftChanged,.refreshFloods=LiftFillCanals,
            .waterOrientation=LiftDetermineOrientation,.irrigateFrom=LiftIrrigate,
            .markTerrain=LiftMarkTerrain,.setBuildingImage=LiftPlaceImage};
        s->vegetation=(VegetationGrowthLive){
            .players=players,.currentPlayer=(const int32_t *)(const void *)currentPlayer,
            .rowCount=&s->g.mapHeight,.rowTile=surface->rowStartOffset,
            .rowBegin=surface->rowXStart,.rowEnd=surface->rowXEnd,
            .terrain=v->terrain,.growth=v->variationTag /* 0x00A43EAC */,.candidateTiles=s->g.candidateTiles,
            .waterFound=&s->g.vegetationFound[0],.waterPresent=&s->g.vegetationFound[1],
            .landFound=&s->g.vegetationFound[2],.landPresent=&s->g.vegetationFound[3],
            .landBase=rates,.waterBase=rates!=NULL?rates+1:NULL,
            .landExtra=rates!=NULL?rates+2:NULL,.waterExtra=rates!=NULL?rates+3:NULL,
            .buildings=v->buildings,.highestBuilding=s->lifecycle.highestBuildingId,
            .rng=s->host->gameRandomGenerator,.user=s,
            .setImage=VegetationImage,.route=VegetationRoute};
    }
    s->interestRate=Native(s,SceneNativeInterestRate,4);
    s->day = (DayTickContext){
        .day = Native(s, SceneNativeDay, 4), .totalDays = Native(s, SceneNativeTotalDays, 4),
        .month = Native(s, SceneNativeCurrentMonth, 4), .year = Native(s, SceneNativeCurrentYear, 4),
        .players = players, .currentPlayer = currentPlayer,
        .mapWidth = &s->g.mapWidth, .mapHeight = &s->g.mapHeight,
        .autosaveDone = &s->g.autosaveDone, .yearlyCounter = (int32_t *)(void *)MissionSceneUndo(s->scene)->available,
        .autosaveEnabled = &s->host->settings.monthlyAutosave, .autosaveFile = "last.sav",
        .tutorialA = Native(s, SceneNativeTutorialFlags, 1), .tutorialB = Native(s, SceneNativeTutorialSecond, 1),
        .tutorialC = Native(s, SceneNativeTutorialThird, 1), .eventPopup = &s->g.eventPopup};
    s->dayOps = (DayTickOperations){
        .userData = s, .step = DayStep, .refreshWater = DayRefreshWater,
        .updateRatings = DayRatings, .autosave = DayAutosave, .post = DayPost,
        .tutorialFlag = DayTutorial};
    s->tick = (TickPhaseContext){
        .tick = Native(s, SceneNativeTickCounter, 4), .players = players, .currentPlayer = currentPlayer,
        .phaseFlag = &s->g.phaseFlag,
        .soundCountdowns = {Native(s, SceneNativeLocustCountdown, 4), Native(s, SceneNativeSoundCountdownSecond, 4),
            Native(s, SceneNativeSoundCountdownThird, 4)},
        .lastWarning = &s->host->currentWindowId, .soundPlaying = &s->g.soundPlaying,
        .sweepCountdown = Native(s, SceneNativeSweepCountdown, 4), .sweepTotal = Native(s, SceneNativeSweepTotal, 4),
        .mapWidth = &s->g.mapWidth, .mapHeight = &s->g.mapHeight,
        .walkers = (const uint8_t *)(const void *)v->walkers, .redraw = &s->host->graphics.redrawRequested,
        .pyramidCountdown = Native(s, SceneNativePyramidCountdown, 4),
        .pyramidActive = (uint8_t *)&s->saved->pyramidSpeedupActive};
    s->tickOps = (TickPhaseOperations){
        .userData = s, .step = HostTickStep, .godsMood = TickGods, .armies = TickArmies,
        .buildingGroup = TickGroup, .closeSound = TickCloseSound,
        .refreshWater = DayRefreshWater, .refreshMarshland = TickMarsh,
        .attachWalker = TickAttach};
}

/* Lifecycle, fire and house-evolve pointers. Checked per tick so a missing
   native owner leaves only its own steps unbound. */
static int LifecycleBoundOk(const WindowsSimulation *s)
{
    return s->lifecycle.buildings && s->lifecycle.highestBuildingId && s->lifecycle.cities && s->lifecycle.currentPlayer && s->lifecycle.roadAccess && s->lifecycle.repairAttempts && s->lifecycle.repairFailures && s->lifecycle.currentWalkerId && s->lifecycle.formations && s->lifecycle.legionCount && s->lifecycle.lastLegionId && s->lifecycle.dockQueues && s->lifecycle.routes && s->lifecycle.boatSlots && s->lifecycle.storageSlots && s->lifecycle.ferrySlots && s->lifecycle.slotWalkers && s->ferry.queues && s->lifecycle.grids.gridAe8e7c && s->lifecycle.dockCount && s->lifecycle.obeliskState && s->lifecycle.burningList && s->lifecycle.burningCount && s->lifecycle.burningTotal && s->lifecycle.burningScratch && s->lifecycle.terrain && s->lifecycle.wellList;
}

static int HouseBoundOk(const WindowsSimulation *s)
{
    return s->lifecycle.repairAttempts && s->lifecycle.repairFailures && s->lifecycle.houseCursor
        && s->lifecycle.houseTickScratch && s->lifecycle.routingDirty && s->lifecycle.gameDay
        && s->lifecycle.evolveByType && s->lifecycle.expansion && s->lifecycle.consumption
        && s->lifecycle.grids.buildingIds && s->lifecycle.grids.gridStart && s->lifecycle.routing;
}

static int BoundOk(const WindowsSimulation *s)
{
    const DayTickContext *d = &s->day;
    const TickPhaseContext *t = &s->tick;
    return d->day && d->totalDays && d->month && d->year && d->players && d->currentPlayer && d->tutorialA && d->tutorialB && d->tutorialC && t->tick && t->soundCountdowns[0] && t->soundCountdowns[1] && t->soundCountdowns[2] && t->sweepCountdown && t->sweepTotal && t->walkers && t->pyramidCountdown && s->migration.buildings && s->migration.highestBuildingId && s->migration.cities && s->migration.currentPlayer && s->migration.houseModels && s->migration.houseIds && s->migration.houseCount && s->migration.houseIndex && s->serviceDecay.grid && s->serviceDecay.counter && s->serviceDecay.rowOffsets && s->serviceDecay.rowStart && s->serviceDecay.rowEnd && s->yearlyImportsTotal && s->yearlyExportsTotal && s->interestRate && s->walkerCreate.ferryQueues && s->walkerCreate.groupChildren && s->walkerCreate.formations && s->namesOk && s->criminals.resources && s->elevation && s->tiles.nativeA9010c && s->tiles.nativeAdc36c && s->tiles.nativeA9cc1c && s->health.difficulty && s->allocation.nextSerial && s->allocation.highestId && s->merge.tileVariant && s->tutorial.flags && s->tutorial.menuFlags && s->foodUpdate.enabled && s->walkerCreate.traderRecords && s->walkerCreate.nextTraderRecord && s->walkerCreate.createdSequence && s->unemployment.scenarioStartYear && s->unemployment.currentYear && s->desirabilityRings.desirability && s->desirability.footprint && s->desirabilityRings.rings && s->desirabilityRings.distanceGridOffsets && s->random && s->fireSpreadDirection;
}

static void SetSearchMap(MapRingActorSearchContext *search,
    const SavedGameGeometry *geometry)
{
    search->gridStart = geometry->gridStart;
    search->width = geometry->width;
    search->height = geometry->height;
}

/* The native routines read the map size 0x00BCA2D0..0x00BCA2DC directly; the
   copies below stand for those reads and follow each city that is read. */
void WindowsSimulationMapReady(WindowsSimulation *s)
{
    const SavedGameGeometry *geometry;
    const MapSurfaceContext *surface;
    RoutingSearchState *search;

    if (s == NULL) return;
    geometry = MissionSceneGeometry(s->scene);
    surface = MissionSceneSurface(s->scene);
    search = MissionSceneRouteSearch(s->scene);
    s->g.mapWidth = geometry->width;
    s->g.mapHeight = geometry->height;
    if (search != NULL) search->gridStart = geometry->gridStart;
    SetSearchMap(&s->animalSearch, geometry);
    SetSearchMap(&s->health.search, geometry);
    s->walkerCreate.tileGridBaseOffset = geometry->gridStart;
    s->lifecycle.gridWidth = geometry->width;
    s->lifecycle.gridHeight = geometry->height;
    s->lifecycle.gridBorder = geometry->gridBorder;
    s->serviceDecay.rowCount = geometry->height;
    s->floodSearch.origin = geometry->gridStart;
    s->floodSearch.minimumX = surface->geometry->diamondXMin;
    s->floodSearch.minimumY = surface->geometry->diamondYMin;
    s->floodSearch.maximumX = surface->geometry->diamondXMax;
    s->floodSearch.maximumY = surface->geometry->diamondYMax;
    s->genMap.origin = geometry->gridStart;
    s->genMap.width = geometry->width;
    s->genMap.height = geometry->height;
    s->houseWater.mapWidth = geometry->width;
    s->houseWater.mapHeight = geometry->height;
    s->houseWater.mapOrigin = geometry->gridStart;
    FindHighestWalker(s);
}

WindowsSimulation *WindowsSimulationCreate(WindowsStartupHost *host,
    MissionScene *scene)
{
    WindowsSimulation *s;

    if (host == NULL || scene == NULL || MissionSceneStorage(scene) == NULL) {
        return NULL;
    }
    s = calloc(1, sizeof *s);
    if (s == NULL) {
        return NULL;
    }
    s->host = host;
    s->scene = scene;
    s->saved = MissionSceneStorage(scene);
    s->g.currentEventIndex = -1;
    Bind(s);
    if (!BoundOk(s)) {
        free(s);
        return NULL;
    }
    BindNativeTick(s);
    BindWalkers(s);
    WindowsSimulationBindMissionRecords(s);
    return s;
}

/* ---- monuments kept from an earlier mission (0x00418BF0) ------------- */

static int32_t RecordCreateBuilding(void *data, int32_t player, int32_t type, int32_t x,
    int32_t y, int32_t a, int32_t b) /* 0x0046A400 */
{
    WindowsSimulation *s = data;
    if (s->allocation.surface == NULL) {
        WindowsDiagnosticLog("LostTomb: kept monument has no building allocation\n");
        return 0;
    }
    return BuildingAllocate(&s->allocation, (uint32_t)player, (uint32_t)type, x, y, a, b);
}

static void RecordPlaceBuilding(void *data, int32_t player, int32_t type, int32_t building,
    int32_t x, int32_t y, int32_t a, int32_t b, int32_t c) /* 0x00470990 */
{
    WindowsSimulation *s = data;
    ConstructionLoadContext *load = MissionSceneConstruction(s->scene);
    if (load == NULL || building <= 0) return;
    BuildingConstructionAddToMap(load, (uint32_t)player, type, building, x, y,
        a, (uint32_t)b, (uint32_t)c);
}

static void RecordCompleteMausoleum(void *data, int32_t building) /* 0x004DF2C0 */
{
    WindowsSimulation *s = data;
    const MausoleumUndoPartsBindings parts = {
        .buildings = (BuildingTypeRecord *)(void *)s->saved->view.buildings,
        .partDefinitions = (const uint8_t *)(const void *)s->monumentLaborer.mausoleumParts,
        .images = s->monumentImages != NULL ? &s->monumentImages->mausoleum : NULL};
    if (building <= 0 || parts.partDefinitions == NULL || parts.images == NULL) return;
    CityUndoResetMausoleumParts(&parts, building);
}

/* The receivers are the simulation's monument job objects, as the native
   thiscall objects 0x006FD5D8, 0x006DE548 and the royal tombs. */
static WindowsSimulation *RecordOwner(void *object)
{
    return object != NULL ? ((MonumentJobObject *)object)->self : NULL;
}

static void RecordCompleteLibrary(void *object, int32_t building) /* 0x0040D7F0 */
{
    WindowsSimulation *s = RecordOwner(object);
    if (s != NULL && building > 0 && s->monumentStage.buildings != NULL)
        LibrarySetCompleted(&s->monumentStage, object, building);
}

static void RecordCompleteLighthouse(void *object, int32_t building) /* 0x004E65A0 */
{
    WindowsSimulation *s = RecordOwner(object);
    if (s != NULL && building > 0 && s->monumentStage.buildings != NULL)
        LighthouseCompleteInstant(&s->monumentStage, object, building);
}

static void RecordCompleteRoyalTomb(void *object, int32_t building) /* 0x00547AD0 */
{
    WindowsSimulation *s = RecordOwner(object);
    if (s != NULL && building > 0 && s->monumentStage.buildings != NULL)
        RoyalTombSetCompleted(&s->monumentStage, object, building);
}

static void BindKingdomAccess(WindowsSimulation *s);

void WindowsSimulationBindMissionRecords(WindowsSimulation *s)
{
    BindKingdomAccess(s);
    MissionRecordApplyState *state = MissionSceneRecordApply(s->scene);
    MissionRecordApplyOperations *ops = MissionSceneRecordOperations(s->scene);
    if (state == NULL || ops == NULL) return;
    state->currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer;
    state->library = &s->complexJobs[2];
    state->lighthouse = &s->complexJobs[1];
    state->smallRoyalTomb = &s->tombJobs[0];
    state->mediumRoyalTomb = &s->tombJobs[1];
    state->largeRoyalTomb = &s->tombJobs[2];
    ops->createBuilding = RecordCreateBuilding;
    ops->placeBuilding = RecordPlaceBuilding;
    ops->completeMausoleum = RecordCompleteMausoleum;
    ops->completeLibrary = RecordCompleteLibrary;
    ops->completeLighthouse = RecordCompleteLighthouse;
    ops->completeRoyalTomb = RecordCompleteRoyalTomb;
    ops->cityUserData = s;
}

void WindowsSimulationBindFarmDraw(WindowsSimulation *s,
    const FarmTileDrawContext *draw)
{
    if (s != NULL) s->farmGrowth.draw = draw;
    if (s != NULL) s->undoLive.farms = draw;
}

int32_t WindowsSimulationBindMessages(WindowsSimulation *s,
    FileMediaRootContext *media, const FileDirectoryResetContext *directory,
    RichTextState *richText)
{
    WindowsCityMessageClock clock;

    if (s == NULL) return 0;
    clock = (WindowsCityMessageClock){s->day.year,
        (const uint32_t *)(const void *)s->day.month, &s->host->graphics.redrawRequested};
    s->messagesBound = WindowsCityMessagesBind(&s->messages, s->host, s->scene,
        &clock, media, directory, richText) != 0;
    return s->messagesBound;
}

void WindowsSimulationDestroy(WindowsSimulation *simulation)
{
    free(simulation);
}

void WindowsSimulationTick(WindowsSimulation *simulation)
{
    if (simulation != NULL) {
        SimulationTickRun(&simulation->nativeTick);
    }
}

uint64_t WindowsSimulationUnboundTickSteps(const WindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->unboundTick : 0;
}

uint64_t WindowsSimulationUnboundDaySteps(const WindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->unboundDay : 0;
}

uint32_t WindowsSimulationUnboundCallbacks(const WindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->unboundCallbacks : 0;
}

void WindowsSimulationDate(const WindowsSimulation *simulation, int32_t out[4])
{
    out[0] = simulation != NULL ? *simulation->tick.tick : 0;
    out[1] = simulation != NULL ? *simulation->day.day : 0;
    out[2] = simulation != NULL ? *simulation->day.month : 0;
    out[3] = simulation != NULL ? *simulation->day.year : 0;
}

static int32_t AmbientPixelToGrid(void *data, int32_t x, int32_t y, int32_t unused)
{
    WindowsSimulation *const s = data;
    const CityViewContext *view = MissionSceneView(s->scene);
    (void)unused; /* 0x00430960 never reads its third argument */
    return CityViewPixelsToGridOffset(view->state, view->projection,
        s->ambientHit, x, y);
}

static int32_t AmbientPan(void *data, int32_t width, int32_t x)
{
    (void)data;
    return WalkerSoundPanPosition(width, x);
}

/* Frame 0x004D6B60 at 0x004D6F73: on the city window, when rand() * 50 / 32768
   is 1, it plays one random tile sound 0x0053ACF0. 0x00430960 writes the
   shared mouse hit, and the sound shares the request 0x00E92DA8 and the
   sidebar cells with the walker sounds. */
void WindowsSimulationAmbientFrame(WindowsSimulation *s,
    CityPixelHit *mouseHit)
{
    const int32_t *buildingRows = NULL;
    const int32_t *terrainRows;
    WindowsStartupHost *h;
    if (s == NULL || s->random == NULL || mouseHit == NULL) return;
    if ((int32_t)(CrtRandomNext(s->random) * 50u) / 32768 != 1) return;
    h = s->host;
    terrainRows = WindowsGameInputAmbientSounds(h->gameInput, &buildingRows);
    WalkerSoundRefresh(s);
    if (terrainRows == NULL || s->walkerSound.cityView == NULL) return;
    s->ambientHit = mouseHit;
    s->ambient = (AmbientTileLive){.enabled = &h->sound.ready,
        .fullscreen = (const int32_t *)s->walkerSound.fullscreen,
        .fullscreenWidth = (const int32_t *)s->walkerSound.fullscreenWidth,
        .windowWidth = (const int32_t *)s->walkerSound.windowWidth,
        .height = &h->graphics.renderHeight, .volume = &h->settings.soundCityVolume,
        .ambientEnabled = &h->settings.soundCityEnabled,
        .buildingIds = s->saved->view.buildingIds, .terrain = s->saved->view.terrain,
        .buildings = s->saved->view.buildings,
        .terrainSamples = (const AmbientTerrainSampleRow *)(const void *)terrainRows,
        .buildingSamples = (const AmbientBuildingSampleRow *)(const void *)buildingRows,
        /* 0x00F54990, 0x00F549E0 and 0x00F549F4 are building rows 40, 44 and 45. */
        .templeSamples = {
            (const AmbientBuildingSampleRow *)(const void *)(buildingRows + 40 * 5),
            (const AmbientBuildingSampleRow *)(const void *)(buildingRows + 44 * 5),
            (const AmbientBuildingSampleRow *)(const void *)(buildingRows + 45 * 5)},
        .random = s->random, .request = &s->g.walkerSoundRequest,
        .device = &h->sound.state, .operations = &h->sound.deviceOperations,
        .user = s, .pixelToGrid = AmbientPixelToGrid, .panX87 = AmbientPan};
    AmbientTilePlayLive(&s->ambient);
}

FerryMapContext *WindowsSimulationFerryMap(WindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->ferry.map : NULL;
}

const TutorialCompletionContext *WindowsSimulationTutorialCompletion(
    const WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->tutorial.flags != NULL ? &simulation->tutorial : NULL;
}

const TutorialMissionMessagesContext *WindowsSimulationTutorialMessages(
    const WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->messagesBound &&
        simulation->tutorialMessages.completion != NULL &&
        simulation->tutorialMessages.allowedLegions != NULL ?
        &simulation->tutorialMessages : NULL;
}

const CityMessageQueueContext *WindowsSimulationMessageQueue(
    const WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->messagesBound ? &simulation->messages.queue : NULL;
}

const WalkerSoundContext *WindowsSimulationWalkerSound(
    const WindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->walkerSound : NULL;
}

const int32_t *WindowsSimulationCurrentYear(
    const WindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->day.year : NULL;
}

int32_t *WindowsSimulationMinimapDirty(WindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->g.phaseFlag : NULL;
}

/* 0x00409EB0 rotates the city view left or right by the rotate button half;
   the rebuild 0x0047D6E0 then refreshes the map, routing, rotated images and
   the sentries on wall tiles. Every cell is the shared live one: the saved
   city orientation 0x00E94E04, the view orientation 0x00BCA2E0, the bridge
   turn 0x00BC96C8, the undo flag 0x00BC9694 and the scan cells 0x00BC9768,
   0x00D3B4E4/0x00D3B4E0 the sentry repair 0x00497B90 also uses. */
CityRotationContext *WindowsSimulationCityRotation(
    WindowsSimulation *s)
{
    if (s == NULL || s->scene == NULL || s->saved == NULL || s->mapLeaf.bridgeTurn == NULL ||
        s->saved->view.cityOrientation == NULL || s->ferry.slotWalkers == NULL ||
        s->lifecycle.currentWalkerId == NULL) return NULL;
    CityWarningContext *const warning = WindowsSimulationCityWarnings(s);
    if (warning == NULL) return NULL;
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    s->rotationWalkers = (CityRotationWalkerContext){.tileChain = &s->tileChain,
        .buildings = s->saved->view.buildings, .slotWalkers = s->ferry.slotWalkers,
        .markedTiles = MissionSceneRouting(s->scene)->walls, /* 0x00EBAB20 */
        .origin = &g->gridStart, .width = &g->width, .height = &g->height,
        .currentWalker = (const volatile uint32_t *)(const void *)s->lifecycle.currentWalkerId,
        .searchTile = (int32_t *)(void *)&s->g.serviceCursor,
        .resultX = (int32_t *)(void *)&s->g.serviceColumn,
        .resultY = (int32_t *)(void *)&s->g.serviceRow};
    s->rotation = (CityRotationContext){.view = MissionSceneCityView(s->scene),
        .cityOrientation = s->saved->view.cityOrientation,
        .mapOrientation = MissionSceneMapOrientation(s->scene),
        .buttonParameter = (const volatile uint32_t *)(const void *)&s->host->buttonParameter,
        .bridgeTurn = (uint32_t *)(uintptr_t)s->mapLeaf.bridgeTurn,
        .undoAvailable = (uint32_t *)(void *)MissionSceneUndo(s->scene)->available,
        .redrawRequested = &s->host->graphics.redrawRequested,
        .resultX = (int32_t *)(void *)&s->g.serviceColumn,
        .resultY = (int32_t *)(void *)&s->g.serviceRow,
        .surface = MissionSceneSurface(s->scene), .mapLeaf = &s->mapLeaf,
        .rotatedBuildings = MissionSceneRotatedBuildings(s->scene),
        .routing = MissionSceneRouting(s->scene),
        .walkerRepair = &s->rotationWalkers, .warning = warning};
    return &s->rotation;
}

CityWarningContext *WindowsSimulationCityWarnings(
    WindowsSimulation *simulation)
{
    WindowsCityMessages *const messages =
        WindowsSimulationCityMessages(simulation);
    return messages != NULL ? &messages->warnings : NULL;
}

int32_t WindowsSimulationBindLegionOrders(WindowsSimulation *s,
    NativeLegionOrderContext *out)
{
    if (s == NULL || out == NULL || s->waterRouting.routingTiles == NULL ||
            s->fighting.walkers == NULL || s->walkerCycle.currentWalker == NULL) return 0;
    RoutingSearchState *const search = MissionSceneRouteSearch(s->scene);
    CityWarningContext *const warnings = WindowsSimulationCityWarnings(s);
    void *const formations = Native(s, SceneNativeFormations, 50u * 144u);
    int16_t *const slots = Native(s, SceneNativeSlotWalkers, 2);
    if (search == NULL || warnings == NULL || formations == NULL || slots == NULL) return 0;
    /* The search reads BCA2D8 natively; the line shares its distance, queue
       and source/head/tail scalars (NativeOrders.h contract). */
    search->gridStart = MissionSceneGeometry(s->scene)->gridStart;
    s->legionWater = s->waterRouting;
    s->legionWater.distance = (uint32_t *)(void *)search->distance;
    s->legionWater.queue = (uint32_t *)(void *)search->queueItems;
    s->legionWater.start = (uint32_t *)(void *)&search->sourceOffset;
    s->legionWater.queueHead = (uint32_t *)(void *)&search->queueHead;
    s->legionWater.queueTail = (uint32_t *)(void *)&search->queueTail;
    s->legionWater.origin = &search->gridStart;
    out->formations = (NativeLegionRecord *)formations;
    out->walkers = s->saved->view.walkers;
    out->slotWalkers = slots;
    out->route = (NativeOrderRouteContext){search, &s->fighting};
    out->line = (NativeOrderLineContext){&s->legionWater,
        (const volatile uint32_t *)s->saved->view.terrain};
    out->warnings = warnings;
    out->currentWalkerId = (const volatile uint32_t *)(const void *)s->walkerCycle.currentWalker;
    return 1;
}

/* The saved-game load 0x004D5100 clears the music cell 0x00F55B94 and
   rebuilds the repair queue through the allocation owner 0x0045B3E0. */
int32_t *WindowsSimulationSoundPlaying(
    WindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->g.soundPlaying : NULL;
}

BuildingAllocationContext *WindowsSimulationBuildingAllocation(
    WindowsSimulation *simulation)
{
    return simulation != NULL ? &simulation->allocation : NULL;
}

WindowsCityMessages *WindowsSimulationCityMessages(
    WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->messagesBound ? &simulation->messages : NULL;
}

CityUndoLiveContext *WindowsSimulationUndoLive(WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->undoLive.load != NULL ? &simulation->undoLive : NULL;
}

void WindowsSimulationBindUndoBackups(WindowsSimulation *s,
    const CityUndoLiveContext *backups)
{
    if (s == NULL) return;
    CityUndoLiveContext *const u = &s->undoLive;
    MissionRecordsState *const records = MissionSceneMissionRecords(s->scene);
    u->state = backups != NULL ? backups->state : NULL;
    u->maps = backups != NULL ? backups->maps : NULL;
    u->maintenance = backups != NULL ? backups->maintenance : NULL;
    u->pyramid = backups != NULL ? backups->pyramid : NULL;
    u->capture = backups != NULL ? backups->capture : NULL;
    u->storage = &s->cart.storage;                  /* 0x0045AFE0 */
    u->farms = s->farmGrowth.draw;                 /* 0x00488E60 */
    u->mausoleum = &MissionSceneMonumentImages(s->scene)->mausoleum; /* 0x004E0C80 */
    u->formations = Native(s, SceneNativeFormations,
        50u * (uint32_t)sizeof(CityUndoFormation)); /* 0x00BCB9C8 */
    u->finishedLegions = records == NULL ? NULL : /* 0x006FDCBC */
        (const ConstructionSavedLegion *)(const void *)records->finished.legions;
    u->startedLegions = records == NULL ? NULL : /* 0x006FDCE4 */
        (ConstructionSavedLegion *)(void *)records->started.legions;
    u->ferry = &s->ferry;
    /* Treasury and yearly construction cost of player records 0x00EA1870. */
    s->undoCommit.cities = (ConstructionCommitCity *)(void *)s->saved->view.players;
}

const ConstructionCommitContext *WindowsSimulationUndoCommit(
    const WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->undoCommit.routing != NULL ? &simulation->undoCommit : NULL;
}

void WindowsSimulationBindPlayerCells(WindowsSimulation *s,
    int32_t *constructionTool, const WindowsUnitSelectionCells *units)
{
    if (s == NULL || units == NULL) return;
    if (constructionTool != NULL) s->outcome.constructionTool = constructionTool;
    if (units->selectedTransport == NULL || units->selectedWarship == NULL) return;
    s->selectedTransport = s->transportShip.selectedTransport = units->selectedTransport;
    s->transportActive = s->transportShip.selectedTransportActive = units->transportActive;
    s->selectedWarship = s->warship.selectedWarship = units->selectedWarship;
    s->warshipActive = s->warship.selectedWarshipActive = units->warshipActive;
}

void WindowsSimulationBindConstruction(WindowsSimulation *s,
    WindowsSimulationConstruction *out)
{
    *out = (WindowsSimulationConstruction){
        .placementCost = (uint32_t *)(uintptr_t)s->lifecycle.placementCursor,
        .undoCursor = s->lifecycle.undoCursor, .undoTicks = s->lifecycle.undoTicks,
        .undoReady = s->lifecycle.undoReady,
        .undoTool = (int32_t *)(uintptr_t)s->lifecycle.buildingTool,
        .placedCount = &s->g.roadsPlaced,
        .tileRows = &s->g.tileRows, .tileColumns = &s->g.tileColumns,
        .rawOrientation = &s->g.liftRawOrientation,
        .adjustedOrientation = &s->g.liftOrientation,
        .routeStart = (uint32_t *)(void *)&s->g.routeSource,
        .routeHead = (uint32_t *)(void *)&s->g.routeHead,
        .routeTail = (uint32_t *)(void *)&s->g.routeTail,
        .routeCalls = Native(s, SceneNativeRouteSearchCount, 4),
        .routeMarks = s->g.deferredVisits,
        .rotation = (uint32_t *)(void *)&s->g.buildRotation,
        .dockCount = s->lifecycle.dockCount, .roads = &s->roads, .displaced = &s->displaced,
        .dockAccess = &s->dockAccess, .ferryQueues = s->ferry.queues,
        .invasionSearchFlag = &s->g.invasionSearchFlag,
        .currentEventIndex = &s->g.currentEventIndex,
        .scenarioStartYear = Native(s, SceneNativeScenarioStartYear, 2),
        .year = (const int32_t *)(const void *)s->day.year,
        .month = (const int32_t *)(const void *)s->day.month,
        .events = Native(s, SceneNativeEventManager, 0x48b6),
        .farmDraw = &s->farmGrowth.draw};
}

/* Fills every member of the 0x0040A160 context from the live simulation; returns 0 if a member has no owner. */
int32_t WindowsSimulationBindAdvisors(WindowsSimulation *simulation,
    AdvisorInitializeContext *out)
{
    WindowsSimulation *s = simulation;
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    if (s == NULL || s->saved == NULL || s->tick.currentPlayer == NULL || s->day.month == NULL
            || s->labor.categories == NULL || s->foodUpdate.enabled == NULL) {
        if (s != NULL) {
            char line[96];
            (void)snprintf(line, sizeof line, "LostTomb: advisor initialize base owners %d%d%d%d%d\n",
                s->saved != NULL, s->tick.currentPlayer != NULL, s->day.month != NULL,
                s->labor.categories != NULL, s->foodUpdate.enabled != NULL);
            WindowsDiagnosticLog(line);
        }
        return 0;
    }
    uint8_t *const manager = Native(s, SceneNativeEventManager, 0x48b6);
    SceneUi *const ui = MissionSceneUi(s->scene);
    s->advisorTaxes = TaxesContext(s);
    s->advisorFinance = BailoutFinance(s);
    /* 0x004E9500: input EA5DB0; courthouse EA5B98/EA5FBC, dentist EA5B94, health
       EA5BAC; education EA5B80/EA5B84, entertainment EA5B7C/EA5BF8, religion
       EA5BC0/EA5BC4/EA5BC8; outputs EA5C80/EA5C8C/EA5C94/EA5C98/EA5C90. */
    s->advisorReasons = (AdvisorReasonState){
        .sentimentLowMoodCause = PLAYER_FIELD(s, sentimentLowMoodCause),
        .noImmigrationCause = PLAYER_FIELD(s, noImmigrationCause),
        .healthDemand = PLAYER_FIELD(s, healthDemand),
        .educationDemand = PLAYER_FIELD(s, educationDemand),
        .entertainmentDemand = PLAYER_FIELD(s, entertainmentDemand),
        .religionDemand = PLAYER_FIELD(s, religionDemand),
        .housesMissingCourthouse = PLAYER_FIELD(s, housesMissingCourthouse),
        .housesMissingAnyCourthouse = PLAYER_FIELD(s, housesMissingAnyCourthouse),
        .housesMissingDentist = PLAYER_FIELD(s, housesMissingDentist),
        .housesMissingHealth = PLAYER_FIELD(s, housesMissingHealth),
        .housesMissingMoreEducation = PLAYER_FIELD(s, housesMissingMoreEducation),
        .housesMissingEducation = PLAYER_FIELD(s, housesMissingEducation),
        .housesMissingMoreEntertainment = PLAYER_FIELD(s, housesMissingMoreEntertainment),
        .housesMissingEntertainment = PLAYER_FIELD(s, housesMissingEntertainment),
        .housesMissingReligion = PLAYER_FIELD(s, housesMissingReligion),
        .housesMissingSecondReligion = PLAYER_FIELD(s, housesMissingSecondReligion),
        .housesMissingThirdReligion = PLAYER_FIELD(s, housesMissingThirdReligion)};
    s->advisorFormations = FormationCounts(s, manager);
    s->advisorMonuments = RatingsMonuments(s);
    s->advisorCulture = CultureContext(s);
    s->advisorProsperity = ProsperityContext(s, &s->advisorMonuments);
    s->advisorKingdom = KingdomContext(s);
    *out = (AdvisorInitializeContext){
        .labor = &s->labor, .ferry = &s->ferry, .taxes = &s->advisorTaxes,
        .finance = &s->advisorFinance, .reasons = &s->advisorReasons, .coverage = ui,
        .food = &s->foodUpdate, .formations = NULL, .walkers = s->saved->view.walkers,
        .currentPlayer = s->tick.currentPlayer,
        .naval77 = (uint8_t *)(void *)PLAYER_FIELD(s, transportShips),
        .naval78 = (uint8_t *)(void *)PLAYER_FIELD(s, militaryCounts[PlayerCountWarships]),
        .navalFlagged78 = (uint8_t *)(void *)PLAYER_FIELD(s, militaryCounts[PlayerCountWarshipsReady]),
        .culture = &s->advisorCulture, .prosperity = &s->advisorProsperity,
        .kingdom = &s->advisorKingdom, .buildings = s->saved->view.buildings,
        .winHouseThreshold = (const int32_t *)SCENARIO_CELL(s, houseLevel),
        .winHouseCount = &s->g.winHouseCount};
    if (s->advisorFormations.totals[0] != NULL && s->advisorFormations.totals[1] != NULL
            && s->advisorFormations.totals[2] != NULL && s->advisorFormations.totals[3] != NULL && s->advisorFormations.formations != NULL
            && manager != NULL && s->host->figureModels != NULL)
        out->formations = &s->advisorFormations;
    {
        /* Diagnostic: which owner is missing, logged once per distinct mask. */
        static uint32_t reported = 0;
        const uint32_t missing = (ui == NULL ? 1u : 0u) | (s->ferry.buildings == NULL ? 2u : 0u)
            | (LaborReachesFerry(s) ? 4u : 0u) | (manager == NULL ? 8u : 0u)
            | (out->formations == NULL ? 16u : 0u)
            | (s->advisorProsperity.scenarioStartYear == NULL ? 32u : 0u);
        if (missing != 0 && missing != reported) {
            char line[96];
            reported = missing;
            (void)snprintf(line, sizeof line, "LostTomb: advisor initialize owners missing %08x\n",
                (unsigned)missing);
            WindowsDiagnosticLog(line);
        }
    }
    /* 0x00459670 reaches ferry landings through the ferry map. */
    return ui != NULL && s->ferry.buildings != NULL && !LaborReachesFerry(s)
        && manager != NULL && out->formations != NULL
        && s->advisorProsperity.scenarioStartYear != NULL;
}

/* Native 0x004C38F0 for the labor advisor page. */
void WindowsSimulationKingdomExplanation(WindowsSimulation *simulation)
{
    if (simulation != NULL) RatingsKingdomExplanation(simulation);
}

/* The single 0x00775678 cell (lifecycle obelisk state, festival dialog cost step). */
int32_t *WindowsSimulationCell775678(WindowsSimulation *simulation)
{
    return simulation != NULL ? simulation->lifecycle.obeliskState : NULL;
}

int32_t WindowsSimulationWageBonus(WindowsSimulation *simulation)
{
    return simulation != NULL ? RatingsWageBonus(simulation) : 0;
}

/* Advisor pages: entertainment (0x00528950) runs 0x004E9890 with 0 and the culture
   update 0x004550E0 before drawing. */
void WindowsSimulationUpdateGodMood(WindowsSimulation *s, int32_t advance)
{
    if (s != NULL) GodsMoodStep(s, advance);
}

void WindowsSimulationCalculateCulture(WindowsSimulation *s)
{
    if (s != NULL) EntertainmentStep(s);
}

/* The luxury goods context of 0x004B0A40 for the trade advisor list (0x0055A0E0). */
int32_t WindowsSimulationBindLuxury(WindowsSimulation *s,
    LuxuryGoodsContext *c)
{
    if (s == NULL || c == NULL || s->saved == NULL || s->tick.currentPlayer == NULL) return 0;
    *c = (LuxuryGoodsContext){
        .cities = (const LuxuryTradeCity *)(const void *)s->saved->view.empireCities,
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .cultures = empireCultureTable, .cityHasTradeLimit = TradeLimit,
        .userData = s};
    return 1;
}

/* 0x00446610 inputs for advisor pages: next invasion 0x0044BB90 and running 0x0044D700.
   Returns 0 while the event manager, calendar or start year cells are unbound. */
int32_t WindowsSimulationBindInvasionTokens(WindowsSimulation *s,
    MessageTokenContext *c)
{
    if (s == NULL || c == NULL || Native(s, SceneNativeEventManager, 4) == NULL ||
        s->day.year == NULL || s->day.month == NULL ||
        Native(s, SceneNativeScenarioStartYear, 2) == NULL) return 0;
    *c = (MessageTokenContext){.nextInvasion = AdvisorNextInvasion,
        .eventIsRunning = AdvisorEventRunning, .userData = s};
    return 1;
}

/* ---- map-load steps of the custom map load 0x004DE600 ---- */

/* 0x005E4C20 (three rows by 0x00784CB0) and 0x005E4CB0 (six rows by
   0x00784B94 + 0x00784CB0 * 2), 48 bytes each, read from the pinned EXE.
   0x004BB3F0 reads only the walker type (+0), count (+8) and mode (+0x2C). */
static const HerdSpawnRule herdWideRules[3] = {
    {.walkerType = Birds, .memberCount = 7, .allocationMode = 9},
    {.walkerType = Antelope, .memberCount = 7, .allocationMode = 9},
    {.walkerType = Ostrich, .memberCount = 7, .allocationMode = 9}};
static const HerdSpawnRule herdShortRules[6] = {
    {.walkerType = Hippo, .memberCount = 3, .allocationMode = 9},
    {.walkerType = Asp, .memberCount = 6, .allocationMode = 9},
    {.walkerType = Crocodile, .memberCount = 1, .allocationMode = 9},
    {.walkerType = Lion, .memberCount = 4, .allocationMode = 9},
    {.walkerType = Hyena, .memberCount = 7, .allocationMode = 9},
    {.walkerType = Scorpion, .memberCount = 2, .allocationMode = 9}};
/* 0x005CD978, the sixteen member offsets around a short-range herd point. */
static const HerdSpawnOffset herdShortOffsets[16] = {
    {0, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1},
    {-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}, {1, 0}, {-1, 0}, {0, 0}};

static int WalkerCreateReady(const WindowsSimulation *s)
{
    return s->namesOk && s->walkerCreate.walkers != NULL &&
        s->walkerCreate.ferryQueues != NULL &&
        s->walkerCreate.groupChildren != NULL &&
        s->walkerCreate.formations != NULL &&
        s->walkerCreate.nameCounters != NULL &&
        s->walkerCreate.random != NULL && s->walkerCreate.tileChain != NULL &&
        s->walkerCreate.createdSequence != NULL &&
        s->walkerCreate.highestWalkerId != NULL &&
        s->host->gameRandomGenerator.values != NULL &&
        s->host->gameRandomGenerator.pool != NULL &&
        s->host->gameRandomGenerator.poolIndex != NULL;
}

/* ---- the army tick 0x004B7790 ---- */

/* Native 0x005DCB1C: regroup spots [13 layouts][4 orientations][20 formations]. */
static const int32_t armyRegroupOffsets[13 * 80][2] = {
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, 2}, {6, 2}, {-2, 4}, {4, 6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {2, -6}, {2, 6}, {4, -2}, {6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-6, 0}, {6, 0}, {-6, -2}, {6, -2}, {-4, -6}, {4, -6}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -6}, {0, 6}, {-2, -6}, {-2, 6}, {-6, -4}, {-6, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-4, 0}, {4, 0}, {-12, 0}, {12, 0}, {-4, 12}, {4, 12}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -4}, {0, 4}, {0, -12}, {0, 12}, {12, -4}, {12, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-4, 0}, {4, 0}, {-12, 0}, {12, 0}, {-4, -12}, {4, -12}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -4}, {0, 4}, {0, -12}, {0, 12}, {-12, -4}, {-12, 4}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, 8}, {3, 8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {8, -3}, {8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {-3, 0}, {3, 0}, {-8, 0}, {8, 0}, {-3, -8}, {3, -8}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, -3}, {0, 3}, {0, -8}, {0, 8}, {-8, -3}, {-8, 3}, {0, 0}, {0, 0}, {0, 0},
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
};
/* Native 0x005E4C20..0x005E4DCF: three herd rules by difficulty, then from 0x005E4CB0
   six rules by variant + difficulty * 2, 48 bytes each. */
static const uint32_t armyHerdRules[108] = {
    68, 262144, 7, 0, 4, 8, 5, 0, 0, 0, 0, 9,
    70, 0, 7, 0, 4, 8, 10, 0, 0, 0, 0, 9,
    69, 0, 7, 0, 4, 8, 8, 0, 0, 0, 0, 9,
    84, 262148, 3, 0, 16, 0, 0, 1, 90, 4, 10, 9,
    102, 0, 6, 0, 16, 30, 2, 0, 30, 6, 0, 9,
    82, 262148, 1, 0, 32, 0, 0, 1, 50, 2, 0, 9,
    103, 0, 4, 1, 12, 18, 10, 0, 18, 14, 0, 9,
    83, 33554432, 7, 1, 8, 16, 10, 0, 16, 10, 0, 9,
    104, 0, 2, 0, 20, 20, 7, 0, 20, 6, 0, 9,
};
/* Native 0x005DEB9C: four 100-entry attack priority lists, then the fallback 0x005DEEBC. */
static const int16_t armyAttackTargets[500] = {
    71, 72, 70, 191, 193, 190, 102, 103, 100, 101, 105, 194, 224, 104, 196, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    85, 84, 87, 86, 184, 187, 188, 189, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    187, 188, 189, 79, 78, 77, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16,
    15, 14, 13, 12, 11, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    94, 185, 186, 55, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    187, 188, 189, 79, 78, 77, 29, 28, 27, 26, 25, 85, 84, 32, 33, 98, 65, 66, 67, 68,
    69, 87, 86, 184, 30, 31, 47, 46, 53, 51, 24, 23, 22, 21, 20, 206, 114, 177, 178, 179,
    231, 113, 112, 111, 110, 71, 72, 70, 74, 75, 76, 60, 61, 62, 63, 64, 34, 36, 37, 35,
    94, 185, 186, 19, 18, 17, 16, 15, 49, 106, 107, 216, 161, 217, 162, 109, 108, 90, 102, 103,
    104, 101, 100, 194, 105, 224, 55, 81, 180, 92, 14, 13, 12, 11, 10, 0, 0, 0, 0, 0,
};

static void InvasionPostMessage(void *data, int32_t message, int32_t a, int32_t b,
    int32_t parameters, int32_t force);

static ScenarioPlayerRuntime *HostArmyPlayer(WindowsSimulation *s)
{
    return &s->saved->view.players[*s->tick.currentPlayer];
}

static void ArmyBuildRouting(void *data, int32_t x, int32_t y, int32_t a, int32_t b)
{
    (void)reachCitizen(data, x, y, a, b); /* 0x0051B040 */
}

static void ArmyRouteLand(void *data, int32_t x, int32_t y, int32_t a, int32_t b,
    int32_t flags, int32_t maxTiles) /* 0x0051A420 */
{
    (void)MapRoutingWeightedDistances(&Sim(data)->landRouting, x, y, a, b, flags,
        maxTiles);
}

static void ArmyFigures(void *data) /* 0x004B7C80 */
{
    WindowsSimulation *s = data;
    FormationCalculateFigures(&s->soldierFormations);
    for (int32_t i = 0; i < 4; ++i) s->g.armyTotals[i] = (int32_t)*s->soldierFormations.totals[i];
}

static void ArmyStrength(void *data) { UpdateSoldierStrength(&Sim(data)->armyEnemy); }
static int32_t ArmyMaxStrength(void *data, int32_t x, int32_t y, int32_t radius)
{
    return GetMaximumSoldierStrength(&Sim(data)->armyEnemy, x, y, radius);
}
static uint8_t ArmyTargetBuilding(void *data, int32_t id)
{
    return SetEnemyTargetBuilding(&Sim(data)->armyEnemy, id);
}
static void ArmyResetWalkers(void *data, int32_t id)
{
    ResetEnemyWalkers(&Sim(data)->armyEnemy, id);
}
static void ArmyFlee(void *data) { SetEnemiesFleeing(&Sim(data)->armyEnemy); }
static void ArmyDestination(void *data, int32_t id)
{
    FormationSetEnemyDestination(&Sim(data)->armyLegion, id);
}
static int32_t ArmyMoveTo(void *data, int32_t id, int32_t x, int32_t y)
{
    return FormationEnemyMoveTo(&Sim(data)->armyLegion, id, x, y);
}
static void ArmyLegionTotals(void *data) /* 0x004B77D0 */
{
    WindowsSimulation *s = data;
    FormationCalculateLegionTotals(
        (FormationTotalsRecord *)(void *)s->army.formations, s->saved->view.walkers,
        Native(s, SceneNativeLegionCount, 4),
        Native(s, SceneNativeLastLegionId, 4),
        (int32_t *)(void *)&HostArmyPlayer(s)->kind13Formations); /* 0x00EA5F08 */
}
static void ArmyDirections(void *data) /* 0x004B8130 */
{
    WindowsSimulation *s = data;
    FormationUpdateDirections((FormationTotalsRecord *)(void *)s->army.formations,
        s->saved->view.walkers);
}
static void ArmyDamage(void *data) /* 0x004B7920 */
{
    LegionDecreaseWalkerDamage(Sim(data)->saved->view.walkers);
}
static void ArmyMorale(void *data) /* 0x004B79F0 */
{
    FormationUpdateMonthlyMoraleDeployed(Sim(data)->armyLegion.formations);
}
static void ArmyMaxWalkers(void *data) /* 0x004B8080, records 1..49 */
{
    LegionsSetMaxWalkers(Sim(data)->armyLegion.formations + 1);
}
static void ArmyLegionUpdate(void *data) /* 0x004B8B20, records 1..6 */
{
    WindowsSimulation *s = data;
    const ScenarioPlayerRuntime *player = HostArmyPlayer(s);
    FormationLegionUpdate(s->armyLegion.formations + 1, s->saved->view.walkers,
        s->army.slotWalkers, player->enemyPresenceTicks, /* 0x00EA5EA4 */
        player->rioters, /* 0x00EA5C9C */
        player->attackingNatives, /* 0x00EA5F98 */
        (int32_t)*s->soldierFormations.totals[3]); /* 0x00D0563C */
}

static int ArmyBind(WindowsSimulation *s)
{
    const SavedSceneViews *v = &s->saved->view;
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    RoutingSearchState *search = MissionSceneRouteSearch(s->scene);
    void *formations = Native(s, SceneNativeFormations, 50u * 144u);
    int16_t *slots = Native(s, SceneNativeSlotWalkers, 2);
    uint8_t *manager = Native(s, SceneNativeEventManager, 4);
    const int16_t *variant = Native(s, SceneNativePredatorKind, 2);
    uint8_t *strength = MissionSceneSoldierStrength(s->scene);
    const uint32_t *current = (const uint32_t *)(const void *)s->tick.currentPlayer;

    if (formations == NULL || slots == NULL || manager == NULL || variant == NULL ||
        strength == NULL || search == NULL || s->soldierFormations.formations == NULL ||
        s->soldierFormations.totals[0] == NULL || s->soldierFormations.totals[1] == NULL ||
        s->soldierFormations.totals[2] == NULL || s->soldierFormations.totals[3] == NULL ||
        s->landRouting.searchCount == NULL || !WalkerCreateReady(s)) return 0;
    s->armyEnemy = (EnemyQueryContext){.walkers = v->walkers,
        .formations = (EnemyFormation *)formations,
        .buildings = (const EnemyTargetBuilding *)(const void *)v->buildings,
        .soldierStrength = strength, .walkerGrid = v->walkerIds,
        .routingDistance = search->distance, .mapWidth = &s->g.mapWidth,
        .mapHeight = &s->g.mapHeight, .gridOrigin = &geometry->gridStart,
        .mapResultX = ResultCellX(s), .mapResultY = ResultCellY(s),
        .targetDistanceX = &s->g.distanceX, .targetDistanceY = &s->g.distanceY,
        .currentPlayer = current,
        .enemiesToLeave = &v->players->enemiesToLeave, /* 0x00EA5E40 */
        .messageUsePopup = (int32_t *)(void *)&s->g.eventPopup,
        .attackPriority = armyAttackTargets, .attackFallback = armyAttackTargets + 400,
        .crtRandom = s->random, .postMessage = InvasionPostMessage,
        .buildEnemyRouting = ArmyBuildRouting, .userData = s};
    s->armyLegion = (LegionNativeContext){.buildings = v->buildings,
        .formations = (NativeLegionRecord *)formations, .walkers = v->walkers,
        .routingDistance = search->distance, .terrain = v->terrain,
        .walkerGrid = v->walkerIds, .mapWidth = &s->g.mapWidth,
        .mapHeight = &s->g.mapHeight, .gridOrigin = &geometry->gridStart,
        .layouts = (const FormationLayoutSpot *)(const void *)soldierLayouts,
        .moveOffsets = s->g.legionMoveOffsets, .resultX = &s->g.legionResultX,
        .resultY = &s->g.legionResultY, .targetDistanceX = &s->g.distanceX,
        .targetDistanceY = &s->g.distanceY, .currentPlayer = current,
        .playerMeetingX = &v->players->meetingPointX, /* 0x00EA5E10 */
        .playerMeetingY = &v->players->meetingPointY, /* 0x00EA5E14 */
        .calculateFigures = ArmyFigures, .buildRouting = ArmyBuildRouting,
        .routeLand = ArmyRouteLand, .userData = s};
    s->armyOperations = (ArmyOperations){ArmyStrength, ArmyMaxStrength,
        ArmyTargetBuilding, ArmyResetWalkers, ArmyFlee, ArmyDestination, ArmyMoveTo,
        ArmyLegionTotals, ArmyFigures, ArmyDirections, ArmyDamage, ArmyMorale,
        ArmyMaxWalkers, ArmyLegionUpdate};
    s->army = (ArmyUpdateContext){.formations = (ArmyFormation *)formations,
        .walkers = v->walkers, .slotWalkers = slots,
        .events = (ScenarioEvent *)(void *)(manager + 4),
        .eventCount = (const int32_t *)(const void *)manager,
        .invasionSearchFlag = &s->g.invasionSearchFlag,
        .currentEventIndex = &s->g.currentEventIndex,
        .players = (const ArmyPlayer *)(const void *)v->players, .currentPlayer = current,
        .formationTotals = s->g.armyTotals, .soldierStrengthTicks = &s->g.soldierStrengthTicks,
        .mapResultX = ResultCellX(s), .mapResultY = ResultCellY(s),
        .moveResultX = &s->g.legionResultX, .moveResultY = &s->g.legionResultY,
        .regroupOffsets = armyRegroupOffsets, .routing = &s->landRouting,
        .difficulty = SCENARIO_CELL(s, savedDifficulty), .herdVariant = variant,
        .herdRules = (const ArmyHerdRule *)(const void *)armyHerdRules,
        .variantRules = (const ArmyHerdRule *)(const void *)(armyHerdRules + 36),
        .spawnOffsets = animalSpots,
        .spawnOffsetsAlt = (const int32_t (*)[2])(const void *)herdShortOffsets,
        .buildings = v->buildings, .terrain = v->terrain, .buildingGrid = v->buildingIds,
        .gridOrigin = &geometry->gridStart, .terrainKind = &s->animalTerrain,
        .random = &s->host->gameRandomGenerator, .crtRandom = s->random,
        .walkerCreate = &s->walkerCreate, .operations = &s->armyOperations, .userData = s};
    return 1;
}

static int32_t HerdAllocate(void *data, int32_t type, int32_t mode,
    int32_t orientation, int32_t x, int32_t y)
{
    WindowsSimulation *const s = data;
    FormationTotalsRecord *formations =
        Native(s, SceneNativeFormations, 50u * 144u);
    return FormationAllocateGroup(formations, (uint16_t)type, mode,
        orientation, (uint16_t)x, (uint16_t)y);
}

static uint32_t HerdTerrainAllowed(void *data, uint32_t terrain, int8_t mode)
{
    return EditorTerrainKindResult(
        &((WindowsSimulation *)data)->animalTerrain, terrain, mode);
}

static int32_t HerdCreate(void *data, uint8_t owner, int32_t type, int32_t x,
    int32_t y, int8_t direction)
{
    return WalkerCreate(&((WindowsSimulation *)data)->walkerCreate,
        owner, type, x, y, direction);
}

/* ---- the animal target search 0x004EC990 ----
   Its predicate 0x004EAE20 and fallback 0x004EC7C0 (and that one's action
   setter 0x004EC4A0) take no context, so the searching simulation is kept
   for the length of the search. The range rows 0x005E4CD4 are the predator
   rows 0x005E4CB4 from +0x20. */
static const int32_t animalActions[4] = {19, 18, 26, 25}; /* 0x005E4E70 */
static const int32_t animalDirections[8] = {-228, -227, 1, 229, 228, 227, -1, -229}; /* 0x005E4E0C */
static const DirectionPair32 animalCoordinates[8] = { /* 0x005E4E30 */
    {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
static WindowsSimulation *animalOwner;
static void AnimalSearchTarget(void *data, int32_t walker);

static uint8_t AnimalIsBoat(void *data, int32_t type) /* 0x004EADA0 */
{
    (void)data;
    return WalkerTypeIsBoat(type);
}

static int32_t AnimalTargetPredicate(uint32_t tile, uint32_t self) /* 0x004EAE20 */
{
    WindowsSimulation *const s = animalOwner;
    const TileTargetLive c = {.userData = s, .isBoat = AnimalIsBoat,
        .walkerGrid = s->saved->view.walkerIds,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090CC + 4 */
        .walkers = s->saved->view.walkers};
    return WalkerTileTargetLive(&c, (int32_t)tile, (int32_t)self);
}

/* 0x004EC4A0 reaches 0x004EC990 again for the other actions; the chooser
   0x004EC7C0 discards the destination it returns. */
static uint32_t AnimalOtherDestination(void *data, int32_t walker)
{
    AnimalSearchTarget(data, walker);
    return 0;
}

static void AnimalSetAction(int32_t walker, int32_t action) /* 0x004EC4A0 */
{
    WindowsSimulation *const s = animalOwner;
    const WaterDestinationLive c = {.walkers = s->saved->view.walkers,
        .random = s->host->gameRandomGenerator, .terrain = s->saved->view.terrain,
        .directions = animalDirections, .coordinates = animalCoordinates,
        .search = &s->animalSearch, .user = s, .otherDestination = AnimalOtherDestination};
    (void)WalkerWaterDestinationLive(&c, walker, (uint32_t)action);
}

static void AnimalFallback(int32_t walker) /* 0x004EC7C0 */
{
    const AnimalActionContext c = {.walkers = animalOwner->saved->view.walkers,
        .random = &animalOwner->host->gameRandomGenerator, .actions = animalActions,
        .setAction = AnimalSetAction};
    AnimalChooseAction(&c, walker);
}

static void AnimalSearchTarget(void *data, int32_t walker) /* 0x004EC990 */
{
    WindowsSimulation *const s = data;
    WindowsSimulation *const previous = animalOwner;
    const WalkerTargetSearchContext c = {.walkers = s->saved->view.walkers,
        .scenarioIndex = SCENARIO_CELL(s, predatorVariant), .scenarioMode = SCENARIO_CELL(s, savedDifficulty),
        .rangeTable = (const uint8_t *)(const void *)
            &((const HostAnimalTerrainRow *)(const void *)predatorTerrain)->targetDistance,
        .search = &s->animalSearch, .targetPredicate = AnimalTargetPredicate,
        .fallback = AnimalFallback};
    if (c.scenarioIndex == NULL || c.scenarioMode == NULL || s->animalSearch.tileFlags == NULL) {
        s->unboundCallbacks |= MissingGodEffect;
        return;
    }
    animalOwner = s;
    WalkerSearchTarget(&c, walker);
    animalOwner = previous;
}

/* ---- predators: crocodile 82, hyena 83, hippo 84, asp 102, lion 103, scorpion 104 ---- */

static void PredatorApplyAction(int32_t walker, int32_t action) /* 0x004ECA70 */
{
    WindowsSimulation *const s = animalOwner;
    const RandomDestinationContext c = {.walkers = s->saved->view.walkers,
        .random = s->host->gameRandomGenerator, .terrain = s->saved->view.terrain,
        .search = &s->animalSearch};
    (void)WalkerRandomDestinationLive(&c, walker, (uint32_t)action);
}

static const int32_t predatorRestActions[2] = {19, 18}; /* 0x005E4EE0 */

static void PredatorChoose(void *data, int32_t walker) /* 0x004ECD40 */
{
    WindowsSimulation *const s = data;
    WindowsSimulation *const previous = animalOwner;
    const WalkerRandomActionLive c = {.walkers = s->saved->view.walkers,
        .random = &s->host->gameRandomGenerator, .actions = predatorRestActions,
        .apply = PredatorApplyAction};
    animalOwner = s;
    WalkerChooseRandomAction(&c, walker);
    animalOwner = previous;
}

static void PredatorHunt(void *data, int32_t walker) /* 0x004EAEC0 */
{
    WindowsSimulation *const s = data;
    WindowsSimulation *const previous = animalOwner;
    HunterTargetContext c = {.walkers = s->saved->view.walkers,
        .difficulty = SCENARIO_CELL(s, predatorVariant), .mode = SCENARIO_CELL(s, savedDifficulty),
        .rules = (const HunterRule *)(const void *)(predatorTerrain + 7), /* 0x005E4CD0 */
        .random = s->random, .search = &s->animalSearch, .callback = AnimalTargetPredicate,
        .user = s, .timeMs = HerdMilliseconds};
    if (c.difficulty == NULL || c.mode == NULL || s->animalSearch.tileFlags == NULL) {
        s->unboundCallbacks |= MissingGodEffect;
        return;
    }
    animalOwner = s;
    (void)WalkerHunterTargetLive(&c, walker);
    animalOwner = previous;
}

static void PredatorFallback(void *data, int32_t walker) /* 0x004EC7C0 */
{
    WindowsSimulation *const previous = animalOwner;
    animalOwner = data;
    AnimalFallback(walker);
    animalOwner = previous;
}

static void CrocodileAction(void *data)
{
    WalkerCrocodileActionLive(&((WindowsSimulation *)data)->predator);
}

static void HyenaAction(void *data)
{
    WalkerHyenaActionLive(&((WindowsSimulation *)data)->predator);
}

static void HippoAction(void *data)
{
    WalkerHippoActionLive(&((WindowsSimulation *)data)->predator);
}

static void AspAction(void *data)
{
    WalkerAspActionLive(&((WindowsSimulation *)data)->predator);
}

static void LionAction(void *data)
{
    WalkerLionActionLive(&((WindowsSimulation *)data)->predator);
}

static void ScorpionAction(void *data)
{
    WalkerScorpionActionLive(&((WindowsSimulation *)data)->predator);
}

static void BindPredators(WindowsSimulation *s, const int32_t (*groups)[2],
    const uint8_t *formations, const MapSurfaceContext *surface)
{
    const SavedSceneViews *v = &s->saved->view;
    s->predator = (PredatorLive){.userData = s, .sound = SoldierSound,
        .melee = WalkerMelee, .corpseTick = GathererWait, .move = GathererMove,
        .detachSlot = WalkerDetachSlot, .chooseAction = PredatorChoose,
        .hunt = PredatorHunt, .dieSound = HerdDieSound, .findSpot = BirdSpot,
        .fallback = PredatorFallback, .searchTarget = AnimalSearchTarget,
        .random = s->host->gameRandomGenerator,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .players = (uint8_t *)(void *)v->players, .terrain = v->terrain,
        .formations = formations, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .imageGroups = groups,
        .spotOffsets = (const int32_t (*)[2])(const void *)herdShortOffsets, /* 0x005CD978 */
        .farOffsets = animalSpots, /* 0x005CDB78 */ .sideShow = WindowsCheatsSideShow(),
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .walkers = v->walkers};
    walkerActions[82] = CrocodileAction;
    walkerActions[83] = HyenaAction;
    walkerActions[84] = HippoAction;
    walkerActions[102] = AspAction;
    walkerActions[103] = LionAction;
    walkerActions[104] = ScorpionAction;
}

static void PlayerSoldierRefreshTile(void *data, int32_t walker) /* 0x004B53B0 */
{
    WalkerRefreshTileOrdinal(&((WindowsSimulation *)data)->tileChain, walker);
}

static int32_t PlayerSoldierNearestEnemy(void *data, int32_t x, int32_t y, int32_t range,
    int32_t walker) /* 0x004999E0 */
{
    return WalkerFindNearestEnemyCandidate(
        &((WindowsSimulation *)data)->navalNavigation, x, y, range, walker);
}

static void PlayerSoldierFire(void *data, int32_t walker, int32_t x, int32_t y,
    int32_t toX, int32_t toY, int32_t kind) /* 0x004B45C0 */
{
    (void)HunterProjectile(data, walker, x, y, toX, toY, kind);
}

static void PlayerSoldierScan(void *data, int32_t walker) /* 0x004B1700 */
{
    WalkerScanNeighborContacts(&((WindowsSimulation *)data)->walkerContact,
        walker);
}

static char PlayerSoldierFerry(void *data, int32_t walker) /* 0x004A35E0 */
{
    WindowsSimulation *s = data;
    return WalkerIsQueuedForFerry(s->saved->view.walkers,
        s->walkerCreate.ferryQueues, walker) ? 1 : 0;
}

static void PlayerSoldierAction(void *data)
{
    WalkerSoldierActionLive(&((WindowsSimulation *)data)->playerSoldier);
}

static void BindPlayerSoldiers(WindowsSimulation *s, const int32_t (*groups)[2],
    uint8_t *formations, const MapSurfaceContext *surface,
    const SavedGameGeometry *geometry, const uint8_t *alternateImages)
{
    const SavedSceneViews *v = &s->saved->view;
    s->playerSoldier = (SoldierLive){.userData = s, .ferryDrown = SoldierRemove,
        .melee = WalkerMelee, .corpseTick = GathererWait,
        .refreshTile = PlayerSoldierRefreshTile, .move = GathererMove,
        .detachSlot = WalkerDetachSlot, .combatTarget = BallistaTarget,
        .nearestEnemy = PlayerSoldierNearestEnemy,
        .targetDirection = SoldierTargetDirection, .fire = PlayerSoldierFire,
        .scanContacts = PlayerSoldierScan, .queuedForFerry = PlayerSoldierFerry,
        .leaveTile = WalkerDetachTile,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .players = v->players, .terrain = v->terrain,
        .gridStart = (const int32_t *)(const void *)&geometry->gridStart,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .distanceX = &s->g.distanceX, .distanceY = &s->g.distanceY,
        .alternateImages = (const char *)(const void *)alternateImages, /* 0x00784CBD */
        .imageGroups = groups, .turnOffsets = soldierTurnOffsets,
        .formationSpots = soldierFormationSpots,
        .frameTables = soldierFrameTables,
        .figureModels = (const FigureModelRecord *)(const void *)s->host->figureModels,
        .formations = (ArmyFormation *)(void *)formations, .walkers = v->walkers};
    walkerActions[11] = PlayerSoldierAction;
    walkerActions[12] = PlayerSoldierAction;
    walkerActions[13] = PlayerSoldierAction;
}

static int32_t TombKindOf(const WindowsSimulation *s, const void *object)
{
    for (int32_t k = 0; k < 4; ++k) if (object == &s->tombJobs[k]) return k;
    return -1;
}

static uint8_t TombBlocked(void *self, int32_t building) /* vtable +0x24, 0x005477E0 */
{
    WindowsSimulation *s = self;
    return RoyalTombWorkerActive(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static void TombUpdateImage(void *data, void *object, int32_t building) /* 0x005468D0 */
{
    WindowsSimulation *s = data;
    WindowsTombImages tomb;
    const int32_t k = TombKindOf(s, object);
    if (object == &s->sunTempleJob) { /* sun temple vtable +0x18, 0x00541920 */
        SunTempleUpdateMap(&s->monumentImages->sunTemple, building);
        return;
    }
    if (object == &s->complexJobs[0] || object == &s->complexJobs[3]) { /* 0x004017A0 */
        MonumentUpdateImageParts(&s->monumentImages->complex[object == &s->complexJobs[0] ? 0 : 3],
            building);
        return;
    }
    if (object == &s->complexJobs[1]) { /* lighthouse vtable +0x18, 0x004E69C0 */
        LighthouseUpdateMap(&s->monumentImages->complex[1], building);
        return;
    }
    if (object == &s->complexJobs[2]) { /* library vtable +0x18, 0x0040DCA0 */
        LibraryUpdateMap(&s->monumentImages->complex[2], building);
        return;
    }
    if (k < 0 || s->tombImages == NULL || !s->tombImages(s->tombImagesData, k, &tomb)) {
        WindowsDiagnosticLog("LostTomb: royal tomb image update skipped (tomb images unbound)\n");
        return;
    }
    RoyalTombUpdateMap(&tomb.images, building);
}

static uint8_t TombGoodsComplete(void *data) /* 0x004EA930 */
{
    WindowsSimulation *s = data;
    const int32_t *delivered = Native(s, SceneNativeMonumentDelivered, 36u * 4u);
    const int32_t *required = Native(s, SceneNativeMonumentRequired, 36u * 4u);
    if (delivered == NULL || required == NULL) return 0;
    return MonumentResourcesComplete(delivered, required);
}

static BaseMonumentProgress *TombProgressContext(WindowsSimulation *s)
{
    BuildMenuContext *menu = MissionSceneBuildMenuLive(s->scene);
    return menu != NULL && menu->monuments != NULL ? menu->monuments->royalTombs : NULL;
}

static int32_t TombProgress(void *data, void *object, int32_t building, int32_t mode)
{
    WindowsSimulation *s = data;
    BaseMonumentProgress *c = TombProgressContext(s);
    int32_t *out = (int32_t *)(intptr_t)mode; /* the stage owners pass no output */
    if (c == NULL) return 0;
    switch (TombKindOf(s, object)) {
    case 0: return SmallRoyalTombProgress(c, building, out);   /* 0x00545740 */
    case 1: return MediumRoyalTombProgress(c, building, out);  /* 0x00558BE0 */
    case 2: return LargeRoyalTombProgress(c, building, out);   /* 0x00555E80 */
    case 3: return GrandRoyalTombProgress(c, building, out);   /* 0x0054F470 */
    default: return 0;
    }
}

static int32_t TombChamberCount(void *data, void *object) /* vtable +0x38 */
{
    switch (TombKindOf(data, object)) {
    case 0: return SmallRoyalTombChamberCount();
    case 1: return MediumRoyalTombChamberCount();
    case 2: return LargeRoyalTombChamberCount();
    case 3: return GrandRoyalTombChamberCount();
    default: return 0;
    }
}

static int32_t TombPartCount(void *data, void *object) /* vtable +0x3C */
{
    switch (TombKindOf(data, object)) {
    case 0: return SmallRoyalTombPartCount();
    case 1: return MediumRoyalTombPartCount();
    case 2: return LargeRoyalTombPartCount();
    case 3: return GrandRoyalTombPartCount();
    default: return 0;
    }
}

static int32_t ArtisanPaintTask(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC2E0 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    return TombArtisanFindPaintTask(&s->monumentLaborer, walker);
}

static int32_t ArtisanLampTask(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC3B0 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    return TombArtisanFindLampTask(&s->monumentLaborer, walker);
}

static void ArtisanWorkTick(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00547E20 */
{
    RoyalTombWalkerWorkTick(&((WindowsSimulation *)data)->monumentStage,
        object, building, walker, (uint8_t)phase);
}

static void HostTombArtisanAction(void *data)
{
    WalkerTombArtisanActionLive(&((WindowsSimulation *)data)->tombArtisan);
}

static void BindTombWorks(WindowsSimulation *s, const int32_t (*groups)[2],
    const MapSurfaceContext *surface)
{
    const SavedSceneViews *v = &s->saved->view;
    MonumentWorkEntry *entries = (MonumentWorkEntry *)(void *)(uintptr_t)
        s->saved->monumentData.royalTomb; /* 0x005BE508 bindings */
    CrtRandom *random = MissionSceneRandom(s->scene); /* 0x00604950 */
    const RoadAccessMap *access = MissionSceneAccessMap(s->scene);
    if (random == NULL || access == NULL) return;
    for (int32_t k = 0; k < 4; ++k)
        s->tombJobs[k] = (MonumentJobObject){.self = s, .blocked = TombBlocked,
            .fetchFlag = &s->tombFetch[k], .entries = entries};
    s->monumentLaborer = (MonumentLaborerContext){.buildings = v->buildings,
        .walkers = v->walkers, .tombs = {&s->tombJobs[0], &s->tombJobs[1],
            &s->tombJobs[2], &s->tombJobs[3]}, .storage = &s->storageSource};
    s->monumentStage = (MonumentStageContext){
        .buildings = (MonumentStageBuilding *)(void *)v->buildings, .walkers = v->walkers,
        .tombWorkEntries = entries, .scripts = monumentAnimationScripts,
        .scriptCount = MonumentAnimationScriptCount, .random = random,
        .smallTombObject = &s->tombJobs[0], .mediumTombObject = &s->tombJobs[1],
        .largeTombObject = &s->tombJobs[2], .grandTombObject = &s->tombJobs[3],
        .updateImage = TombUpdateImage, .victoryGoalsReached = TombGoodsComplete,
        .smallTombProgress = TombProgress, .mediumTombProgress = TombProgress,
        .largeTombProgress = TombProgress, .grandTombProgress = TombProgress,
        .objectPartCount = TombPartCount, .objectChamberCount = TombChamberCount,
        .userData = s};
    s->tombArtisan = (TombArtisanLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .queuedForFerry = HunterFerry,
        .findPaintTask = ArtisanPaintTask, .findLampTask = ArtisanLampTask,
        .removeRoute = WalkerDetachSlot, .roadWithin = CriminalRoadWithin,
        .roamTicks = RoamUpdate, .moveTicks = GathererMove, .workTick = ArtisanWorkTick,
        .smallTomb = &s->tombJobs[0], .mediumTomb = &s->tombJobs[1],
        .largeTomb = &s->tombJobs[2],
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = access->resultX, .resultY = access->resultY, /* 0x0047FE60 results */
        .buildingGrid = v->buildingIds, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[694][0], .deathImage = &groups[695][0], /* 0x00F57164, 0x00F5716C */
        .workImage = &groups[697][0], /* 0x00F5717C */
        .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .random = s->host->gameRandomGenerator, .buildings = v->buildings,
        .walkers = v->walkers};
    walkerActions[108] = HostTombArtisanAction;
}

int WindowsSimulationHippoStomp(WindowsSimulation *s,
    const uint8_t *window, const int32_t *tileX, const int32_t *tileY)
{
    const SavedGameGeometry *geometry;
    if (s == NULL || !WalkerCreateReady(s) || s->animalTerrain.modeAllowed == NULL ||
            (geometry = MissionSceneGeometry(s->scene)) == NULL)
        return 0;
    const CheatHippoStompContext c = {.currentWindow = window,
        .tileX = tileX, .tileY = tileY, .gridOrigin = &geometry->gridStart,
        .terrain = s->saved->view.terrain, .offsets = herdShortOffsets,
        .formations = Native(s, SceneNativeFormations, 50u * 144u),
        .walkers = s->saved->view.walkers, .random = &s->host->gameRandomGenerator,
        .userData = s, .allocate = HerdAllocate, .terrainAllowed = HerdTerrainAllowed,
        .create = HerdCreate, .searchTarget = AnimalSearchTarget};
    if (c.formations == NULL) return 0;
    NamesLoad(s);
    CheatHippoStomp(&c);
    NamesStore(s);
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00482A90 (set, ORs 0x80) and
   0x00482B50 (clear, ANDs 0x7F); the two differ only in that operation.
   They flag the square around (x, y) in the byte grid 0x00B67D1C and leave
   the scan cells 0x00D3B4E0 (row), 0x00D3B4E4 (column) and 0x00BC9768
   (offset) as the native does. */
static void NativeLandFlag(WindowsSimulation *s, int32_t x, int32_t y,
    int32_t size, int32_t radius, int set)
{
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    uint8_t *grid = Native(s, SceneNativeEdgeGrid, 228u * 228u);
    int32_t x0 = x - radius, y0 = y - radius;
    int32_t x1 = x + size + radius - 1, y1 = y + size + radius - 1;
    uint32_t offset;
    if (grid == NULL) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= g->width) x1 = g->width - 1;
    if (y1 >= g->height) y1 = g->height - 1;
    offset = (uint32_t)(g->gridStart + y0 * 228 + x0);
    s->g.serviceRow = (uint32_t)y0;
    s->g.serviceCursor = offset;
    if (y0 > y1) return;
    s->g.serviceRow = (uint32_t)(y1 + 1);
    for (int32_t row = y0; row <= y1; ++row) {
        s->g.serviceColumn = (uint32_t)x0;
        if (x0 <= x1) {
            for (int32_t column = x0; column <= x1; ++column, ++offset)
                grid[offset] = set ? (uint8_t)(grid[offset] | 0x80u) :
                    (uint8_t)(grid[offset] & 0x7fu);
            s->g.serviceColumn = (uint32_t)(x1 + 1);
        }
        offset += (uint32_t)(x0 - x1 + 227);
    }
    s->g.serviceCursor = offset;
}

static void NativeLandMark(void *data, int32_t x, int32_t y, int32_t size,
    int32_t radius)
{ NativeLandFlag(data, x, y, size, radius, 1); }

static void NativeLandUnmark(void *data, int32_t x, int32_t y, int32_t size,
    int32_t radius)
{ NativeLandFlag(data, x, y, size, radius, 0); }

int32_t WindowsSimulationMapLoadStep(WindowsSimulation *s,
    uint32_t nativeAddress, const WindowsSimulationMapLoadCells *cells)
{
    RandomGeneratorContext *random;
    const SavedSceneViews *v;
    const SavedGameGeometry *geometry;
    if (s == NULL || s->saved == NULL || s->scene == NULL) return 0;
    random = &s->host->gameRandomGenerator;
    v = &s->saved->view;
    geometry = MissionSceneGeometry(s->scene);
    switch (nativeAddress) {
    case 0x004860D0u:
        if (s->vegetation.landBase == NULL || s->landRouting.searchCount == NULL)
            return 0;
        MapVegetationGrowLive(&s->vegetation);
        return 1;
    case 0x004BBC10u: {
        const FloodWalkerSpawnContext c = {
            .suppressed = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
            .spawnX = SCENARIO_CELL(s, fishingPointX), .spawnY = SCENARIO_CELL(s, fishingPointY),
            .poolIndex = random->poolIndex, .pool = random->pool,
            .iv1 = random->values != NULL ? &random->values->seed1 : NULL,
            .iv2 = random->values != NULL ? &random->values->seed2 : NULL,
            .random1_15 = random->values != NULL ? &random->values->random1_15Bit : NULL,
            .random1_7 = random->values != NULL ? &random->values->random1_7Bit : NULL,
            .random1_3 = random->values != NULL ? &random->values->random1_3Bit : NULL,
            .random2_15 = random->values != NULL ? &random->values->random2_15Bit : NULL,
            .random2_7 = random->values != NULL ? &random->values->random2_7Bit : NULL,
            .random2_3 = random->values != NULL ? &random->values->random2_3Bit : NULL,
            .create = &s->walkerCreate, .crtRandom = s->random, .walkers = v->walkers};
        if (!WalkerCreateReady(s) || c.spawnX == NULL || c.spawnY == NULL ||
            s->random == NULL) return 0;
        NamesLoad(s);
        FloodSpawnWalkers(&c);
        NamesStore(s);
        return 1;
    }
    case 0x004BB3F0u: {
        const HerdInitializeLive c = {
            .difficulty = SCENARIO_CELL(s, savedDifficulty), .variant = SCENARIO_CELL(s, predatorVariant),
            .suppress = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
            .wideRules = herdWideRules, .shortRules = herdShortRules,
            .shortX = SCENARIO_CELL(s, shortEntryX), .shortY = SCENARIO_CELL(s, shortEntryY),
            .wideX = SCENARIO_CELL(s, wideEntryX), .wideY = SCENARIO_CELL(s, wideEntryY),
            .shortOffsets = herdShortOffsets,
            .wideOffsets = (const HerdSpawnOffset *)(const void *)animalSpots,
            .terrain = v->terrain, .gridOrigin = &geometry->gridStart,
            .formations = Native(s, SceneNativeFormations, 50u * 144u),
            .walkers = v->walkers, .random = random, .userData = s,
            .allocate = HerdAllocate, .terrainAllowed = HerdTerrainAllowed,
            .create = HerdCreate};
        if (!WalkerCreateReady(s) || c.difficulty == NULL || c.variant == NULL ||
            c.shortX == NULL || c.shortY == NULL || c.wideX == NULL ||
            c.wideY == NULL || c.formations == NULL ||
            s->animalTerrain.modeAllowed == NULL) return 0;
        NamesLoad(s);
        HerdsInitializeLive(&c);
        NamesStore(s);
        return 1;
    }
    case 0x0046D480u: {
        NativeSettlementContext c = {
            .buildings = (uint8_t *)(void *)v->buildings,
            .highestBuilding = s->lifecycle.highestBuildingId,
            .terrain = v->terrain, .buildingIds = v->buildingIds,
            .images = (int32_t *)(void *)v->images,
            .tileVariant = Native(s, SceneNativeRandomGrid, 228u * 228u),
            .mapWidth = &geometry->width, .mapHeight = &geometry->height,
            .gridStart = &geometry->gridStart, .gridRowSkip = &geometry->gridBorder,
            .mapEditorMode = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
            .hutImage = SCENARIO_CELL(s, hutImage), .meetingImage = SCENARIO_CELL(s, meetingImage),
            .cropsImage = SCENARIO_CELL(s, cropsImage),
            .nativeGroup = (const int32_t *)(const void *)
                &s->host->spriteTags[452].imageIndex, /* 0x00F569D4 */
            .cropsGroup = (const int32_t *)(const void *)
                &s->host->spriteTags[325].imageIndex, /* 0x00F565DC */
            .players = (uint8_t *)(void *)v->players,
            .currentPlayer = (const uint32_t *)(const void *)v->currentPlayer,
            .meetingCount = s->lifecycle.wellCount,     /* 0x0078D7F0 */
            .meetingScanCount = s->lifecycle.wellIndex, /* 0x0078D7F4 */
            .meetingIds = Native(s, SceneNativeWellList, 1000u),
            .distanceX = cells != NULL ? (int32_t *)(void *)cells->distanceX : NULL,
            .distanceY = cells != NULL ? (int32_t *)(void *)cells->distanceY : NULL,
            .user = s, .clearTiles = MergeClear, .allocate = MergeAllocate,
            .landMark = NativeLandMark, .landUnmark = NativeLandUnmark};
        if (c.highestBuilding == NULL || c.tileVariant == NULL || c.hutImage == NULL ||
            c.meetingImage == NULL || c.cropsImage == NULL || c.currentPlayer == NULL ||
            c.meetingCount == NULL || c.meetingScanCount == NULL ||
            c.meetingIds == NULL || c.distanceX == NULL || c.distanceY == NULL ||
            s->tiles.surface == NULL || s->allocation.surface == NULL ||
            s->host->spriteTags == NULL) return 0;
        NativeSettlementsBuild(&c);
        return 1;
    }
    default:
        return 0;
    }
}

struct WalkerCreateContext *WindowsSimulationWalkerCreate(
    WindowsSimulation *s)
{
    return s != NULL && WalkerCreateReady(s) ? &s->walkerCreate : NULL;
}

int32_t WindowsSimulationEditorClearBuilding(WindowsSimulation *s,
    int32_t building, int32_t x, int32_t y)
{
    if (s == NULL || s->tiles.surface == NULL) return 0;
    MapClearBuildingTiles(&s->tiles, building, x, y); /* 0x0047C480 */
    return 1;
}

int32_t WindowsSimulationEditorDeleteBuilding(WindowsSimulation *s,
    int32_t building)
{
    if (s == NULL || s->saved == NULL || !LifecycleBoundOk(s)) return 0;
    NamesLoad(s);
    BuildingDelete(&s->lifecycle, building); /* 0x0046AC10 */
    NamesStore(s);
    return 1;
}

int32_t WindowsSimulationEditorAnimalTerrain(WindowsSimulation *s,
    uint32_t terrain, int8_t wide, uint32_t *allowed)
{
    if (s == NULL || s->animalTerrain.modeAllowed == NULL || allowed == NULL) return 0;
    *allowed = EditorTerrainKindResult(&s->animalTerrain, terrain, wide); /* 0x004EC410 */
    return 1;
}

const EditorTerrainKindContext *WindowsSimulationEditorTerrainKinds(
    WindowsSimulation *s)
{
    return s != NULL && s->animalTerrain.modeAllowed != NULL ? &s->animalTerrain : NULL;
}

const DesirabilityRingContext *WindowsSimulationDesirabilityRings(
    WindowsSimulation *s)
{
    return s != NULL && s->desirabilityRings.rings != NULL ? &s->desirabilityRings : NULL;
}

int32_t WindowsSimulationSetRiverEntry(WindowsSimulation *s,
    int32_t x, int32_t y, int32_t generate)
{
    FloodEffectsContext c;
    if (s == NULL || s->saved == NULL || s->random == NULL ||
        s->walkerCycle.currentWalker == NULL || !WalkerCreateReady(s) ||
        !LifecycleBoundOk(s)) return 0;
    c = (FloodEffectsContext){
        .suppressed = (const int32_t *)(const void *)&s->host->editorFlag605a3c,
        .currentWalker = (const int32_t *)(const void *)s->walkerCycle.currentWalker, /* 0x00D056F8 */
        .scenarioFlag = SCENARIO_CELL(s, scenarioFlag),
        .spawnX = SCENARIO_CELL(s, fishingPointX), .spawnY = SCENARIO_CELL(s, fishingPointY),
        .random = s->host->gameRandomGenerator, .crtRandom = s->random,
        .create = &s->walkerCreate, .lifecycle = &s->lifecycle,
        .walkers = s->saved->view.walkers};
    if (c.scenarioFlag == NULL || c.spawnX == NULL || c.spawnY == NULL) return 0;
    NamesLoad(s);
    FloodSpawnEffectsLive(&c, x, y, generate);
    NamesStore(s);
    return 1;
}

void WindowsSimulationNewGameCells(WindowsSimulation *s,
    WindowsSimulationNewGameCellsContext *out)
{
    *out = (WindowsSimulationNewGameCellsContext){0};
    if (s == NULL) return;
    out->outcome = (uint8_t *)(void *)&s->g.outcome;
    out->populationFailure = &s->g.populationFailure;
    out->forceWin = &s->g.forceWin;
    out->highestWalker = &s->g.highestWalker;
    out->invasionSearchFlag = &s->g.invasionSearchFlag;
    out->currentEventIndex = &s->g.currentEventIndex;
    for (uint32_t i = 0; i < 4; ++i) out->tick47[i] = &s->g.tick47[i];
}

/* ---- the invasion launch 0x00446A30 and its tile collapse 0x00469140 ---- */

static void CollapseKillSentries(void *data, int32_t x, int32_t y) /* 0x004B7510 */
{
    WindowsSimulation *s = data;
    WalkerKillTowerSentriesAt((WalkerQueryRecord *)(void *)s->saved->view.walkers,
        x, y, (uint32_t *)(void *)&s->g.distanceX, (uint32_t *)(void *)&s->g.distanceY);
}
static void CollapseClearRect(void *data, int32_t id, int32_t x, int32_t y, int32_t w,
    int32_t h)
{ MapClearBuildingRect(&Sim(data)->lifecycle, id, x, y, w, h); }
static void CollapseComplexParts(void *data, int32_t id)
{ BuildingComplexClearParts(&Sim(data)->lifecycle, id); }
static void CollapseUndoVenue(void *data, int32_t id, int32_t kind)
{ CityUndoVenueRemove(&Sim(data)->undoLive, id, kind); }
static void CollapseMoneyValues(void *data) /* 0x004684E0 */
{
    WindowsSimulation *s = Sim(data);
    BuildingRefreshMoneyValues(s->saved->view.buildings,
        s->lifecycle.highestBuildingId, MoneyValue, s);
}
static void CollapseDust(void *data, int32_t x, int32_t y, int32_t size, uint8_t collapse)
{ BuildingSpawnDust(&Sim(data)->lifecycle, x, y, size, collapse); }
static void CollapseLinkedParts(void *data, int32_t id, int32_t flag)
{ BuildingDestroyLinkedParts(&Sim(data)->lifecycle, id, flag); }

/* 0x00497B90: sentries left on a marked wall tile move to a free tile or
   return to their tower. The scan cells 0x00BC9768 and 0x00D3B4E4/E0 are
   the shared native scratch. */
static void CollapseRepairSentries(void *data)
{
    WindowsSimulation *s = Sim(data);
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    CityRotationWalkerContext c = {.tileChain = &s->tileChain,
        .buildings = s->saved->view.buildings, .slotWalkers = s->ferry.slotWalkers,
        .markedTiles = MissionSceneRouting(s->scene)->walls, /* 0x00EBAB20 */
        .origin = &g->gridStart, .width = &g->width, .height = &g->height,
        .currentWalker = (const volatile uint32_t *)(const void *)s->lifecycle.currentWalkerId,
        .searchTile = (int32_t *)(void *)&s->g.serviceCursor,
        .resultX = (int32_t *)(void *)&s->g.serviceColumn,
        .resultY = (int32_t *)(void *)&s->g.serviceRow};
    CityRotationRepairSentries(&c);
}
static void CollapseWallRegion(void *data, int32_t x, int32_t y, int32_t size)
{ MapRefreshWallRegion(MissionSceneSurface(Sim(data)->scene), x, y, size); }
static void CollapseChannelRegion(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t flag)
{
    MapRefreshChannelRegion(MissionSceneSurface(Sim(data)->scene),
        x0, y0, x1, y1, (uint32_t)flag);
}
static void CollapseRoutingCitizen(void *data)
{ MapRoutingInitializeCitizen(MissionSceneRouting(Sim(data)->scene)); }
static void CollapseRoutingNoncitizen(void *data)
{ MapRoutingInitializeNoncitizen(MissionSceneRouting(Sim(data)->scene)); }
static void CollapseRoutingWalls(void *data)
{ MapRoutingInitializeWalls(MissionSceneRouting(Sim(data)->scene)); }
static void CollapseSound(void *data, int32_t id)
{
    WindowsSimulation *s = Sim(data);
    SoundEffectRequest(&s->messages.sound, &s->messages.soundOperations, id);
}

static int CollapseContext(WindowsSimulation *s, CellCollapseContext *c)
{
    const SavedSceneViews *v = &s->saved->view;
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    const MapBuildingUndo *undo = MissionSceneUndo(s->scene);
    if (!LifecycleBoundOk(s) || s->undoLive.load == NULL || !s->messagesBound ||
        undo == NULL || v->heatGrid == NULL || s->ferry.slotWalkers == NULL)
        return 0;
    *c = (CellCollapseContext){.buildings = (uint8_t *)(void *)v->buildings,
        .highestBuilding = s->lifecycle.highestBuildingId, .buildingIds = v->buildingIds,
        .terrain = v->terrain, .players = (uint8_t *)(void *)v->players,
        .currentPlayer = s->tick.currentPlayer,
        .difficulty = (const uint32_t *)(const void *)&s->host->settings.difficulty,
        .undoVenueFlag = (int32_t *)(void *)s->undoLive.pavedRefreshPending, /* 0x0077567C */
        .moneyPopup = (int32_t *)(void *)&s->g.eventPopup,
        .heat = (int16_t *)(void *)v->heatGrid, .gridStart = &g->gridStart,
        .routingDirty = (int32_t *)(void *)undo->available, /* 0x00BC9694 */
        .user = s, .killSentriesAt = CollapseKillSentries,
        .clearBuildingRect = CollapseClearRect, .complexClearParts = CollapseComplexParts,
        .undoVenueRemove = CollapseUndoVenue, .refreshMoneyValues = CollapseMoneyValues,
        .postWarning = SentimentPostWarning, .spawnDust = CollapseDust,
        .destroyLinkedParts = CollapseLinkedParts, .repairSentries = CollapseRepairSentries,
        .refreshWallRegion = CollapseWallRegion,
        .refreshChannelRegion = CollapseChannelRegion,
        .routingInitCitizen = CollapseRoutingCitizen,
        .routingInitNoncitizen = CollapseRoutingNoncitizen,
        .routingInitWalls = CollapseRoutingWalls, .playSound = CollapseSound,
        .routingUpdateCitizenRect = MergeCitizenRect,
        .routingUpdateNoncitizenRect = MergeNoncitizenRect};
    return 1;
}

/* The native read of BYTE +0x36 through the null event record. */
static void InvasionNullEventFault(void *data)
{
    (void)data;
    (void)*(volatile const uint8_t *)(uintptr_t)0x36u;
}

static int32_t InvasionCreate(void *data, uint8_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction) /* 0x004B4800 */
{ return HerdCreate(data, owner, type, x, y, (int8_t)direction); }
static void InvasionFreeWater(void *data, int32_t *x, int32_t *y) /* 0x004467A0 */
{ (void)MapWaterFindFreeTile(&Sim(data)->floodSearch, x, y); }
static void InvasionName(void *data, int32_t walker) /* 0x004B5AF0 */
{
    WindowsSimulation *s = data;
    WalkerNameSet((WalkerQueryRecord *)(void *)s->saved->view.walkers,
        Native(s, SceneNativeFormations, 50u * 144u), &s->nameCounters, walker);
}
static void InvasionCombat(void *data, int32_t walker) /* 0x00446650 */
{
    WindowsSimulation *s = data;
    WalkerCombatInitContext c = {
        .walkers = (WalkerQueryRecord *)(void *)s->saved->view.walkers,
        .properties = (const WalkerTypeProperties *)(const void *)s->host->figureModels,
        .players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer};
    WalkerInitCombat(&c, walker);
}
static void InvasionTransport(void *data, int32_t walker) /* 0x004620C0 */
{
    WindowsSimulation *s = data;
    BoatInitTransport((WalkerQueryRecord *)(void *)s->saved->view.walkers,
        walker, (const WalkerTypeProperties *)(const void *)s->host->figureModels);
}
static void InvasionCollapse(void *data, int32_t x, int32_t y, int32_t tile) /* 0x00469140 */
{
    CellCollapseContext c;
    if (CollapseContext(data, &c)) CityCellCollapse(&c, x, y, tile);
}

/* The difficulty table 0x005D19B0, read from the pinned EXE. */
static const int32_t invasionDifficultyPercent[5] = {40, 60, 80, 100, 120};

static int InvasionBind(WindowsSimulation *s, InvasionLaunchContext *c,
    InvasionLaunchOperations *o)
{
    uint8_t *manager = Native(s, SceneNativeEventManager, 4u + 150u * 0x7cu);
    uint8_t *formations = Native(s, SceneNativeFormations, 50u * 144u);
    const FigureModelRecord *models = s->host->figureModels; /* 0x007090CC */
    CellCollapseContext probe;
    if (manager == NULL || formations == NULL || models == NULL || !WalkerCreateReady(s) ||
        s->floodSearch.water == NULL || s->day.month == NULL || !CollapseContext(s, &probe))
        return 0;
    *c = (InvasionLaunchContext){.events = manager + 4,
        .eventCount = (const int32_t *)(const void *)manager,
        .invasionCounter = Native(s, SceneNativeInvasionSequence, 2),
        .pointX = SCENARIO_CELL(s, invasionPointX), .pointY = SCENARIO_CELL(s, invasionPointY),
        .seaPoints = SCENARIO_CELL(s, seaLandingX),
        .entryX = SCENARIO_CELL(s, landExitX), .entryY = SCENARIO_CELL(s, landExitY),
        .exitX = SCENARIO_CELL(s, landEntryX), .exitY = SCENARIO_CELL(s, landEntryY),
        .mapWidth = SCENARIO_CELL(s, mapWidth), .mapHeight = SCENARIO_CELL(s, mapHeight),
        .mapGridStart = &MissionSceneGeometry(s->scene)->gridStart,
        .terrain = s->saved->view.terrain,
        .difficulty = (const int32_t *)(const void *)&s->host->settings.difficulty,
        .difficultyPercent = invasionDifficultyPercent,
        .enemyPercentA = &models[EnemyInfantryModel].invasionPercentage, .enemyPercentB = &models[EnemyArcherModel].invasionPercentage,
        .enemyPercentC = &models[EnemyChariotModel].invasionPercentage, .kingdomPercentA = &models[KingdomInfantryModel].invasionPercentage,
        .kingdomPercentB = &models[KingdomArcherModel].invasionPercentage, .kingdomPercentC = &models[KingdomChariotModel].invasionPercentage,
        .percent = &models[BedouinModel].invasionPercentage,
        .walkers = (uint8_t *)(void *)s->saved->view.walkers,
        .formationFields = (uint8_t *)(void *)&((ArmyFormation *)(void *)formations)->homeY, /* 0x00BCBA00 */
        .month = s->day.month, .random = s->host->gameRandomGenerator};
    *o = (InvasionLaunchOperations){.userData = s, .createWalker = InvasionCreate,
        .freeWaterTile = InvasionFreeWater, .nameWalker = InvasionName,
        .initCombat = InvasionCombat, .initTransport = InvasionTransport,
        .collapseCell = InvasionCollapse, .allocateFormation = HerdAllocate,
        .nullEventFault = InvasionNullEventFault};
    return c->invasionCounter != NULL && c->pointX != NULL && c->pointY != NULL &&
        c->seaPoints != NULL && c->entryX != NULL && c->entryY != NULL &&
        c->exitX != NULL && c->exitY != NULL && c->mapWidth != NULL &&
        c->mapHeight != NULL;
}

/* 0x00446A30; 0 when the city cannot host it (the native "no tile"). */
static int32_t HostInvasionLaunch(void *data, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event)
{
    WindowsSimulation *s = data;
    InvasionLaunchContext c;
    InvasionLaunchOperations o;
    int32_t tile;
    if (!InvasionBind(s, &c, &o)) {
        s->unboundCallbacks |= MissingInvasion;
        return 0;
    }
    NamesLoad(s);
    tile = InvasionLaunch(&c, &o, kind, size, point, target, event);
    NamesStore(s);
    {
        char line[96];
        (void)snprintf(line, sizeof line, "LostTomb: invasion kind %d size %d point %d -> tile %d\n",
            (int)kind, (int)size, (int)point, (int)tile);
        WindowsDiagnosticLog(line);
    }
    return tile;
}

static void InvasionPostMessage(void *data, int32_t message, int32_t a, int32_t b,
    int32_t parameters, int32_t force) /* 0x004E0CF0 */
{
    CityMessagePost(&Sim(data)->messages.publish, message, (uint32_t)a, (uint32_t)b,
        (const int16_t *)(uintptr_t)(uint32_t)parameters, (uint8_t)force);
}

int WindowsSimulationMockAttack(WindowsSimulation *s, int which)
{
    InvasionLaunchContext c;
    InvasionLaunchOperations o;
    if (s == NULL || s->saved == NULL || !s->messagesBound || !InvasionBind(s, &c, &o))
        return 0;
    const CheatMockAttackOperations m = {.userData = s, .launch = HostInvasionLaunch,
        .postMessage = InvasionPostMessage,
        .enemyType = SCENARIO_CELL(s, enemyKind), .invasionCounter = c.invasionCounter,
        .messageUrgent = (int32_t *)(void *)&s->g.eventPopup};
    if (m.enemyType == NULL) return 0;
    if (which == 2) CheatMockAttack2(&m);
    else CheatMockAttack1(&m);
    return 1;
}

/* ---- the scenario invasion event 0x00451540 ---- */

_Static_assert(offsetof(EditorEventList, events) == 4,
    "the event list starts with the native manager 0x00785D70");

static uint8_t *InvasionManager(WindowsSimulation *s)
{ return Native(s, SceneNativeEventManager, 4u + 150u * 0x7cu); }

static EventCalendarView InvasionCalendar(WindowsSimulation *s)
{
    return (EventCalendarView){
        .scenarioStartYear = Native(s, SceneNativeScenarioStartYear, 2),
        .currentYear = s->day.year, .currentMonth = s->day.month};
}

static EventQueryContext InvasionQuery(WindowsSimulation *s)
{
    const uint8_t *manager = InvasionManager(s);
    int32_t count;
    memcpy(&count, manager, sizeof count);
    return (EventQueryContext){
        .events = (const ScenarioEvent *)(const void *)(manager + 4),
        .eventCount = (size_t)count, .reasonPhrases = &s->host->eventReasonTable};
}

/* ---- ships: enemy transport 92 (0x004ADF60), enemy warship 93 (0x004AEE10),
   Egyptian warship 100 (0x004AF970), Egyptian transport 101 (0x004AFC40) ---- */

/* 0x005DC24C, [target facing][ship direction], read from the pinned EXE. */
static const uint8_t navalRamDivisors[64] = {
    5, 3, 1, 2, 4, 2, 1, 3, 3, 5, 3, 1, 2, 4, 2, 1, 1, 3, 5, 3, 1, 2, 4, 2,
    2, 1, 3, 5, 3, 1, 2, 4, 4, 2, 1, 3, 5, 3, 1, 2, 2, 4, 2, 1, 3, 5, 3, 1,
    1, 2, 4, 2, 1, 3, 4, 3, 3, 1, 2, 4, 3, 1, 3, 5};

/* Three native callees take no user argument; one simulation owns them. */
static WindowsSimulation *navalOwner;

static void NavalRefresh(WindowsSimulation *s)
{
    WalkerSoundRefresh(s);
    /* The water line 0x0040C180 shares the route search scalars. */
    (void)WindowsSimulationBindLegionOrders(s, &s->navalOrders);
    s->navalQuery = InvasionQuery(s);
    s->navalCalendar = InvasionCalendar(s);
    navalOwner = s;
}

static void NavalWarning(void *data, int32_t event, int32_t grid) /* 0x004463C0 */
{
    WindowsSimulation *s = Sim(data);
    if (!s->messagesBound) {
        s->unboundCallbacks |= MissingWalker;
        return;
    }
    InvasionWarningPost(&s->navalWarning, event, (uint32_t)grid);
}

static int32_t NavalAdjust(void *data, int32_t value, int32_t percent) /* 0x004CDE40 */
{
    (void)data;
    return AdjustByPercentage(value, percent);
}

static int32_t NavalPercent(void *data, int32_t value, int32_t total) /* 0x004CDE60 */
{
    (void)data;
    return ScaleValueToPercent(value, total).value;
}

static int32_t NavalCreate(void *data, int32_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction) /* 0x004B4800 */
{
    return CreateWalker(data, (uint8_t)owner, type, x, y, (int8_t)direction);
}

static void NavalMoveShip(void *data, int32_t walker, int32_t cautious) /* 0x004A5680 */
{
    WalkerUpdateBoatSpeed(&Sim(data)->navalNavigation, walker, cautious);
}

static int32_t NavalWarshipRamTarget(void *data, int32_t walker) /* 0x004A5A80 */
{
    WindowsSimulation *s = Sim(data);
    return WarshipFindRamTarget(s->saved->view.walkers, s->saved->view.walkerIds,
        MissionSceneGeometry(s->scene)->gridStart, walker);
}

static int32_t NavalEnemyRamTarget(void *data, int32_t walker) /* 0x004A5C10 */
{
    return EnemyShipFindRamTarget(&Sim(data)->enemyShip, walker);
}

static void NavalRamSound(void *data, int32_t divisor) /* 0x004A5880 */
{
    EnemyShipPlayRamSound(&Sim(data)->enemyShip, divisor);
}

static void NavalDust(void *data, int32_t x, int32_t y, int32_t size, int32_t collapse)
{
    CollapseDust(data, x, y, size, (uint8_t)collapse); /* 0x0048C0E0 */
}

static uint8_t NavalDocked(void *data, int32_t walker) /* 0x004A4300 */
{
    WindowsSimulation *s = Sim(data);
    return ShipIsDocked(s->saved->view.walkers, s->saved->view.buildings, walker)
        ? 1u : 0u;
}

static int32_t NavalFindEnemy(void *data, int32_t walker, int32_t range) /* 0x004BCAE0 */
{
    WindowsSimulation *s = Sim(data);
    return WarshipFindEnemy(s->saved->view.walkers, s->walkerContact.properties,
        walker, range, ResultCellX(s), ResultCellY(s), &s->g.rangedLimit,
        &s->g.distanceX, &s->g.distanceY);
}

static void NavalProjectile(void *data, int32_t walker, int32_t x, int32_t y, int32_t toX,
    int32_t toY, int32_t kind) /* 0x004B45C0 */
{
    (void)HunterProjectile(data, walker, x, y, toX, toY, kind);
}

static int32_t NavalClosest(void *data, int32_t walker, int32_t size, int32_t any) /* 0x004A5560 */
{
    return ShipFindClosest(&Sim(data)->enemyShip, walker, size, any);
}

static uint8_t NavalDirection(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY)
{
    (void)data;
    return MapGeneralDirection(x, y, toX, toY); /* 0x0051CBA0 */
}

static void NavalEscape(void *data, int32_t *x, int32_t *y, int32_t dx0, int32_t dy0,
    int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, int32_t walker) /* 0x004A4850 */
{
    EnemyShipPickEscapePoint(&Sim(data)->enemyShip, x, y, dx0, dy0, dx1, dy1, dx2,
        dy2, walker);
}

static uint8_t NavalLanding(void *data, int32_t *x, int32_t *y) /* 0x004AEAB0 */
{
    return EnemyShipLandingWaterTile(&Sim(data)->enemyShip, x, y);
}

static void NavalReroute(void *data) /* 0x004AECE0 */
{
    EnemyShipRerouteTick(&Sim(data)->enemyShip);
}

static void NavalSink(void *data, int32_t walker) /* 0x004AD340 */
{
    EnemyShipSink(Sim(data)->saved->view.walkers, walker);
}

static int32_t NavalWaterLine(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY,
    int32_t *outX, int32_t *outY) /* 0x0040C180 */
{
    return LegionWaterFarthestOnLine(&Sim(data)->navalOrders.line, x, y, toX, toY,
        outX, outY);
}

static void NavalShipMove(void *data, int32_t walker, int32_t mode) /* 0x004A5680 */
{
    NavalMoveShip(data, walker, mode);
}

static void NavalTransportWait(void *data, int32_t walker, int32_t *moving) /* 0x004AD350 */
{
    WindowsSimulation *s = Sim(data);
    const int16_t *exit = s->naval.riverExit;
    EnemyTransportWait(s->saved->view.walkers, s->ferry.slotWalkers, walker, moving,
        exit[0], exit[1], NavalWaterLine, s);
}

static void NavalTransportMove(void *data, int32_t walker, int32_t *moving) /* 0x004AD450 */
{
    TransportEnemyMove(&Sim(data)->navalTransport, walker, moving);
}

static void NavalWarshipWait(void *data, int32_t walker, int32_t *moving) /* 0x004AE1F0 */
{
    WindowsSimulation *s = Sim(data);
    const int16_t *entry = s->naval.riverEntry;
    (void)moving;
    EnemyWarshipWait(s->saved->view.walkers, s->ferry.slotWalkers, walker, entry[0],
        entry[1]);
}

static void NavalWarshipMove(void *data, int32_t walker, int32_t *moving) /* 0x004AE270 */
{
    WindowsSimulation *s = Sim(data);
    EnemyWarshipMove(s->saved->view.walkers, s->ferry.slotWalkers, walker, moving,
        NavalShipMove, s);
}

static void NavalWarshipAttack(void *data, int32_t walker, int32_t *moving) /* 0x004AE650 */
{
    EnemyWarshipAttackLive(&Sim(data)->navalAttack, walker, moving);
}

static void NavalWarshipLeave(void *data, int32_t walker, int32_t *moving) /* 0x004AEC80 */
{
    WindowsSimulation *s = Sim(data);
    EnemyWarshipLeave(s->saved->view.walkers, s->ferry.slotWalkers, walker,
        *s->walkerCycle.currentWalker, moving, NavalShipMove, s);
}

static void NavalWarshipShoot(void *data, int32_t walker) /* 0x004AED10 */
{
    WalkerRangedAttackLive(&Sim(data)->navalRanged, walker);
}

static int32_t NavalTargetAt(void *data, int32_t grid, int32_t walker) /* 0x004A5A20 */
{
    WindowsSimulation *s = Sim(data);
    return WarshipFindTargetAt(s->saved->view.walkers, s->saved->view.walkerIds,
        grid, walker);
}

static void NavalSound(void *data, int32_t sound) /* 0x0053B090 */
{
    CollapseSound(data, sound);
}

static int32_t NavalCombatTarget(int32_t walker, int32_t distance) /* 0x004BCF40 */
{
    return WalkerCombatTargetFromWalker(&navalOwner->navalScan, walker, distance);
}

static int32_t NavalWaterRoute(int32_t slot, int32_t x, int32_t y, int32_t toX, int32_t toY,
    int32_t mode) /* 0x0051DC10 */
{
    return PathWater(navalOwner, slot, x, y, toX, toY, mode);
}

static void NavalRam(int32_t walker, int32_t *moving) /* 0x004AE2C0 */
{
    EnemyWarshipRam(&navalOwner->naval, walker, moving);
}

#define NAVAL_ACTION(name, function) \
    static void name(void *data) { NavalRefresh(Sim(data)); function(&Sim(data)->naval); }
NAVAL_ACTION(enemyTransportAction, EnemyTransportAction)
NAVAL_ACTION(enemyWarshipAction, EnemyWarshipAction)
NAVAL_ACTION(egyptianWarshipAction, EgyptianWarshipAction)
NAVAL_ACTION(egyptianTransportAction, EgyptianTransportAction)
#undef NAVAL_ACTION

static void BindNaval(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    void *formations = Native(s, SceneNativeFormations, 50u * 144u);
    const int16_t *entry = SCENARIO_CELL(s, riverEntryX), *exit = SCENARIO_CELL(s, riverExitX);
    const int32_t *landingX = SCENARIO_CELL(s, seaLandingX), *landingY = SCENARIO_CELL(s, seaLandingY);
    int16_t *sequence = Native(s, SceneNativeInvasionSequence, 2);
    NavalWalker *ships = (NavalWalker *)(void *)v->walkers;
    if (formations == NULL || entry == NULL || exit == NULL || landingX == NULL ||
        landingY == NULL || sequence == NULL) return;
    s->navalWarning = (InvasionWarningContext){.query = &s->navalQuery,
        .cities = (const EmpireCityRecord *)(const void *)v->empireCities,
        .calendar = &s->navalCalendar, .warningArgument = sequence,
        .eventPopup = &s->g.eventPopup, .messages = &s->messages.publish};
    s->enemyShip = (EnemyShipContext){.walkers = ships, .walkerGrid = v->walkerIds,
        .gridOrigin = &geometry->gridStart, .currentWalkerId = s->walkerCycle.currentWalker,
        .landingX = landingX, .landingY = landingY, .warshipFindTargetAt = NavalTargetAt,
        .waterFarthestOnLine = NavalWaterLine, .waterFindFreeTile = InvasionFreeWater,
        .playSound = NavalSound, .removeRoute = WalkerDetachSlot, .userData = s};
    s->navalTransport = (TransportContext){.walkers = ships,
        .formations = (TransportFormation *)formations,
        .properties = s->walkerContact.properties, .gridOrigin = &geometry->gridStart,
        .moveTicks = GathererMove, .removeRoute = WalkerDetachSlot, .userData = s};
    s->navalNavigation = (WalkerNavigationLive2){.walkers = v->walkers,
        .buildings = v->buildings, .marks = (const uint8_t *)(const void *)routing->walls,
        .origin = &geometry->gridStart, .width = &s->g.mapWidth, .height = &s->g.mapHeight,
        .resultTile = (int32_t *)(void *)&s->g.serviceCursor,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .formationTargets = (const uint8_t *)(const void *)
            &((const ArmyFormation *)(const void *)formations)->targetFormationId, /* 0x00BCBA54 */
        .bestDistance = &s->g.rangedLimit, .distanceX = &s->g.distanceX,
        .distanceY = &s->g.distanceY,
        .models = (const FigureModelRecord *)(const void *)s->host->figureModels,
        .userData = s, .move = GathererMove};
    /* The wall sentry roams through the navigation context bound here. */
    if (s->wallSentry.walkers != NULL && s->wallTarget.enabled != NULL)
        walkerActions[42] = HostWallSentryAction;
    s->navalScan = (CombatTargetScanContext){.walkers = v->walkers,
        .formations = (const NativeLegionRecord *)formations,
        .properties = s->walkerContact.properties,
        .currentWalkerId = s->walkerCycle.currentWalker, .bestDistance = &s->g.rangedLimit,
        .distanceX = &s->g.distanceX, .distanceY = &s->g.distanceY,
        .resultY = ResultCellY(s), .resultX = ResultCellX(s),
        .projectile = &s->projectilePath};
    s->navalAttack = (EnemyWarshipAttackLiveState){.walkers = v->walkers,
        .properties = s->walkerContact.properties, .random = s->random,
        .projectiles = &s->projectiles, .water = s->waterRouting.routingTiles,
        .mapBase = &geometry->gridStart, .month = (const int32_t *)(const void *)s->day.month,
        .distanceDx = &s->g.distanceX, .distanceDy = &s->g.distanceY,
        .routeOwners = s->ferry.slotWalkers, .findTarget = NavalCombatTarget,
        .waterRoute = NavalWaterRoute, .ramLive = NavalRam};
    s->navalRanged = (RangedAttackLive){.walkers = v->walkers,
        .properties = s->walkerContact.properties, .targetX = ResultCellX(s),
        .targetY = ResultCellY(s), .projectiles = &s->projectiles,
        .findTarget = NavalCombatTarget, .divideFault = AnimalDivideFault};
    s->naval = (NavalContext){.walkers = ships,
        .formations = (NavalFormation *)formations,
        .properties = s->walkerContact.properties,
        .currentWalkerId = s->walkerCycle.currentWalker,
        .currentPlayer = (const uint32_t *)(const void *)s->tick.currentPlayer,
        .enemyShipTicks = &v->players->enemyPresenceTicks,
        .gameMonth = (const int32_t *)(const void *)s->day.month,
        .randomValue = (const int32_t *)(const void *)
            &s->host->gameRandomGenerator.values->random1_7Bit,
        .crtRandom = s->random, .invasionSequence = sequence, .riverEntry = entry,
        .riverExit = exit, .terrain = v->terrain, .gridOrigin = &geometry->gridStart,
        .viewOrientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .ramDivisors = navalRamDivisors, .targetDistanceX = &s->g.distanceX,
        .targetDistanceY = &s->g.distanceY, .sinkingImage = &groups[588][0],
        .enemyTransportMovingImage = &groups[260][0],
        .enemyTransportCorpseImage = &groups[261][0],
        .enemyTransportIdleImage = &groups[262][0],
        .enemyWarshipMovingImage = &groups[263][0],
        .enemyWarshipCorpseImage = &groups[264][0],
        .enemyWarshipIdleImage = &groups[265][0],
        .egyptianWarshipMovingImage = &groups[642][0],
        .egyptianWarshipCorpseImage = &groups[643][0],
        .egyptianWarshipIdleImage = &groups[644][0],
        .egyptianTransportMovingImage = &groups[646][0],
        .egyptianTransportCorpseImage = &groups[647][0],
        .egyptianTransportIdleImage = &groups[648][0],
        .moveTicks = GathererMove, .removeRoute = WalkerDetachSlot,
        .nearestFreeLand = WalkerNearest, .collapseCell = InvasionCollapse,
        .invasionWarning = NavalWarning, .adjustByPercentage = NavalAdjust,
        .percentOf = NavalPercent, .allocateFormation = HerdAllocate,
        .createWalker = NavalCreate, .nameWalker = InvasionName,
        .moveShip = NavalMoveShip, .warshipFindRamTarget = NavalWarshipRamTarget,
        .enemyFindRamTarget = NavalEnemyRamTarget, .playRamSound = NavalRamSound,
        .spawnDust = NavalDust, .shipIsDocked = NavalDocked, .findEnemy = NavalFindEnemy,
        .createProjectile = NavalProjectile, .findClosestShip = NavalClosest,
        .generalDirection = NavalDirection, .pickEscape = NavalEscape,
        .landingWaterTile = NavalLanding, .rerouteTick = NavalReroute, .sink = NavalSink,
        .transportWait = NavalTransportWait, .transportMove = NavalTransportMove,
        .warshipWait = NavalWarshipWait, .warshipMove = NavalWarshipMove,
        .warshipAttack = NavalWarshipAttack, .warshipLeave = NavalWarshipLeave,
        .warshipShoot = NavalWarshipShoot, .userData = s};
    navalOwner = s;
    walkerActions[92] = enemyTransportAction;
    walkerActions[93] = enemyWarshipAction;
    walkerActions[100] = egyptianWarshipAction;
    walkerActions[101] = egyptianTransportAction;
}

/* ---- protestor 22 (0x00492580), showman retire 97 (0x004AF4C0), plague
   citizen 98 (0x004AF4E0), frog 106 (0x004AFEB0), mummy 109 (0x004B0EC0) ---- */

static void MiscPatrol(void *data, int32_t walker) /* 0x004B1DF0 */
{
    WalkerPatrolSetTarget(&Sim(data)->patrol, walker);
}

static void MiscCrossCountry(void *data, int32_t walker, int32_t x, int32_t y, int32_t toX,
    int32_t toY, int32_t mode) /* 0x004B4220 */
{
    WalkerCrossCountrySetup(&Sim(data)->saved->view.walkers[walker], x, y, toX, toY,
        mode);
}

static void MiscDisplaced(void *data, int32_t player, int32_t x, int32_t y, int32_t people)
{
    CitySpawnDisplacedPopulation(&Sim(data)->displaced, player, x, y, people);
}

static void MiscDebug(void *data, const char *text) /* OutputDebugStringA */
{
    (void)data;
    WindowsDiagnosticLog(text);
}

static void HostProtestorAction(void *data)
{
    WindowsSimulation *s = Sim(data);
    ProtestorAction(s->saved->view.walkers, *s->walkerCycle.currentWalker,
        walkerCorpseOffsets, s->miscGroups[72][0], s->miscGroups[71][0]);
}

#define MISC_ACTION(name, function, context) \
    static void name(void *data) { WalkerSoundRefresh(Sim(data)); function(&Sim(data)->context); }
MISC_ACTION(mummyAction, WalkerMummyActionLive, mummy)
MISC_ACTION(plagueCitizenAction, WalkerPlagueCitizenActionLive, plagueCitizen)
MISC_ACTION(showmanRetireAction, WalkerShowmanRetireLive, showmanRetire)
MISC_ACTION(frogAction, WalkerFrogActionLive, frog)
#undef MISC_ACTION

/* ---- ferry 76 (0x004A3B70) ---- */

static int32_t FerryPassengers(void *data, int32_t walker) /* 0x004A34B0 */
{
    WindowsSimulation *s = data;
    return WalkerFormationPositiveCount(s->saved->view.walkers, walker, s->ferryRows);
}

static int32_t FerryQueueSize(void *data, const FerryQueueRecord *queue) /* 0x004F6630 */
{
    (void)data;
    return RingQueueSize(&queue->queue);
}

static void FerryBoard(void *data, int32_t ferry, int32_t building, int32_t count) /* 0x004A36E0 */
{
    FerryBoardPassengers(&((WindowsSimulation *)data)->ferryBoarding, ferry,
        building, count);
}

static void FerryWaterNextTo(void *data, int32_t x, int32_t y, int32_t size) /* 0x004806C0 */
{
    (void)MapWaterTileNextTo(&((WindowsSimulation *)data)->ferryShore, x, y,
        (uint32_t)size);
}

static void FerryUnload(void *data, int32_t walker, int32_t building) /* 0x004A38A0 */
{
    TransportUnloadLive(&((WindowsSimulation *)data)->ferryUnload, walker,
        building);
}

static void FerryWaitSchedule(void *data, int32_t walker, int32_t interval) /* 0x004A3B00 */
{
    (void)WalkerWaitScheduleLive(&((WindowsSimulation *)data)->walkerSpeed,
        walker, interval);
}

/* 0x0047A1C0 reads only the column argument; the row is unused. */
static int32_t FerrySwept(void *data, int32_t x, int32_t y)
{
    const MapSurfaceContext *surface =
        MissionSceneSurface(((WindowsSimulation *)data)->scene);
    (void)y;
    return MapSweepHasPassed(*surface->sweepCountdown, *surface->sweepStart, x);
}

static int32_t FindFishingWharf(void *data, int32_t walker) /* 0x00480B80 */
{
    return WaterFindAvailableBuilding(&((WindowsSimulation *)data)->fishingWater,
        walker);
}

static int32_t FishingPoint(void *data, int32_t walker) /* 0x00480C60 */
{
    return WaterFindNearestWaypoint(&((WindowsSimulation *)data)->fishingWater,
        walker);
}

static int32_t FishingBlocked(void *data, int32_t walker) /* 0x00480D60 */
{
    return WaterSpaceBlocked(&((WindowsSimulation *)data)->fishingWater, walker);
}

static void HostFishingBoatAction(void *data)
{
    WalkerFishingBoatActionLive(&((WindowsSimulation *)data)->fishingBoat);
}

static void HostFerryAction(void *data)
{
    WalkerFerryActionLive(&((WindowsSimulation *)data)->ferryWalker);
}

/* ---- trade ship 20 (0x00491A90) ---- */

#define SHIP(data) ((WindowsSimulation *)(data))

static int32_t ShipClaim(void *data, int32_t walker) /* 0x004808A0 */
{
    return DockClaimPosition(&SHIP(data)->shipWater, walker);
}

static int32_t ShipWaitingPosition(void *data, int32_t walker) /* 0x004809B0 */
{
    return DockFindWaitingPosition(&SHIP(data)->shipWater, walker);
}

static int32_t ShipDockIndex(void *data, int32_t building) /* 0x00480860 */
{
    const WaterTargetContext *w = &SHIP(data)->shipWater;
    return DockRegistryIndex(*w->dockCount,
        (const int16_t *)(uintptr_t)w->players[*w->currentPlayer].dockIds, building);
}

static uint32_t ShipAssignmentInvalid(void *data, int32_t walker) /* 0x00495AF0 */
{
    const SavedSceneViews *v = &SHIP(data)->saved->view;
    return TradeShipAssignmentInvalid(v->walkers, v->buildings, walker);
}

static int32_t ShipCanLeave(void *data, int32_t walker) /* 0x00495A40 */
{
    const SavedSceneViews *v = &SHIP(data)->saved->view;
    return TradeShipCanLeaveDock(v->walkers, v->buildings, walker);
}

static void HostTradeShipAction(void *data)
{
    WalkerTradeShipActionLive(&SHIP(data)->tradeShip);
}
#undef SHIP

static void BindTradeShip(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    const MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const CityBuildingCounts *counts = MissionSceneCounts(s->scene);
    if (counts == NULL || s->fishingWater.walkers == NULL) return;
    s->shipWater = s->fishingWater;
    s->shipWater.currentPlayer = s->tick.currentPlayer;
    s->shipWater.dockCount = (const int32_t *)(const void *)&counts->total[75];                      /* 0x00705C1C */
    s->shipWater.players = (const NativeDockPlayer *)(const void *)
        v->players->dockBuildingIds;                                    /* 0x00EA5CD0 */
    s->tradeShip = (TradeShipLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .move = GathererMove, .detachSlot = WalkerDetachSlot,
        .waterNextTo = FerryWaterNextTo, .claimDock = ShipClaim,
        .waitingPosition = ShipWaitingPosition, .dockIndex = ShipDockIndex,
        .assignmentInvalid = ShipAssignmentInvalid, .canLeaveDock = ShipCanLeave,
        .postMessage = BailoutPost, .sweepPassed = FerrySwept,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = surface->areaX, .resultY = surface->areaY, .walkerHeads = v->walkerIds,
        .riverExitX = SCENARIO_CELL(s, riverExitX), .riverExitY = SCENARIO_CELL(s, riverExitY),
        .eventPopup = &s->g.eventPopup, .blockedMessages = &s->shipBlockedMessages,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .imageGroups = groups,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[20] = HostTradeShipAction;
}

static void BindFerry(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    RoadAccessContext *road = MissionSceneRoadAccess(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    FerryQueueRecord *queues = Native(s, SceneNativeFerryQueues,
        50u * (uint32_t)sizeof(FerryQueueRecord));
    FerryPathRecord *paths = Native(s, SceneNativeGroupChildren,
        50u * (uint32_t)sizeof(FerryPathRecord));
    int16_t *slots = Native(s, SceneNativeSlotWalkers, 2);
    if (surface == NULL || road == NULL || geometry == NULL || queues == NULL || paths == NULL ||
        slots == NULL || surface->sweepCountdown == NULL || surface->sweepStart == NULL) return;
    s->ferryRows = (const FormationValueRow *)(const void *)((const uint8_t *)paths + 4);
    s->ferryShore = (FerryMapContext){
        .origin = (const uint32_t *)(const void *)&geometry->gridStart,
        .terrain = v->terrain, .ringOffsets = road->ringOffsets,
        .ringXy = (const int32_t (*)[2])(const void *)road->ringXy,
        .currentTile = surface->currentTile, .adjacentFlags = surface->adjacent,
        .resultX = surface->areaX, .resultY = surface->areaY};
    s->ferryBoarding = (FerryBoardingContext){.walkers = v->walkers,
        .buildings = v->buildings, .queues = queues, .paths = paths, .slotWalkers = slots,
        .tileChain = &s->tileChain};
    s->ferryUnload = (TransportUnloadLiveState){.walkers = v->walkers,
        .buildings = v->buildings, .passengers = (int32_t (*)[11])(void *)((uint8_t *)paths + 4),
        .gridOrigin = &geometry->gridStart, .road = road, .tileChain = &s->tileChain};
    s->ferryWalker = (FerryLive){.userData = s, .scaleToPercent = NavalPercent,
        .passengerCount = FerryPassengers, .queueSize = FerryQueueSize,
        .boardPassengers = FerryBoard, .waterTileNextTo = FerryWaterNextTo,
        .unload = FerryUnload, .waitSchedule = FerryWaitSchedule, .corpseTick = GathererWait,
        .sweepHasPassed = FerrySwept, .currentWalker = s->walkerCycle.currentWalker,
        .resultX = surface->areaX, .resultY = surface->areaY,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .laborModels = &s->host->buildingModels[0].laborers, /* 0x00705EB8 */
        .ferryQueues = queues, .paths = paths,
        .sailImage = &groups[177][0], .sinkImage = &groups[178][0],
        .idleImage = &groups[179][0], .wreckImage = &groups[588][0],
        .sweptSailImage = &groups[705][0], .sweptSinkImage = &groups[706][0],
        .sweptIdleImage = &groups[707][0], .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[76] = HostFerryAction;
    s->fishingWater = (WaterTargetContext){.walkers = v->walkers, .buildings = v->buildings,
        .walkerHeads = v->walkerIds, .terrain = v->terrain,
        .width = &s->g.mapWidth, .height = &s->g.mapHeight,
        .origin = (const uint32_t *)(const void *)&geometry->gridStart,
        .pointX = SCENARIO_CELL(s, fishingPointX), .pointY = SCENARIO_CELL(s, fishingPointY),
        .resultX = (uint32_t *)(void *)surface->areaX,
        .resultY = (uint32_t *)(void *)surface->areaY,
        .differenceX = (uint32_t *)(void *)&s->g.distanceX,
        .differenceY = (uint32_t *)(void *)&s->g.distanceY};
    s->fishingBoat = (FishingBoatLive){.userData = s, .findWharf = FindFishingWharf,
        .waterTileNextTo = FerryWaterNextTo, .detachSlot = WalkerDetachSlot,
        .move = GathererMove, .spaceBlocked = FishingBlocked, .corpseTick = GathererWait,
        .scaleToPercent = NavalPercent, .findFishingPoint = FishingPoint,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = surface->areaX, .resultY = surface->areaY,
        .sweepCountdown = surface->sweepCountdown, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .laborModels = &s->host->buildingModels[0].laborers, /* 0x00705EB8 */
        .imageGroups = groups, .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[25] = HostFishingBoatAction;
    BindTradeShip(s, groups);
}

/* ---- cart pusher 4 (0x0048B620) ---- */

#define CART(data) (&((WindowsSimulation *)(data))->cart)

static void CartImage(void *data, int32_t walker) /* 0x0048B4A0 */
{
    WalkerCartImageLive(&CART(data)->image, walker);
}

static int32_t CartNearest(void *data, uint32_t walker, const int32_t *tiles, int32_t count)
{
    return WalkerRouteToClosest(&((WindowsSimulation *)data)->closestRoute,
        (int32_t)walker, tiles, count); /* 0x004B28F0 */
}

static int32_t CartFoodNearest(void *data, int32_t walker, const int32_t *tiles, int32_t count)
{
    return CartNearest(data, (uint32_t)walker, tiles, count);
}

/* Native road-access searches write one result pair 0x00D3B4E4/0x00D3B4E0,
   which their callers then read. The scene keeps the search result and the
   surface pair apart, so a found tile is copied into the surface pair. */
static int32_t RoadAccessResult(WindowsSimulation *s, int32_t found)
{
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    if (found != 0 && surface != NULL && surface->areaX != NULL && surface->areaY != NULL) {
        *surface->areaX = s->lifecycle.roadAccess->resultX;
        *surface->areaY = s->lifecycle.roadAccess->resultY;
    }
    return found;
}

static int32_t CartRoadAccess(void *data, int32_t x, int32_t y, int32_t size) /* 0x00480180 */
{
    WindowsSimulation *s = data;
    return RoadAccessResult(s, MapHasRoadAccess(s->lifecycle.roadAccess, x, y, size));
}

static int32_t CartGranaryRoadAccess(void *data, int32_t x, int32_t y) /* 0x004806A0 */
{
    WindowsSimulation *s = data;
    return RoadAccessResult(s, MapHasRoadAccessGranary(s->lifecycle.roadAccess, x, y));
}

static int32_t CartFollowLink(void *data, int32_t building) /* 0x00475B50 */
{
    return BuildingFollowLink(((WindowsSimulation *)data)->saved->view.buildings,
        building);
}

static int32_t CartStorageAmount(void *data, int32_t building, int32_t resource) /* 0x0045D510 */
{
    return StorageyardResourceAmount(
        ((WindowsSimulation *)data)->saved->view.buildings, building, resource);
}

static uint32_t CartIndustryCity(void *data, int32_t x, int32_t y, uint32_t resource,
    uint32_t network) /* 0x0045F7B0 */
{
    return (uint32_t)IndustryMonumentDestination(&CART(data)->industry,
        &CART(data)->industryOps, (uint32_t)x, (uint32_t)y, (int32_t)resource, network);
}

static uint32_t CartIndustry(void *data, uint32_t walker, uint32_t resource, uint32_t network)
{
    return (uint32_t)IndustryDeliveryDestination(&CART(data)->industry,
        &CART(data)->industryOps, walker, (int32_t)resource, network); /* 0x0045EAB0 */
}

static uint32_t CartStorageYard(void *data, uint32_t source, uint32_t walker, uint32_t resource,
    uint32_t network) /* 0x0045ACF0 */
{
    return (uint32_t)StorageDeliveryDestination(&CART(data)->food.base,
        &CART(data)->storageOps, (int32_t)source, walker, (int32_t)resource, network);
}

static uint32_t CartGranary(void *data, uint32_t force, uint32_t walker, uint32_t resource,
    uint32_t network) /* 0x0045D9E0 */
{
    return (uint32_t)FoodDeliveryDestination(&CART(data)->food, &CART(data)->foodOps,
        (int32_t)force, (int32_t)walker, (int32_t)resource, network);
}

static uint32_t CartChoose(void *data, int32_t walker, int32_t network) /* 0x0048AE50 */
{
    return DeliveryChooseDestinationLive(&CART(data)->destination, (uint32_t)walker,
        (uint32_t)network);
}

static void CartFinish(void *data, int32_t amount, int32_t walker, int32_t network)
{
    DeliveryFinishLive(&CART(data)->finish, amount, (uint32_t)walker,
        (uint32_t)network); /* 0x0048AEF0 */
}

static int32_t CartStorageDeliver(void *data, int32_t player, int32_t building,
    int32_t resource, int32_t amount) /* 0x0045B2A0 */
{
    return CityUndoStorageDeliver(&CART(data)->storage, (uint32_t)player, building,
        resource, amount);
}

static int32_t CartGranaryAdd(void *data, int32_t building, int32_t resource, int32_t produced,
    int32_t amount) /* 0x0045E220 */
{
    WindowsSimulation *s = data;
    return GranaryAddResource(s->saved->view.buildings, s->cart.storage.storages,
        building, resource, produced, amount, PLAYER_FIELD(s, foodProducedThisMonth));
}

static int32_t CartWorkshopAdd(void *data, int32_t building, int32_t amount, int32_t resource)
{
    WindowsSimulation *s = data;
    static const uint32_t goldTutorial = 1; /* 0x00579520, read from the pinned EXE */
    WorkshopInputState state = {.treasury = PLAYER_FIELD(s, treasury),
        .goldDelivered = PLAYER_FIELD(s, goldDelivered),
        .goldDeliveryTotal = PLAYER_FIELD(s, goldIncomeCurrentYear),
        .scenarioMode = (int32_t)s->host->settings.isCustomScenario, /* 0x00E38EBC */
        .tutorialScenario = goldTutorial,
        .missionId = (uint8_t)s->host->settings.missionId,      /* 0x00E38EA8 */
        .tutorialGoldComplete = s->cart.tutorialFlags + 4,      /* 0x007027BC */
        .setTutorialFlag = MoodTutorial, .userData = s};
    return BuildingWorkshopAddInput(s->saved->view.buildings, building, amount,
        resource, &state); /* 0x0045FE20 */
}

static int32_t CartRecruiterAdd(void *data, int32_t building, int32_t amount, int32_t resource)
{
    return BuildingRecruiterAddInput(
        (HouseEconomyRecord *)(void *)((WindowsSimulation *)data)->saved->view.buildings,
        building, amount, resource); /* 0x00460890 */
}

static uint8_t CartIsFarm(void *data, int32_t building) /* 0x00488030 */
{
    return BuildingIsFarm(((WindowsSimulation *)data)->saved->view.buildings,
        building);
}

static uint8_t CartFarmOccupied(void *data, int32_t building) /* 0x004894A0 */
{
    return (uint8_t)BuildingHasActiveOccupant(
        MissionSceneOccupancy(((WindowsSimulation *)data)->scene), building);
}

static uint8_t CartFerry(void *data, int32_t walker) /* 0x004A35E0 */
{
    WindowsSimulation *s = data;
    return WalkerIsQueuedForFerry(s->saved->view.walkers,
        s->walkerCreate.ferryQueues, walker) ? 1u : 0u;
}

#define WAREHOUSE(data) (&((WindowsSimulation *)(data))->warehouseman)

static int32_t WarehouseFindSource(void *data, int32_t building, int32_t resource, int32_t flags)
{
    return StorageFindSource(&((WindowsSimulation *)data)->storageSource, building,
        resource, (int8_t)flags); /* 0x0045BB50 */
}

static void WarehouseGatheringRank(void *data, int32_t building, int32_t *first, int32_t *second,
    int32_t *firstPercent, int32_t *secondPercent, int32_t *firstSource, int32_t *secondSource)
{
    WindowsSimulation *s = data;
    StorageGatheringRank(&s->gathering, &s->gatheringOps, building, first, second,
        firstPercent, secondPercent, firstSource, secondSource); /* 0x0045B880 */
}

static int32_t WarehouseDistance(void *data, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
    int32_t region1, int32_t region2) /* 0x0045DC50 */
{
    return MapDistanceWithPenalty(&((WindowsSimulation *)data)->storageDistance,
        x1, y1, x2, y2, region1, region2);
}

static int32_t WarehouseGranaryRemove(void *data, int32_t player, int32_t building,
    int32_t resource, int32_t amount) /* 0x0045E360 */
{
    WindowsSimulation *s = data;
    return GranaryRemoveResource((volatile HouseEconomyRecord *)(void *)
        s->saved->view.buildings, (volatile GranaryResourceBank *)(void *)
        s->saved->view.players->granaryFoodTotals, /* 0x00EA60AC */
        player, building, resource, amount);
}

static int32_t WarehouseWithdraw(void *data, int32_t player, int32_t building, int32_t resource,
    int32_t amount) /* 0x0045B570 */
{
    return StorageWithdraw(&CART(data)->stock, player, building, resource, amount);
}

static int32_t WarehouseGettingDestination(void *data, int32_t walker, int32_t resource,
    int32_t network) /* 0x0045DCC0 */
{
    return GranaryGettingDestinationLive(WAREHOUSE(data), walker, resource, network);
}

static int32_t WarehouseRequestDestination(void *data, int32_t walker, int32_t resource,
    int32_t network) /* 0x0045F450 */
{
    return BuildingRequestDestinationLive(WAREHOUSE(data), walker, resource, network);
}

static int32_t WarehouseGettingSource(void *data, int32_t getter) /* 0x0045DE80 */
{
    return GranaryGettingSourceLive(WAREHOUSE(data), getter);
}

static int32_t WarehouseTakeFood(void *data, int32_t getter, int32_t source) /* 0x0045E150 */
{
    return GranaryTakeFoodLive(WAREHOUSE(data), getter, source);
}

static void WarehouseUnload(void *data, int32_t amount, int32_t walker, int32_t network,
    int32_t finish) /* 0x0048CAA0 */
{
    WalkerWarehousemanUnloadLive(WAREHOUSE(data), amount, walker, network, finish);
}

static void HostWarehousemanAction(void *data)
{
    WalkerWarehousemanActionLive(WAREHOUSE(data));
}

/* Native 0x005DC23C: cart offsets by image direction, read from the pinned EXE. */
static const int8_t warehouseCartOffsets[8][2] = {
    {13, -7}, {18, -1}, {12, 7}, {0, 11}, {-13, 6}, {-18, -1}, {-13, -7}, {0, -12}};

static void CartAction(void *data)
{
    WalkerCartPusherActionLive(&CART(data)->live);
}

static void BindWarehouseman(WindowsSimulation *s, const int32_t (*groups)[2],
    const BuildingStorageRecord *storages, const int32_t *highest, const uint8_t *networks)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    ConstructionSupportContext *support = MissionSceneConstructionSupport(s->scene);
    const ResourceAvailabilityContext *yards = MissionSceneResourceAvailability(s->scene);
    const GranarySupplyContext *granaries = MissionSceneGranarySupply(s->scene);
    const int32_t *foodCount = MissionSceneFoodCount(s->scene);
    const int32_t *foodIds = MissionSceneFoodIds(s->scene);
    const StorageSourceSlot *slots = (const StorageSourceSlot *)(const void *)
        ((const uint8_t *)(const void *)storages + 4); /* 0x007900BC */
    if (support == NULL || yards == NULL || granaries == NULL || granaries->candidates == NULL ||
        foodCount == NULL || foodIds == NULL) return;
    s->storageDistance = (WaterTargetContext){.walkers = v->walkers,
        .buildings = v->buildings, .origin = (const uint32_t *)(const void *)&geometry->gridStart,
        .differenceX = (uint32_t *)(void *)&s->g.distanceX,
        .differenceY = (uint32_t *)(void *)&s->g.distanceY};
    s->storageSource = (StorageSourceContext){.buildings = v->buildings, .slots = slots,
        .slotCount = support->highestStorage,
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .distance = &s->storageDistance,
        .resultX = surface->areaX, .resultY = surface->areaY};
    s->gathering = (StorageGatheringContext){
        .buildings = (const uint8_t *)(const void *)v->buildings,
        .storagePolicies = storages[0].resourceState, /* 0x007900C2 */
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer,
        .roadX = surface->areaX, .roadY = surface->areaY,
        .granaryCount = foodCount, .granaryResources = foodIds,
        .yardCount = yards->resourceCount, .yardResources = yards->resources};
    s->gatheringOps = (StorageGatheringOperations){.userData = s,
        .storageAmount = CartStorageAmount, .gatheringSource = WarehouseFindSource};
    s->warehouseman = (WarehousemanLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .cartImage = CartImage, .detachSlot = WalkerDetachSlot,
        .move = GathererMove, .followLink = CartFollowLink, .queuedForFerry = CartFerry,
        .gatheringRank = WarehouseGatheringRank, .findSource = WarehouseFindSource,
        .monumentDestination = CartIndustryCity, .industryDestination = CartIndustry,
        .foodDestination = CartGranary, .gettingDestination = WarehouseGettingDestination,
        .storageDestination = CartStorageYard,
        .requestDestination = WarehouseRequestDestination,
        .gettingSource = WarehouseGettingSource, .storageDeliver = CartStorageDeliver,
        .granaryAdd = CartGranaryAdd, .workshopAdd = CartWorkshopAdd,
        .recruiterAdd = CartRecruiterAdd, .unload = WarehouseUnload,
        .takeFood = WarehouseTakeFood, .granaryRemove = WarehouseGranaryRemove,
        .storageWithdraw = WarehouseWithdraw, .chooseDestination = CartChoose,
        .nearest = CartFoodNearest, .distance = WarehouseDistance,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = surface->areaX, .resultY = surface->areaY, .roadNetworks = networks,
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .editorActive = s->cart.food.editorActive,
        .highestBuilding = highest,
        .modelWorkers = &s->host->buildingModels[0].laborers, /* 0x00705EB8 */
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart,
        .candidateCount = &s->g.candidateCount, .candidateTiles = s->g.candidateTiles,
        .candidateBuildings = s->g.candidateBuildings,
        .granaryList = (const int16_t *)(const void *)granaries->candidates, /* 0x0078D8D4 */
        .granaryCount = (const int32_t *)(const void *)granaries->candidateCount,
        .pickedFood = &s->pickedFood, .slots = slots, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .imageGroups = groups,
        .corpseOffsets = walkerCorpseOffsets, .cartOffsets = warehouseCartOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[9] = HostWarehousemanAction;
}

/* ---- trade caravan 19 (0x00491420), native trader 58 (0x0049A150) ---- */

#define TRADE(data) (&((WindowsSimulation *)(data))->tradeChecks)

static uint32_t TradeCanExport(void *data, uint32_t player, int32_t trader, int32_t resource)
{
    return WalkerPhraseTradeCanExport(TRADE(data), player, trader, resource);
}

static uint32_t TradeCanImport(void *data, uint32_t player, int32_t trader, int32_t resource)
{
    return WalkerPhraseTradeCanImport(TRADE(data), player, trader, resource);
}

static uint32_t TradeYardCanExport(void *data, int32_t walker, uint32_t owner, int32_t yard,
    uint32_t trader)
{
    return WalkerPhraseStorageCanExport(TRADE(data), walker, owner, yard, (int32_t)trader);
}

static uint32_t TradeYardCanImport(void *data, int32_t walker, uint32_t owner, int32_t yard,
    uint32_t trader)
{
    return WalkerPhraseStorageCanImport(TRADE(data), walker, owner, yard, (int32_t)trader);
}

static uint32_t TraderCanExport(void *data, int32_t walker, uint32_t owner, int32_t yard,
    int32_t trader)
{
    return TradeYardCanExport(data, walker, owner, yard, (uint32_t)trader);
}

static uint32_t TraderCanImport(void *data, int32_t walker, uint32_t owner, int32_t yard,
    int32_t trader)
{
    return TradeYardCanImport(data, walker, owner, yard, (uint32_t)trader);
}

static int32_t TraderYard(void *data, int32_t walker, int32_t x, int32_t y, int32_t trader,
    int32_t region)
{
    WindowsSimulation *s = data;
    return TraderYardSearch(&s->traderYard, &s->traderYardOps, walker, x, y, trader,
        region);
}

static int32_t TraderExport(void *data, int32_t player, int32_t building, int32_t trader)
{
    return StorageTradeExport(&((WindowsSimulation *)data)->warehouse, player,
        building, trader);
}

static int32_t TraderImport(void *data, int32_t player, int32_t building, int32_t trader)
{
    return StorageTradeImport(&((WindowsSimulation *)data)->warehouse, player,
        building, trader);
}

static void TraderBought(void *data, int32_t walker, int32_t resource) /* 0x00444BD0 */
{
    WindowsSimulation *s = data;
    TraderRecordBoughtResource(s->walkerCreate.traderRecords, s->tradePrices,
        s->saved->view.walkers, walker, resource);
}

static void TraderSold(void *data, int32_t walker, int32_t resource) /* 0x00444B80 */
{
    WindowsSimulation *s = data;
    TraderRecordSoldResource(s->walkerCreate.traderRecords, s->tradePrices,
        s->saved->view.walkers, walker, resource);
}

static void HostTradeCaravanAction(void *data)
{
    WalkerTradeCaravanActionLive(&((WindowsSimulation *)data)->trader);
}

static void HostNativeTraderAction(void *data)
{
    WalkerNativeTraderActionLive(&((WindowsSimulation *)data)->trader);
}
#undef TRADE

/* ---- dock pusher 38 (0x00494F70) ---- */

#define SIM(data) ((WindowsSimulation *)(data))

static int32_t DockImportCapacity(void *data, int32_t yard, int32_t resource, int32_t amount)
{
    return YardImportCapacity(&SIM(data)->yardImport, yard, resource, amount); /* 0x004454D0 */
}

static int32_t DockImportYard(void *data, int32_t x, int32_t y, uint8_t trader, int32_t region,
    uint8_t network) /* 0x00445670 */
{
    return ImportYardSearch(&SIM(data)->importYard, &SIM(data)->importYardOps, x, y,
        trader, region, network);
}

static int32_t DockExportYard(void *data, int32_t x, int32_t y, uint8_t trader, int32_t region,
    uint8_t network) /* 0x00445AC0 */
{
    return ExportYardSearch(&SIM(data)->exportYard, &SIM(data)->exportYardOps, x, y,
        trader, region, network);
}

static int32_t DockImportDestination(void *data, int32_t dock) /* 0x00495840 */
{
    return FishingTradeSelectDestination(&SIM(data)->dockImport, dock);
}

static int32_t DockExportDestination(void *data, int32_t dock) /* 0x00495950 */
{
    return FishingSelectDestination(&SIM(data)->dockExport, dock);
}

static int32_t DockRaAdjust(void *data, int32_t limit) /* 0x004C5240 */
{
    const WalkerPhraseContext *t = &SIM(data)->tradeChecks;
    const volatile WalkerPhrasePlayer *p = &t->players[*t->currentPlayer];
    return GodsRaAdjustValue(limit, p->nativeEa61f4, p->nativeEa61f6,
        p->nativeEa61f8);
}

static void DockDeliver(void *data, uint32_t player, int32_t yard, int32_t resource,
    int32_t amount) /* 0x0045B2A0 */
{
    (void)CartStorageDeliver(data, (int32_t)player, yard, resource, amount);
}

static void DockWithdraw(void *data, uint32_t player, int32_t yard, int32_t resource,
    int32_t amount) /* 0x0045B570 */
{
    (void)WarehouseWithdraw(data, (int32_t)player, yard, resource, amount);
}

static int32_t DockBuyIntoYard(void *data, int32_t yard, int32_t resource, int32_t city,
    int32_t ship) /* 0x00445980 */
{
    return ShipBuyIntoYard(&SIM(data)->shipBuy, &SIM(data)->shipBuyOps, yard,
        resource, city, ship);
}

static int32_t DockSellFromYard(void *data, int32_t yard, int32_t resource, int32_t city,
    int32_t ship) /* 0x00445E50 */
{
    return ShipSellFromYard(&SIM(data)->shipSell, &SIM(data)->shipSellOps, yard,
        resource, city, ship);
}

static void DockPusherAction(void *data)
{
    WalkerDockPusherActionLive(&SIM(data)->dockPusher);
}

static void BindDockPusher(WindowsSimulation *s, const int32_t (*groups)[2],
    const BuildingStorageRecord *storages)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    uint8_t *players = (uint8_t *)(void *)v->players;
    if (s->ferryShore.terrain == NULL || s->ferry.slotWalkers == NULL) return;
    s->yardImport = (YardImportContext){.buildings = v->buildings, .storages = storages,
        .players = players, .currentPlayer = s->tick.currentPlayer,
        .importLimits = s->tradeChecks.exportKeep}; /* 0x00775810 */
    s->importYardOps = (ImportYardOperations){.userData = s,
        .canImport = TradeCanImport, .storageAmount = CartStorageAmount,
        .importCapacity = DockImportCapacity, .distance = WarehouseDistance,
        .roadAccess = CartRoadAccess};
    s->importYard = (ImportYardContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .players = players, .currentPlayer = s->tick.currentPlayer,
        .storagePolicies = s->traderYard.storagePolicies, .importable = s->traderYard.importable,
        .roadX = surface->areaX, .roadY = surface->areaY};
    s->exportYardOps = (ExportYardOperations){.userData = s,
        .canExport = TradeCanExport, .storageAmount = CartStorageAmount,
        .distance = WarehouseDistance, .roadAccess = CartRoadAccess};
    s->exportYard = (ExportYardContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .players = players, .currentPlayer = s->tick.currentPlayer,
        .exportable = s->traderYard.exportable, .roadX = surface->areaX, .roadY = surface->areaY};
    s->dockImport = (FishingTradeLive){.walkers = v->walkers, .buildings = v->buildings,
        .resources = (const WalkerPhraseResource *)(const void *)s->walkerCreate.traderRecords,
        .players = players, .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .resultX = surface->areaX, .resultY = surface->areaY, .user = s,
        .selectDestination = DockImportYard};
    s->dockExport = (FishingContext){.walkers = v->walkers, .buildings = v->buildings,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .players = players, .resultX = surface->areaX, .resultY = surface->areaY,
        .map = &s->ferryShore, .slotWalkers = s->ferry.slotWalkers, .userData = s,
        .selectDestination = DockExportYard};
    s->shipBuyOps = (ShipBuyOperations){.userData = s, .raAdjust = DockRaAdjust,
        .deliver = DockDeliver, .recordSold = TraderSold};
    s->shipBuy = (ShipBuyContext){.import = &s->yardImport, .walkers = v->walkers,
        .cities = (const EmpireCityRecord *)(const void *)v->empireCities, /* 0x0077DE00 */
        .routeLimits = s->tradeChecks.routeLimits,
        .routeTraded = (int32_t *)(uintptr_t)s->tradeChecks.routeTraded,
        .buyPrices = (const int32_t *)(const void *)s->tradePrices, .players = players,
        .currentPlayer = s->tick.currentPlayer};
    s->shipSellOps = (ShipSellOperations){.userData = s, .stock = CartStorageAmount,
        .withdraw = DockWithdraw, .recordBought = TraderBought};
    s->shipSell = (ShipSellContext){.buildings = v->buildings, .walkers = v->walkers,
        .cities = (const EmpireCityRecord *)(const void *)v->empireCities,
        .routeTraded = (int32_t *)(uintptr_t)s->tradeChecks.routeTraded,
        .exportLimits = s->tradeChecks.exportKeep,
        .tradePrices = (const int32_t *)(const void *)s->tradePrices, .players = players,
        .currentPlayer = s->tick.currentPlayer};
    s->dockPusher = (DockPusherLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .move = GathererMove, .detachSlot = WalkerDetachSlot,
        .queuedForFerry = CartFerry, .cartImage = CartImage,
        .importDestination = DockImportDestination,
        .exportDestination = DockExportDestination,
        .buyIntoYard = DockBuyIntoYard, .sellFromYard = DockSellFromYard,
        .currentWalker = s->walkerCycle.currentWalker, .terrain = s->ferryShore.terrain,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .imageGroups = groups, .corpseOffsets = walkerCorpseOffsets,
        .cartOffsets = warehouseCartOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[38] = DockPusherAction;
}

/* ---- walker generation 0x00462180 ---- */

/* The native result cells 0x00D3B4E4/0x00D3B4E0 are one global: the map
   surface copy follows every road access query. */
static int32_t GenRoadAccess(void *data, int32_t x, int32_t y, int32_t size) /* 0x00480180 */
{
    return CartRoadAccess(data, x, y, size);
}

static const int32_t genTutorialMission = 4; /* 0x00579600, read from the pinned EXE */

static void GenFloodplainWalker(void *data, int32_t building) /* 0x00467220 */
{
    WorkCampSpawnFloodplainWalker(&SIM(data)->genCamp, building);
}

/* Monument job objects (pyramids, tombs, sun temples) are not hosted yet:
   these owners find no monument work. */
static int32_t GenMonumentJob(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC140 */
{
    WindowsSimulation *s = data;
    if (s->laborerDispatch.jobs == NULL) return 0;
    return LaborerFindMonumentJob(&s->laborerDispatch, x, y, walker);
}

static int32_t GenPaintTask(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC2E0 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    if (s->monumentLaborer.buildings == NULL) return 0;
    return TombArtisanFindPaintTask(&s->monumentLaborer, walker);
}

static int32_t GenLampTask(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC3B0 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    if (s->monumentLaborer.buildings == NULL) return 0;
    return TombArtisanFindLampTask(&s->monumentLaborer, walker);
}

static int32_t GenWaitingMason(void *data, int32_t building, uint8_t flag) /* 0x004F29E0 */
{
    WindowsSimulation *s = data;
    if (s->laborerDispatch.jobs == NULL) return 0;
    return PyramidFindWaitingMason(&s->pyramidSelection, building, flag);
}

static uint8_t GenLevelTile(void *data, int32_t building, int32_t *x, int32_t *y,
    uint8_t flag) /* 0x004F3370 */
{
    WindowsSimulation *s = data;
    if (s->laborerDispatch.jobs == NULL) return 0;
    return PyramidFindLevelTile(&s->pyramidConstruction, building, x, y, flag);
}

static uint8_t GenPendingPiece(void *data, int32_t building) /* 0x004EFD90 */
{
    WindowsSimulation *s = data;
    if (s->laborerDispatch.jobs == NULL) return 0;
    return PyramidPieceHasPendingWork(s->saved->view.buildings, building,
        (uint32_t)*s->laborerJobs.summary->style, s->laborerJobs.summary->bentHalfLayerBytes);
}

static int32_t GenPyramidTarget(void *data, int32_t walker, int32_t building) /* 0x004F3000 */
{
    WindowsSimulation *s = data;
    if (s->laborerDispatch.jobs == NULL) return 0;
    return LaborerPyramidSetLayoutTarget(s->saved->view.walkers, s->saved->view.buildings,
        walker, building, *s->laborerJobs.summary->style, s->laborerJobs.mastabaFirstPartBySize,
        s->laborerJobs.pyramidFirstPartBySize);
}

static int32_t GenFarmGrowth(void *data, int32_t building) /* 0x004883D0 */
{
    WindowsSimulation *s = data;
    return OverlayFarmProgressPercent(s->saved->view.buildings, building,
        *MissionSceneProgram(s->scene)->farmProgressMax);
}

static void GenStartProduction(void *data, int32_t building) /* 0x00455C30 */
{
    IndustryStartNewProduction(SIM(data)->saved->view.buildings, building);
}

static int32_t GenProduced(void *data, int32_t building) /* 0x00455BF0 */
{
    return IndustryHasProducedResource(SIM(data)->saved->view.buildings, building);
}

static void GenPlaceFarm(void *data, int32_t building, int32_t value) /* 0x00488E60 */
{
    WindowsSimulation *s = data;
    if (s->farmGrowth.draw != NULL) CityUndoPlaceFarm(s->farmGrowth.draw, building,
        (uint8_t)value);
}

static uint8_t GenFarmWater(void *data, int32_t building) /* 0x004890F0 */
{
    return (uint8_t)FarmHasWaterAccess(SIM(data)->saved->view.buildings, building);
}

static void GenReduceFertility(void *data, int32_t building, int32_t percent) /* 0x00489180 */
{
    WindowsSimulation *s = data;
    FarmReduceFertility(MissionSceneOccupancy(s->scene), building, percent,
        s->saved->view.fertility);
}

static void GenLaborerFindWork(void *data, int32_t walker) /* 0x004BEEB0 */
{
    LaborerFindWorkLive(&SIM(data)->genLaborer, walker);
}

static int32_t GenRouteExists(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY) /* 0x00519840 */
{
    return (int32_t)reachRoad(data, x, y, toX, toY);
}

static int32_t GenStorageSource(void *data, int32_t building, int32_t resource, int8_t flags) /* 0x0045BB50 */
{
    return WarehouseFindSource(data, building, resource, flags);
}

/* The shipwright order slots: five 0x1C-byte dynamic queues at 0x009783C0
   (the repair queue cells). 0x004A4340 indexes them from 0x009783A4 and
   0x004069E0 reads each count from 0x009783B0, both with 1-based queue ids. */
static uint8_t *ShipQueueCells(WindowsSimulation *s)
{
    return (uint8_t *)(void *)s->allocation.repairQueue;
}

static const ShipwrightOrderRecord *ShipOrders(WindowsSimulation *s)
{
    return (const ShipwrightOrderRecord *)(const void *)
        (ShipQueueCells(s) + 0x0c - sizeof(ShipwrightOrderRecord)); /* 0x009783B0 */
}

const ShipwrightOrderRecord *WindowsSimulationShipwrightOrders(
    WindowsSimulation *simulation)
{
    return simulation != NULL && simulation->allocation.repairQueue != NULL ?
        ShipOrders(simulation) : NULL;
}

static int32_t GenBoatDestination(void *data, uint32_t type) /* 0x00460EA0 */
{
    const SavedSceneViews *v = &SIM(data)->saved->view;
    return ShipwrightBoatDestination(v->buildings, v->walkers, type);
}

static uint8_t GenBoatNeeded(void *data, int32_t *type) /* 0x00460FB0 */
{
    const SavedSceneViews *v = &SIM(data)->saved->view;
    return ShipwrightBoatNeeded(v->buildings, v->walkers, type);
}

_Static_assert(sizeof(BuildingRepairQueueEntry) == sizeof(DynamicQueueSlot),
    "the 0x009783C0 buffers hold 0x1C-byte queue slots");

static uint8_t GenBoatOrderPop(void *data, int32_t building, int32_t *value) /* 0x00460F70 */
{
    WindowsSimulation *s = data;
    return BuildingQueuePop((const BuildingQueueSelectorRecord *)(const void *)
        s->saved->view.buildings, building, (DynamicQueueSlot *)(void *)ShipQueueCells(s),
        value);
}

static uint32_t GenWaterNext(void *data, int32_t x, int32_t y, uint32_t size) /* 0x004806C0 */
{
    return MapWaterTileNextTo(&SIM(data)->ferryShore, x, y, size);
}

static void GenBoatCombat(void *data, int32_t walker) /* 0x00461F90 */
{
    WalkerResetCombat(&SIM(data)->genCombatReset, walker);
}

static int32_t GenFerryAllocate(void *data) /* 0x0046F140 */
{
    return FerryPathAllocate((FerryPathRecord *)(void *)
        SIM(data)->generation.ferryPathWords);
}

static int32_t GenTempleRoad(void *data, int32_t x, int32_t y, int32_t orientation) /* 0x00480460 */
{
    return RoadAccessResult(SIM(data), MapHasRoadAccessTempleComplex(
        SIM(data)->lifecycle.roadAccess, x, y, orientation));
}

static uint8_t GenMarketImage(void *data, int32_t building) /* 0x004673C0 */
{
    return MarketUpdateImage(&SIM(data)->genMarketImage, building);
}

static void GenMarketSupply(void *data, int32_t building, int32_t radius) /* 0x00455CC0 */
{
    WindowsSimulation *s = data;
    BazaarUpdateSupply(s->saved->view.buildings, *s->lifecycle.highestBuildingId,
        s->host->houseModels, building, radius, &s->g.distanceX, &s->g.distanceY);
}

static int32_t GenMarketDestination(void *data, int32_t building, uint8_t goods, int32_t *items,
    uint8_t *ready) /* 0x00456FC0 */
{
    return MarketFindStorageDestination(&SIM(data)->genMarketSearch, building, goods,
        items, ready);
}

static void GenMarketDistances(void *data, int32_t x, int32_t y) /* 0x00519A30 */
{
    MapRoutingEntertainerDistances(&SIM(data)->landRouting, x, y);
}

static int32_t GenStorageSend(void *data, int32_t building, int32_t wanted, bool granary)
{
    WindowsSimulation *s = data;
    if (granary)
        return GranaryResourceToSend((const GranaryDispatchBuilding *)(const void *)
            s->saved->view.buildings, s->host->buildingModels, s->genYardStorages, building,
            wanted); /* 0x0045CE90 */
    return StorageYardDispatch(&s->genYard, &s->genYardOps, building, wanted); /* 0x0045BF00 */
}

static void GenStorageRemove(void *data, int32_t player, int32_t building, int32_t resource,
    int32_t amount, bool granary)
{
    if (granary) (void)WarehouseGranaryRemove(data, player, building, resource, amount); /* 0x0045E360 */
    else (void)WarehouseWithdraw(data, player, building, resource, amount); /* 0x0045B570 */
}

static int32_t GenStorageCount(void *data, int32_t first, int32_t second) /* 0x0045BB30 */
{
    (void)data;
    return StorageCountWanted(first, second);
}

static void GenStorageChoose(void *data, int32_t first, int32_t second, int32_t count,
    uint8_t *chooseSecond, uint8_t *preferFirst, uint32_t *action) /* 0x004611D0 */
{
    (void)data;
    StorageChooseWanted(first, second, count, chooseSecond, preferFirst, action);
}

static uint32_t GenTime(void *data) /* timeGetTime: profiling only, result unused */
{
    (void)data;
    return 0;
}

static void GenNativeCrops(void *data, int32_t building) /* 0x0047C260 */
{
    WindowsSimulation *s = data;
    NativeCropsAdvance(s->saved->view.buildings, building, s->genImageGrid,
        s->genGroups[325][0]); /* 0x00F565DC */
}

static void GenRecruitType(void *data, int32_t building) /* 0x004B76B0 */
{
    /* The legion context binds with the army step, after the walker hosts. */
    if (SIM(data)->armyLegion.buildings != NULL)
        FormationUpdateRecruitType(&SIM(data)->armyLegion, building);
}

static void GenRecruitSoldier(void *data, int32_t building) /* 0x004B70C0 */
{
    (void)RecruiterCreateSoldierLive(&SIM(data)->genRecruitment, building);
}

static int32_t GenFindAcademy(void *data, int32_t formation) /* 0x004B75C0 */
{
    WindowsSimulation *s = data;
    return FindClosestAcademy(s->saved->view.buildings, s->host->buildingModels,
        (const ArmyFormation *)(const void *)s->soldierFormations.formations, formation,
        &s->g.distanceX, &s->g.distanceY);
}

static int32_t GenTrainingBonus(void *data, int32_t academy) /* 0x004C4160, full EAX */
{
    WindowsSimulation *s = data;
    const ScenarioPlayerRuntime *player = &s->saved->view.players[*s->tick.currentPlayer];
    int16_t special;
    int32_t building;
    memcpy(&special, &player->templeComplexEnabled, sizeof special);   /* 0x00EA5CE8 */
    memcpy(&building, &player->templeComplexBuildingId, sizeof building); /* 0x00EA5F9C */
    if (special != 0 && BuildingGroupIndex(s->saved->view.buildings, building) == 3)
        return academy != 0 ? 35 : 10;
    return academy != 0 ? 25 : 0;
}

static void BindWalkerGeneration(WindowsSimulation *s, const int32_t (*groups)[2],
    const BuildingStorageRecord *storages, const int32_t *highest, const int32_t *legions)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    ConstructionSupportContext *support = MissionSceneConstructionSupport(s->scene);
    const CityBuildingCounts *counts = MissionSceneCounts(s->scene);
    RoadAccessContext *road = s->lifecycle.roadAccess;
    uint8_t *players = (uint8_t *)(void *)v->players;
    const int8_t *desirability = Native(s, SceneNativeDesirabilityGrid, 228u * 228u);
    FerryPathRecord *paths = Native(s, SceneNativeGroupChildren,
        50u * (uint32_t)sizeof(FerryPathRecord)); /* 0x009784DC */
    uint8_t *reset = NativeOr(s, SceneNativeOsirisDoubleYieldUsed, 1, &s->g.generationReset);
    int32_t *soldiers = NativeOr(s, SceneNativeSoldiersAvailable, 4, &s->g.soldiersAvailable);
    s->genImageGrid = Native(s, SceneNativeImageGrid, 228u * 228u * 4u);
    s->genGroups = groups;
    s->genYardStorages = storages;
    if (road == NULL || support == NULL || counts == NULL || highest == NULL || legions == NULL ||
        desirability == NULL || paths == NULL || s->genImageGrid == NULL ||
        s->tutorial.flags == NULL || s->gathering.buildings == NULL ||
        s->soldierFormations.formations == NULL) return;
    s->genCamp = (WorkCampContext){.buildings = v->buildings, .walkers = v->walkers,
        .walkerCreate = &s->walkerCreate, .roadAccess = road,
        .industry = MissionSceneFarmQuery(s->scene), .patrol = &s->patrol,
        .models = s->laborModels, .players = (const FloodPlayer *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer};
    s->genGuild = (GuildSpawnContext){.buildings = (uint8_t *)(void *)v->buildings,
        .walkers = (uint8_t *)(void *)v->walkers,
        .models = (const uint8_t *)(const void *)s->host->buildingModels,
        .roadX = &road->resultX, .roadY = &road->resultY,
        .currentWalker = s->walkerCycle.currentWalker, .user = s,
        .hasRoadAccess = GenRoadAccess, .spawnFloodplainWalker = GenFloodplainWalker,
        .createWalker = CreateWalker, .setPatrolTarget = MiscPatrol,
        .detachSlotLink = WalkerDetachSlot, .findMonumentJob = GenMonumentJob,
        .findPaintTask = GenPaintTask, .findLampTask = GenLampTask};
    s->genLaborerOps = (LaborerWorkOperations){.userData = s, .isFarm = CartIsFarm,
        .activeOccupant = CartFarmOccupied, .resourcePermitted = ProductionResourceBlocked,
        .roadAccess = GenRoadAccess, .routeExists = GenRouteExists,
        .roadNearby = CriminalRoadWithin, .waitingMason = GenWaitingMason,
        .levelTile = GenLevelTile, .pendingPiece = GenPendingPiece,
        .storageSource = GenStorageSource, .pyramidTarget = GenPyramidTarget,
        .detachSlot = WalkerDetachSlot};
    s->genLaborer = (LaborerWorkLive){.floodState = &s->g.floodState,
        .highestBuilding = highest, .locustCountdown = Native(s, SceneNativeLocustCountdown, 4),
        .pyramidStyle = MissionScenePyramidStyle(s->scene),
        .pyramidParts = (const int32_t *)(const void *)pyramidPartCounts,
        .mastabaParts = (const int32_t *)(const void *)mastabaPartCounts,
        .candidateCount = NativeOr(s, SceneNativeWellCount, 4, &s->g.wellCount),
        .candidateCursor = NativeOr(s, SceneNativeWellIndex, 4, &s->g.wellIndex),
        .candidateIds = Native(s, SceneNativeWellList, 1000u), .distanceDx = &s->g.distanceX,
        .distanceDy = &s->g.distanceY, .resultX = &road->resultX, .resultY = &road->resultY,
        .currentWalker = s->walkerCycle.currentWalker, .buildingGrid = v->buildingIds,
        .buildings = v->buildings, .walkers = v->walkers, .ops = &s->genLaborerOps};
    if (s->genLaborer.locustCountdown == NULL || s->genLaborer.candidateIds == NULL) return;
    s->genFarm = (FarmHarvestContext){.cropHarvestEnabled = s->g.farmSchedule,
        .buildings = v->buildings, .walkers = v->walkers, .osirisDoubleYieldUsed = reset,
        .operations = {.isFarm = CartIsFarm, .isOnFloodplain = CartFarmOccupied,
            .growthPercentage = GenFarmGrowth, .startNewProduction = GenStartProduction,
            .placeFarm = GenPlaceFarm, .hasWaterAccess = GenFarmWater,
            .reduceFertility = GenReduceFertility, .laborerFindWork = GenLaborerFindWork},
        .userData = s};
    s->genMap = (MapTerrainView){.terrain = v->terrain, .origin = geometry->gridStart,
        .width = s->g.mapWidth, .height = s->g.mapHeight};
    s->genWaterSupply = (WaterSupplyImageContext){.buildings = v->buildings,
        .map = &s->genMap, .surface = surface, .desirability = desirability,
        .imageBase = &groups[338][0]}; /* 0x00F56644 */
    s->genRecruiter = (RecruiterSpawnContext){.buildings = v->buildings,
        .walkers = v->walkers, .walkerCreate = &s->walkerCreate, .roadAccess = road,
        .highestBuildingId = highest,
        .soldiersAvailable = soldiers,
        .resultX = &road->resultX, .resultY = &road->resultY};
    s->genCombatReset = (WalkerCombatResetContext){.walkers = v->walkers,
        .properties = (const WalkerTypeProperties *)(const void *)s->host->figureModels};
    s->genMarketImage = (MarketImageContext){.surface = surface,
        .buildings = v->buildings, .desirability = desirability,
        .fancyImage = &groups[314][0], .normalImage = &groups[291][0]}; /* 0x00F56584/0x00F564CC */
    s->genMarketSearch = (MarketStorageSearchContext){.buildings = v->buildings,
        .slots = (const StorageSourceSlot *)(const void *)
            ((const uint8_t *)(const void *)storages + 4), /* 0x007900BC */
        .slotCount = support->highestStorage, .players = players,
        .currentPlayer = s->tick.currentPlayer,
        .kingdomSuppliesGrain = (const int32_t *)(const void *)&s->g.foodEditorActive,
        .distanceX = &s->g.distanceX, .distanceY = &s->g.distanceY,
        .counts = s->marketScratch.counts, .tiles = s->marketScratch.tiles,
        .storages = s->marketScratch.storages, .nearest = s->marketScratch.nearest,
        .gridStart = (const int32_t *)(const void *)&geometry->gridStart,
        .routeDistance = s->landRouting.distance, .calculateDistances = GenMarketDistances,
        .userData = s, .foodCount = MissionSceneFoodCount(s->scene),
        .foods = MissionSceneFoodIds(s->scene)};
    s->genYardOps = (YardDispatchOperations){.userData = s,
        .storageAmount = CartStorageAmount, .resourceBlocked = ProductionResourceBlocked};
    s->genYard = (YardDispatchContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .highestBuilding = highest,
        .storagePolicies = storages[0].resourceState, /* 0x007900C2 */
        .modelWorkers = &s->host->buildingModels[0].laborers, /* 0x00705EB8 */
        .players = players, .currentPlayer = s->tick.currentPlayer,
        .roadNetworks = MissionSceneRoadRegions(s->scene),
        .mapGridStart = (const int32_t *)(const void *)&geometry->gridStart,
        .workshopCount = (const int32_t *)(const void *)&counts->active[95], /* 0x007058B8 */
        .monumentSites = legions,
        .gatherResource = NativeOr(s, SceneNativeGatherResource, 4, &s->g.gatherResource)};
    s->genRecruitment = (RecruitmentLiveContext){
        .formations = (FormationCountRecord *)(void *)s->soldierFormations.formations,
        .buildings = v->buildings, .walkers = v->walkers, .create = &s->walkerCreate,
        .road = road, .counts = &s->soldierFormations, .resultX = &road->resultX,
        .resultY = &road->resultY, .distanceDx = &s->g.distanceX,
        .distanceDy = &s->g.distanceY,
        .gridOrigin = (const int32_t *)(const void *)&geometry->gridStart, .userData = s,
        .findAcademy = GenFindAcademy, .trainingBonusEax = GenTrainingBonus};
    s->generation = (WalkerGenerationLiveState){.buildings = v->buildings, .walkers = v->walkers,
        .models = s->host->buildingModels, .highestBuilding = highest,
        .soldiersAvailable = soldiers,
        .specialSpawned = NativeOr(s, SceneNativeSpecialWalkerSpawned, 4, &s->g.specialSpawned),
        .resetPlayerFlag = reset, .players = players,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .road = road, .create = &s->walkerCreate, .camp = &s->genCamp, .patrol = &s->patrol,
        .guild = &s->genGuild, .farm = &s->genFarm, .waterSupply = &s->genWaterSupply,
        .recruiter = &s->genRecruiter, .water = &s->fishingWater, .surface = surface,
        .tutorial = &s->tutorial, .desirability = desirability,
        .waterImageFlags = Native(s, SceneNativeRandomGrid, 228u * 228u), .imageGrid = (uint32_t *)(void *)s->genImageGrid,
        .waterImageBase = &groups[452][0], /* 0x00F569D4 */
        .tutorialOverride = (const int32_t *)(const void *)&s->host->settings.isCustomScenario,
        .missionId = &s->host->settings.missionId, .tutorialMission = &genTutorialMission,
        .tutorialBlocked = s->tutorial.flags + 12, .tutorialReady = s->tutorial.flags + 11,
        .tutorialCounter = Native(s, SceneNativeTutorialCounter, 4),
        .gathererEnabled4b = &s->g.vegetationFound[0], /* 0x00978D98 */
        .gathererEnabled5a = &s->g.vegetationFound[2], /* 0x00978D9A */
        .random = &s->host->gameRandomGenerator,
        .freeBoats = MissionSceneCheatAllowAll(s->scene), /* 0x00605A0C */
        .fishingBoatWork = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4 + 25 * 56), /* 0x00709648 */
        .ferryPathWords = (int32_t *)(void *)paths,
        .boatDestination = GenBoatDestination, .boatNeeded = GenBoatNeeded,
        .boatOrderPop = GenBoatOrderPop, .waterNext = GenWaterNext,
        .boatInitTransport = InvasionTransport, .boatInitCombat = GenBoatCombat,
        .ferryAllocate = GenFerryAllocate,
        .priestNameCounters = NativeOr(s, SceneNativePriestNameCounters, 20, s->g.priestNames),
        .templeRoad = GenTempleRoad,
        .marketFoodCount = MissionSceneFoodCount(s->scene),
        .marketFoods = MissionSceneFoodIds(s->scene),
        .marketTick = Native(s, SceneNativeDay, 4), .marketImage = GenMarketImage,
        .marketSupply = GenMarketSupply, .marketDestination = GenMarketDestination,
        .storageResourceStates = storages[0].resourceState, /* 0x007900C2 */
        .granaryRoad = CartGranaryRoadAccess, .storageRequests = WarehouseGatheringRank,
        .storageSend = GenStorageSend, .yardAmount = CartStorageAmount,
        .storageRemove = GenStorageRemove, .storageCount = GenStorageCount,
        .storageChoose = GenStorageChoose, .user = s, .timeGetTime = GenTime,
        .produced = GenProduced, .startProduction = GenStartProduction,
        .nativeCrops = GenNativeCrops, .recruitType = GenRecruitType,
        .recruitSoldier = GenRecruitSoldier};
    s->generationBound = s->generation.waterImageFlags != NULL &&
        s->generation.tutorialCounter != NULL && s->generation.marketTick != NULL &&
        s->generation.freeBoats != NULL && s->generation.marketFoodCount != NULL &&
        s->generation.marketFoods != NULL && s->genLaborer.pyramidStyle != NULL;
}

/* ---- transport ship 77 (0x004A4FD0), warship 78 (0x004A7030) ---- */

static void *ShipAllocate(void *user, uint32_t bytes)
{
    (void)user;
    return malloc(bytes);
}

static void ShipRelease(void *user, void *allocation)
{
    (void)user;
    free(allocation);
}

static const HistoryMemory shipMemory = {NULL, ShipAllocate, ShipRelease};

static void ShipDockTile(void *context, int32_t x, int32_t y, uint8_t size, int16_t *resultX,
    int16_t *resultY) /* 0x004806C0 through the shared result cells */
{
    WindowsSimulation *s = context;
    const MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    FerryWaterNextTo(s, x, y, size);
    *resultX = (int16_t)*surface->areaX;
    *resultY = (int16_t)*surface->areaY;
}

static void ShipAssignDock(void *data, int32_t walker) /* 0x004A45D0 */
{
    WindowsSimulation *s = data;
    TransportAssignDock(s->saved->view.buildings, s->saved->view.walkers, ShipOrders(s),
        s->ferry.slotWalkers, *s->walkerCycle.currentWalker, walker, ShipDockTile, s);
}

static int32_t ShipOrderRank(void *data, int32_t building) /* 0x004069E0 */
{
    WindowsSimulation *s = data;
    return ShipwrightOrderRank(s->saved->view.buildings, building, ShipOrders(s));
}

static int32_t ShipBestDock(void *data, int32_t walker) /* 0x00406A30 */
{
    WindowsSimulation *s = data;
    return ShipFindBestDock(s->saved->view.buildings, s->saved->view.walkers,
        ShipOrders(s), walker);
}

static void ShipEnqueue(void *data, int32_t walker, int32_t building) /* 0x004A4340 */
{
    WindowsSimulation *s = data;
    const WalkerQueueBindings c = {
        .buildings = (const BuildingQueueSelectorRecord *)(const void *)s->saved->view.buildings,
        .walkers = (const uint8_t *)(const void *)s->saved->view.walkers,
        .queues = (DynamicQueueSlot *)(void *)
            (ShipQueueCells(s) - sizeof(DynamicQueueSlot)), /* 0x009783A4 */
        .memory = &shipMemory};
    (void)WalkerEnqueueForBuilding(&c, walker, building);
}

static int32_t ShipFindEnemy(void *data, int32_t walker, int32_t range) /* 0x004BCAE0 */
{
    /* The warship search writes the shared result pair 0x00D3B4E4/0x00D3B4E0 itself. */
    return NavalFindEnemy(data, walker, range);
}

/* Transport ships 0x004A4C40.. call these without a null check. */
static void TransportLandLine(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY,
    int32_t *outX, int32_t *outY) /* 0x0040BDA0 */
{
    WindowsSimulation *s = data;
    (void)WindowsSimulationBindLegionOrders(s, &s->navalOrders);
    (void)UnitLandFarthestOnLine(&s->navalOrders.line, x, y, toX, toY,
        outX, outY);
}

static void TransportLegionMove(void *data, int32_t x, int32_t y, int32_t formation,
    int32_t mode) /* 0x004B6400 */
{
    WindowsSimulation *s = data;
    (void)WindowsSimulationBindLegionOrders(s, &s->navalOrders);
    (void)FormationLegionMoveToNative(&s->navalOrders, x, y, formation,
        (uint8_t)mode);
}

static int32_t ShipNearestEnemy(void *data, int32_t walker, int32_t distance) /* 0x004BCD60 */
{
    WindowsSimulation *s = data;
    const MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    return WindowsShipNearestEnemy(s->saved->view.walkers, &s->projectilePath,
        &s->g.rangedLimit, &s->g.distanceX, &s->g.distanceY, surface->areaX, surface->areaY,
        walker, distance);
}

static uint32_t ShipWaterNext(void *data, int32_t x, int32_t y, int32_t size) /* 0x004806C0 */
{
    return GenWaterNext(data, x, y, (uint32_t)size);
}

static uint32_t ShipGeneralDirection(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY)
{
    return NavalDirection(data, x, y, toX, toY); /* 0x0051CBA0 */
}

static void ShipFloodMove(void *data, void *world, int32_t walker) /* 0x004BE4A0 */
{
    (void)world;
    FloodMoveWalkerToDryTile(&SIM(data)->floodEnd, walker);
}

static void ShipTransportSink(void *data, int32_t walker) /* 0x004A46F0 */
{
    TransportSink(&SIM(data)->navalTransport, walker);
}

static void ShipWaitAtBuilding(void *data, int32_t walker, int32_t building, int32_t *moving) /* 0x004A4770 */
{
    (void)moving;
    FishingWaitAtBuilding(&SIM(data)->dockExport, walker, building);
}

#define SHIP_STEP(name, function, context) \
    static void name(void *data, int32_t walker, int32_t *moving) \
    { function(&SIM(data)->context, walker, moving); }
SHIP_STEP(shipMoveToDock, BoatMoveToDock, boatDock)            /* 0x004A4950 */
SHIP_STEP(shipEvade, BoatEvade, boatDock)                          /* 0x004A4A80 */
SHIP_STEP(shipSailToDock, TransportSailToDock, navalTransport) /* 0x004A4C40 */
SHIP_STEP(shipSailToLegion, TransportSailToLegion, navalTransport) /* 0x004A4D00 */
SHIP_STEP(shipSailToLanding, TransportSailToLanding, navalTransport) /* 0x004A4E10 */
SHIP_STEP(shipWaitAtWharf, WarshipWaitAtWharfLive, warshipHelpers) /* 0x004A58E0 */
SHIP_STEP(shipSailToDestination, WarshipSailToDestination, naval) /* 0x004A6890 */
SHIP_STEP(shipMoveToAttack, WarshipMoveToAttack, naval)         /* 0x004A6160 */
SHIP_STEP(shipPatrol, WarshipPatrolLive, warshipPatrol)           /* 0x004A6300 */
SHIP_STEP(shipWarshipEvade, WarshipEvade, naval)                   /* 0x004A6970 */
SHIP_STEP(shipReturnToDock, WarshipReturnToDockLive, warshipHelpers) /* 0x004A6B40 */
SHIP_STEP(shipAttackShip, WarshipAttackShip, naval)               /* 0x004A6D40 */
#undef SHIP_STEP

static void ShipDocked(void *data, int32_t walker) /* 0x004A4F60 */
{
    TransportDocked(&SIM(data)->navalTransport, walker);
}

static void ShipFire(void *data, int32_t walker) /* 0x004A6BF0 */
{
    WarshipFireAtEnemyLive(&SIM(data)->warshipHelpers, walker);
}

static void ShipFaceEnemy(void *data, int32_t walker) /* 0x004A6CC0 */
{
    WarshipFaceEnemyLive(&SIM(data)->warshipHelpers, walker);
}

static void ShipRefreshRoute(void *data, int32_t walker) /* 0x004B3340 */
{
    (void)WalkerPeekRouteDirectionLive(&SIM(data)->warshipHelpers, walker);
}

static void HostTransportShipAction(void *data)
{
    WalkerTransportShipActionLive(&SIM(data)->transportShip);
}

static void HostWarshipAction(void *data)
{
    WalkerWarshipActionLive(&SIM(data)->warship);
}

static void BindShips(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const uint8_t *exitX = SCENARIO_CELL(s, riverEntryX), *exitY = SCENARIO_CELL(s, riverEntryY);
    uint8_t *routeBytes = Native(s, SceneNativeRouteBytes, 500000);
    const WalkerTypeProperties *properties =
        (const WalkerTypeProperties *)(const void *)s->host->figureModels; /* 0x007090CC */
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figureModels + 4); /* 0x007090D0 */
    if (exitX == NULL || exitY == NULL || routeBytes == NULL || s->naval.walkers == NULL ||
        s->navalTransport.walkers == NULL || s->floodEnd.walkers == NULL ||
        s->dockExport.walkers == NULL || s->allocation.repairQueue == NULL) return;
    s->navalTransport.detachFromTile = WalkerDetachTile;   /* 0x004B5420 */
    s->navalTransport.attachToTile = TickAttach;            /* 0x004B52F0 */
    s->navalTransport.waitTick = GathererWait;               /* 0x004B1D50 */
    s->navalTransport.calculateFigures = ArmyFigures;        /* 0x004B7C80 */
    s->navalTransport.dockOrderRank = ShipOrderRank;       /* 0x004069E0 */
    s->navalTransport.findBestDock = ShipBestDock;         /* 0x00406A30 */
    s->navalTransport.assignDock = ShipAssignDock;          /* 0x004A45D0 */
    s->navalTransport.enqueueForBuilding = ShipEnqueue;     /* 0x004A4340 */
    s->navalTransport.landFarthestOnLine = TransportLandLine;
    s->navalTransport.nearestFreeLand = WalkerNearest;      /* 0x004AD880 */
    s->navalTransport.legionMoveTo = TransportLegionMove;
    s->navalTransport.findNearestEnemy = ShipNearestEnemy; /* 0x004BCD60 */
    s->navalTransport.targetDirection = SoldierTargetDirection; /* 0x0051CD80 */
    s->boatDock = (BoatDockContext){.walkers = v->walkers, .properties = properties,
        .buildings = (BoatDockBuilding *)(void *)v->buildings,
        .mapResultX = surface->areaX, .mapResultY = surface->areaY, .userData = s,
        .moveTicks = GathererMove, .removeRoute = WalkerDetachSlot, .isDocked = NavalDocked,
        .waterTileNextTo = FerryWaterNextTo, .findClosest = NavalClosest,
        .generalDirection = ShipGeneralDirection, .pickEscapePoint = NavalEscape};
    s->warshipHelpers = (WarshipHelpersLive){.userData = s,
        .waterTileNextTo = ShipWaterNext, .detachSlot = WalkerDetachSlot,
        .updateBoatSpeed = NavalMoveShip, .orderRank = ShipOrderRank,
        .findBestDock = ShipBestDock, .assignDock = ShipAssignDock, .enqueue = ShipEnqueue,
        .findEnemy = ShipFindEnemy, .fireProjectile = HunterProjectile,
        .nearestEnemy = ShipNearestEnemy, .targetDirection = SoldierTargetDirection,
        .generalDirection = NavalDirection, .resultX = surface->areaX,
        .resultY = surface->areaY, .walkerTypeStats = stats, .routeBytes = routeBytes,
        .buildings = v->buildings, .walkers = v->walkers};
    s->warshipPatrol = (WarshipPatrolLiveState){.walkers = v->walkers, .properties = properties,
        .projectiles = &s->projectiles, .slotWalkers = s->ferry.slotWalkers,
        .distanceDx = &s->g.distanceX, .distanceDy = &s->g.distanceY,
        .enemyX = ResultCellX(s), .enemyY = ResultCellY(s),
        .enemyBestDistance = &s->g.rangedLimit, .userData = s, .moveShip = NavalMoveShip,
        .moveToAttack = shipMoveToAttack};
    s->transportShip = (TransportShipLive){.userData = s,
        .floodMoveToDry = ShipFloodMove, .waterTileNextTo = FerryWaterNextTo,
        .scaleToPercent = NavalPercent, .assignDock = ShipAssignDock,
        .sink = ShipTransportSink, .waitAtBuilding = ShipWaitAtBuilding,
        .moveToDock = shipMoveToDock, .evade = shipEvade,
        .sailToDock = shipSailToDock, .sailToLegion = shipSailToLegion,
        .sailToLanding = shipSailToLanding, .docked = ShipDocked,
        .moveTicks = GathererMove, .removeRoute = WalkerDetachSlot,
        .sweepHasPassed = FerrySwept, .floodWorld = s->floodEnd.world,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = surface->areaX, .resultY = surface->areaY,
        .exitPointX = exitX, .exitPointY = exitY, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .selectedTransport = s->selectedTransport != NULL ? s->selectedTransport : &s->g.selectedTransport,
        .selectedTransportActive = s->transportActive != NULL ? s->transportActive : &s->g.transportSelected,
        .sailImage = &groups[73][0], .sinkImage = &groups[74][0], .idleImage = &groups[75][0],
        .wreckImage = &groups[588][0], .markerImage = &groups[495][0],
        .sweptSailImage = &groups[702][0], .sweptSinkImage = &groups[703][0],
        .sweptIdleImage = &groups[704][0], .walkerTypeStats = stats,
        .buildings = v->buildings, .walkers = v->walkers};
    s->warship = (WarshipLive){.userData = s, .removeRoute = WalkerDetachSlot,
        .waterTileNextTo = FerryWaterNextTo, .scaleToPercent = NavalPercent,
        .assignDock = ShipAssignDock, .sink = NavalSink, .waitAtWharf = shipWaitAtWharf,
        .fireAtEnemy = ShipFire, .sailToDestination = shipSailToDestination,
        .moveToAttack = shipMoveToAttack, .patrol = shipPatrol,
        .evade = shipWarshipEvade, .returnToDock = shipReturnToDock,
        .faceEnemy = ShipFaceEnemy, .attackShip = shipAttackShip,
        .moveTicks = GathererMove, .refreshRoute = ShipRefreshRoute,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .players = (uint8_t *)(void *)v->players,
        .resultX = surface->areaX, .resultY = surface->areaY,
        .exitPointX = exitX, .exitPointY = exitY, .orientation = surface->orientation,
        .selectedWarship = s->selectedWarship != NULL ? s->selectedWarship : &s->g.selectedWarship,
        .selectedWarshipActive = s->warshipActive != NULL ? s->warshipActive : &s->g.warshipSelected,
        .sailImage = &groups[180][0], .sinkImage = &groups[181][0], .idleImage = &groups[182][0],
        .wreckImage = &groups[588][0], .markerImage = &groups[495][0],
        .walkerTypeStats = stats, .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[77] = HostTransportShipAction;
    walkerActions[78] = HostWarshipAction;
}

static int WalkerGenerationStep(WindowsSimulation *s)
{
    const ScenarioPlayerRuntime *player;
    if (!s->generationBound) return 0;
    player = &s->saved->view.players[*s->tick.currentPlayer];
    s->g.floodState = MissionSceneFloodState(s->scene); /* 0x00D386D4 */
    s->genFarm.day = *s->generation.marketTick;                     /* 0x0078D7C4 */
    s->genFarm.floodState = s->g.floodState;
    memcpy(&s->genFarm.osirisDoubleFarmYield, &player->osirisDoubleFarmYield, 4); /* 0x00EA6204 */
    WalkerGenerationLive(&s->generation);
    return 1;
}
#undef SIM

/* ---- bazaar buyer, type 39 ---- */

static WindowsSimulation *buyerOwner;

static void BuyerFindSources(int32_t walker, int32_t building) /* 0x00456760 */
{
    BazaarFindSources(&buyerOwner->bazaarSources, &buyerOwner->bazaarSourceOps,
        walker, building);
}

static void BuyerShop(void *data, int32_t walker, int32_t bazaar, int32_t source) /* 0x00496060 */
{
    BuyerDispatchAndChooseNext(&((WindowsSimulation *)data)->buyerNext,
        walker, bazaar, source);
}

static void HostMarketBuyerAction(void *data)
{
    WalkerMarketBuyerActionLive(&((WindowsSimulation *)data)->marketBuyer);
}

static void BindMarketBuyer(WindowsSimulation *s, const int32_t (*groups)[2],
    const BuildingStorageRecord *storages)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    uint8_t *players = (uint8_t *)(void *)v->players;
    const MarketStorageSearchContext *m = &s->genMarketSearch;
    if (m->slotCount == NULL || s->ferry.slotWalkers == NULL) return;
    buyerOwner = s;
    s->bazaarSources = (BazaarSourceContext){.buildings = (uint8_t *)(void *)v->buildings,
        .walkers = (const uint8_t *)(const void *)v->walkers,
        .storages = (const uint8_t *)(const void *)storages + 4, /* 0x007900BC */
        .storageCount = m->slotCount, .players = players,
        .currentPlayer = s->tick.currentPlayer,
        .editorActive = &s->g.foodEditorActive,
        .distanceX = m->distanceX, .distanceY = m->distanceY,
        .mapGridStart = m->gridStart, .counts = s->marketScratch.counts,
        .tiles = (int32_t (*)[4000])(void *)s->marketScratch.tiles,
        .sources = (int32_t (*)[4000])(void *)s->marketScratch.storages,
        .selected = s->marketScratch.nearest};
    s->bazaarSourceOps = (BazaarSourceOperations){.userData = s,
        .storageAmount = CartStorageAmount, .nearestTile = closestRoad,
        .followLink = CartFollowLink};
    s->buyerLoad = (BuyerLoadContext){.walkers = v->walkers, .buildings = v->buildings,
        .bazaars = (const BazaarStockRecord *)(const void *)v->buildings,
        .players = (const BuyerPlayerStockpile *)(const void *)players,
        .currentPlayer = s->tick.currentPlayer, .create = &s->walkerCreate,
        .storage = &s->cart.stock,
        .granaries = (volatile HouseEconomyRecord *)(void *)v->buildings,
        .granaryBanks = (volatile GranaryResourceBank *)(void *)
            v->players->granaryFoodTotals}; /* 0x00EA60AC */
    s->buyerDispatch = (BuyerDispatchContext){.walkers = v->walkers,
        .slotWalkers = s->ferry.slotWalkers,
        .currentWalker = s->walkerCycle.currentWalker, .userData = &s->buyerLoad,
        .loadFood = BuyerLoadFoodCallback,
        .loadGoods = BuyerLoadGoodsCallback};
    s->buyerDestination = (BuyerDestinationContext){.walkers = v->walkers,
        .buildings = v->buildings, .road = MissionSceneRoadAccess(s->scene)};
    s->buyerNext = (BuyerNextStopBindings){.dispatch = &s->buyerDispatch,
        .destination = &s->buyerDestination, .buildings = v->buildings,
        .sourceByResource = s->marketScratch.nearest, .releasePrevious = BuyerFindSources};
    s->marketBuyer = (MarketBuyerLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .move = GathererMove, .detachSlot = WalkerDetachSlot,
        .queuedForFerry = CartFerry, .shop = BuyerShop,
        .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .imageGroups = groups, .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[39] = HostMarketBuyerAction;
}

static void BindTraders(WindowsSimulation *s, const int32_t (*groups)[2],
    const BuildingStorageRecord *storages)
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    int32_t *exportable = Native(s, SceneNativeResourceExportable, 36u * 4u), *importable = Native(s, SceneNativeResourceImportable, 36u * 4u);
    s->tradePrices = Native(s, SceneNativeResourcePrices, 36u * 8u);
    if (s->tradePrices == NULL || s->walkerCreate.traderRecords == NULL ||
        s->warehouse.buildings == NULL || s->storageDistance.differenceX == NULL) return;
    s->tradeChecks = (WalkerPhraseContext){.walkers = v->walkers, .buildings = v->buildings,
        .players = (WalkerPhrasePlayer *)(void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .models = s->host->buildingModels,
        .storages = storages,
        .traders = (const WalkerPhraseTrader *)(const void *)v->empireCities, /* 0x0077DE00 */
        .routeLimits = Native(s, SceneNativeTradeLimits, 20u * 36u * 4u),
        .routeTraded = Native(s, SceneNativeTradeTraded, 20u * 36u * 4u),
        .exportKeep = MissionSceneExportKeep(s->scene)}; /* 0x00775810 */
    if (s->tradeChecks.routeLimits == NULL || s->tradeChecks.routeTraded == NULL ||
        s->tradeChecks.exportKeep == NULL) return;
    s->traderYardOps = (TraderYardOperations){.userData = s,
        .canExport = TradeCanExport, .canImport = TradeCanImport,
        .yardCanImport = TradeYardCanImport, .yardCanExport = TradeYardCanExport,
        .distance = WarehouseDistance, .roadAccess = CartRoadAccess};
    s->traderYard = (TraderYardContext){.buildings = (const uint8_t *)(const void *)v->buildings,
        .walkers = (const uint8_t *)(const void *)v->walkers,
        .players = (uint8_t *)(void *)v->players, .currentPlayer = s->tick.currentPlayer,
        .storagePolicies = storages[0].resourceState, /* 0x007900C2 */
        .storageSlotFlags = &storages[0].emptyAll, /* 0x007900C1 */
        .exportable = exportable != NULL ? exportable : s->tradeScratch[0],
        .importable = importable != NULL ? importable : s->tradeScratch[1],
        .roadX = surface->areaX, .roadY = surface->areaY};
    s->trader = (TraderWalkerLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .move = GathererMove, .detachSlot = WalkerDetachSlot,
        .queuedForFerry = CartFerry, .yardSearch = TraderYard,
        .storageCanExport = TraderCanExport, .storageCanImport = TraderCanImport,
        .tradeExport = TraderExport, .tradeImport = TraderImport,
        .recordBought = TraderBought, .recordSold = TraderSold,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = surface->areaX, .resultY = surface->areaY,
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer,
        .traders = (const uint8_t *)(const void *)v->empireCities, /* 0x0077DE00 */
        .routeTraded = (int32_t *)(uintptr_t)s->tradeChecks.routeTraded,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .imageGroups = groups, .corpseOffsets = walkerCorpseOffsets,
        .cartOffsets = warehouseCartOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    /* Caravan export 0x0045D010 and import 0x0045D370: prices 0x005D2C48, the
       route rules, withdraw 0x0045B4D0 and delivery over the cart storage cells. */
    s->warehouse.prices = s->tradePrices;
    s->warehouse.tradeRules = &s->tradeChecks;
    s->warehouse.withdraw = &s->cart.stock;
    s->warehouse.deliver = &s->cart.storage;
    walkerActions[19] = HostTradeCaravanAction;
    walkerActions[58] = HostNativeTraderAction;
    BindDockPusher(s, groups, storages);
    BindWalkerGeneration(s, groups, storages, Native(s, SceneNativeHighestBuilding, 4),
        Native(s, SceneNativeLegionCount, 4));
    BindShips(s, groups);
    BindMarketBuyer(s, groups, storages);
}

static void BindCart(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    const CityBuildingCounts *counts = MissionSceneCounts(s->scene);
    struct FloodWorld *world = MissionSceneFloodWorld(s->scene);
    const int32_t *highest = Native(s, SceneNativeHighestBuilding, 4);
    const int32_t *legions = Native(s, SceneNativeLegionCount, 4);
    const uint8_t *networks = MissionSceneRoadRegions(s->scene); /* 0x00A76AEC */
    const SceneRouting *routing = MissionSceneRouting(s->scene);
    const BuildingStorageRecord *storages = Native(s, SceneNativeStorageRecords, 0xc4u);
    uint8_t *flags = Native(s, SceneNativeTutorialFlags, 26);
    ScenarioPlayerRuntime *const p0 = v->players; /* player 0 */
    if (surface == NULL || geometry == NULL || counts == NULL || world == NULL || highest == NULL ||
        legions == NULL || networks == NULL || routing == NULL || storages == NULL || flags == NULL ||
        s->lifecycle.roadAccess == NULL || s->walkerCreate.ferryQueues == NULL) return;
    s->cart.tutorialFlags = flags;
    s->cart.image = (CartImageContext){.walkers = v->walkers,
        .groups = (const CartImageGroup *)(const void *)groups,
        .defaultImage = &groups[116][0], .specialImage = &groups[145][0]};
    s->cart.industryOps = (IndustryDeliveryOperations){.userData = s,
        .resourceBlocked = ProductionResourceBlocked, .nearest = CartNearest,
        .roadAccess = CartRoadAccess};
    s->cart.industry = (IndustryDeliveryContext){.buildings = (uint8_t *)(void *)v->buildings,
        .highestBuilding = highest, .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .mapGridStart = &geometry->gridStart,
        .candidateCount = &s->g.candidateCount, .candidateTiles = s->g.candidateTiles,
        .candidateBuildings = s->g.candidateBuildings,
        .roadX = surface->areaX, .roadY = surface->areaY,
        .workshopCount = (const int32_t *)(const void *)&counts->active[95], /* 0x007058B8 */
        .monumentSites = legions};
    s->cart.storageOps = (StorageDestinationOperations){.userData = s,
        .followLink = CartFollowLink, .storageAmount = CartStorageAmount,
        .roadAccess = CartRoadAccess, .nearest = CartNearest};
    s->cart.foodOps = (FoodDestinationOperations){.userData = s,
        .granaryRoadAccess = CartGranaryRoadAccess, .nearest = CartFoodNearest};
    s->cart.food = (FoodDestinationContext){
        .base = {.buildings = (const uint8_t *)(const void *)v->buildings,
            .highestBuilding = highest,
            .storagePolicies = storages[0].resourceState, /* 0x007900C2 */
            .modelWorkers = &s->host->buildingModels[0].laborers,        /* 0x00705EB8 */
            .understaffed = &s->cart.understaffed,
            .roadX = surface->areaX, .roadY = surface->areaY,
            .mapGridStart = &geometry->gridStart, .candidateCount = &s->g.candidateCount,
            .candidateTiles = s->g.candidateTiles,
            .candidateBuildings = s->g.candidateBuildings},
        .editorActive = NativeOr(s, SceneNativeFoodEditor, 4, &s->g.foodEditorActive),
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .walkers = (uint8_t *)(void *)v->walkers,
        .granaries = (uint8_t *)(void *)v->buildings};
    s->cart.destination = (DeliveryDestinationLive){.walkers = v->walkers, .userData = s,
        .industryCity = CartIndustryCity, .industryDelivery = CartIndustry,
        .storageDelivery = CartStorageYard, .foodDelivery = CartGranary};
    s->cart.finish = (DeliveryFinishLiveState){.buildings = v->buildings,
        .destination = &s->cart.destination, .resultX = surface->areaX,
        .resultY = surface->areaY};
    s->cart.stock = (StorageWithdrawContext){.buildings = v->buildings,
        .withdrawn = (uint32_t *)(void *)p0->resourcesWithdrawn, .stored = (uint32_t *)(void *)p0->resourcesStored,
        .tileImages = surface->imageIds, .pileImageFirst = &s->host->spriteTags[StoragePileTag].imageIndex,
        .extendedPileImageFirst = &s->host->spriteTags[StorageExtendedPileTag].imageIndex,
        .emptyImage = &s->host->spriteTags[StorageEmptyTag].imageIndex, .cityCursor = (int16_t *)(void *)&p0->storageCityCursor};
    s->cart.storage = (CityUndoStorageContext){.buildings = v->buildings,
        .storages = storages, .highestBuildingId = highest,
        .currentPlayer = s->tick.currentPlayer, .stock = &s->cart.stock};
    BindWarehouseman(s, groups, storages, highest, networks);
    BindTraders(s, groups, storages);
    s->cart.live = (CartPusherLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .cartImage = CartImage, .removeRoute = WalkerDetachSlot,
        .chooseDestination = CartChoose, .moveTicks = GathererMove,
        .followLink = CartFollowLink, .storageDeliver = CartStorageDeliver,
        .granaryAdd = CartGranaryAdd, .workshopAdd = CartWorkshopAdd,
        .recruiterAdd = CartRecruiterAdd, .finish = CartFinish, .isFarm = CartIsFarm,
        .farmOccupied = CartFarmOccupied, .queuedForFerry = CartFerry,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .floodState = &world->state,
        .understaffed = &s->cart.understaffed, .resultX = surface->areaX,
        .resultY = surface->areaY, .roadNetworks = networks,
        .landRouting = routing->citizen, /* 0x00EE0C50 */
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = s->tick.currentPlayer, .imageGroups = groups,
        .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[4] = CartAction;
}
#undef CART

/* ---- tax collector 7 (0x0048C2B0), architect 8 (0x0048C6A0) ---- */

static void TaxCollectorAction(void *data)
{
    WalkerTaxCollectorActionLive(&((WindowsSimulation *)data)->crossRoamer);
}

static void ArchitectAction(void *data)
{
    WalkerArchitectActionLive(&((WindowsSimulation *)data)->crossRoamer);
}

static int32_t EntertainerVenue(void *data, int32_t walker) /* 0x00467450 */
{
    return EntertainerDetermineDestination(
        &((WindowsSimulation *)data)->entertainerVenue, walker);
}

static void EntertainerShowDays(void *data, int32_t walker) /* 0x00468530 */
{
    WindowsSimulation *s = data;
    EntertainerUpdateShowDays(s->saved->view.walkers, s->saved->view.buildings, walker);
}

static void HostEntertainerAction(void *data)
{
    WalkerEntertainerActionLive(&((WindowsSimulation *)data)->entertainer);
}

static void BindCrossRoamers(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SceneRouting *routing = MissionSceneRouting(s->scene);
    if (surface == NULL || routing == NULL) return;
    s->crossRoamer = (CrossCountryRoamerLive){.userData = s, .melee = WalkerMelee,
        .corpseTick = GathererWait, .roadWithin = CriminalRoadWithin,
        .crossCountrySetup = MiscCrossCountry, .crossCountryAdvance = SpearAdvance,
        .patrolTarget = MiscPatrol, .roamTicks = RoamUpdate, .moveTicks = GathererMove,
        .currentWalker = s->walkerCycle.currentWalker, .resultX = surface->areaX,
        .resultY = surface->areaY, .buildingGrid = routing->buildingIds,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .imageGroups = groups, .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[7] = TaxCollectorAction;
    walkerActions[8] = ArchitectAction;
    {
        const int32_t *highest = Native(s, SceneNativeHighestBuilding, 4);
        const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
        if (highest == NULL || geometry == NULL || s->walkerCreate.ferryQueues == NULL) return;
        s->entertainerVenue = (EntertainerDestinationContext){.walkers = v->walkers,
            .buildings = v->buildings, .highestBuildingId = highest,
            .smallListCount = NativeOr(s, SceneNativeWellCount, 4,
                &s->g.wellCount), /* 0x0078D7F0 */
            .candidateCount = &s->g.candidateCount, .candidateTiles = s->g.candidateTiles,
            .candidateBuildings = s->g.candidateBuildings,
            .gridOrigin = &geometry->gridStart, .routing = &s->landRouting, .userData = s,
            .addRouteToClosest = CartFoodNearest};
        s->entertainer = (EntertainerLive){.userData = s, .melee = WalkerMelee,
            .corpseTick = GathererWait, .roadWithin = CriminalRoadWithin,
            .crossCountrySetup = MiscCrossCountry, .crossCountryAdvance = SpearAdvance,
            .findVenue = EntertainerVenue, .updateShowDays = EntertainerShowDays,
            .removeRoute = WalkerDetachSlot, .roamTicks = RoamUpdate,
            .moveTicks = GathererMove, .queuedForFerry = CartFerry,
            .currentWalker = s->walkerCycle.currentWalker, .resultX = surface->areaX,
            .resultY = surface->areaY, .orientation = surface->orientation,
            .imageDirection = &s->g.walkerDirection, .imageGroups = groups,
            .walkerTypeStats = s->crossRoamer.walkerTypeStats,
            .buildings = v->buildings, .walkers = v->walkers};
        walkerActions[15] = walkerActions[16] = walkerActions[17] = walkerActions[18] =
            walkerActions[105] = HostEntertainerAction;
    }
}

static void BindMisc(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    const int32_t *limit = Native(s, SceneNativeMummyLimit, 4), *plague = Native(s, SceneNativeSoundCountdownSecond, 4);
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figureModels + 4); /* 0x007090D0 */
    if (limit == NULL || plague == NULL) return;
    s->miscGroups = groups;
    s->patrol = (GodEffectContext){
        .buildings = (GodEffectBuilding *)(void *)v->buildings,
        .walkers = (GodEffectWalker *)(void *)v->walkers,
        .roadMap = MissionSceneAccessMap(s->scene),
        .mapWidth = &s->g.mapWidth, .mapHeight = &s->g.mapHeight};
    s->mummy = (MummyLive){.userData = s, .corpseTick = GathererWait,
        .create = NavalCreate, .initRoaming = MiscPatrol, .melee = WalkerMelee,
        .roadWithin = CriminalRoadWithin, .roamTicks = RoamUpdate,
        .random = s->host->gameRandomGenerator,
        .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .mummyLimit = limit, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .walkImage = &groups[699][0],
        .deathImage = &groups[700][0], .attackImage = &groups[701][0], .walkers = v->walkers};
    s->plagueCitizen = (PlagueCitizenLive){.userData = s,
        .roadWithin = CriminalRoadWithin, .setCrossCountry = MiscCrossCountry,
        .moveCrossCountry = SpearAdvance, .initRoaming = MiscPatrol,
        .roamTicks = RoamUpdate, .currentWalker = s->walkerCycle.currentWalker,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .shadowImage = &groups[116][0], .citizenImage = &groups[242][0],
        .deathImage = &groups[244][0], .corpseOffsets = walkerCorpseOffsets,
        .buildingGrid = routing->buildingIds, .buildings = v->buildings,
        .walkers = v->walkers};
    s->showmanRetire = (ShowmanRetireLive){
        .currentWalker = s->walkerCycle.currentWalker, .walkers = v->walkers};
    s->frog = (FrogLive){.userData = s, .corpseTick = GathererWait,
        .roadWithin = CriminalRoadWithin, .moveTicks = GathererMove,
        .removeRoute = WalkerDetachSlot, .setCrossCountry = MiscCrossCountry,
        .moveCrossCountry = SpearAdvance, .spawnDisplaced = MiscDisplaced,
        .outputDebug = MiscDebug, .currentWalker = s->walkerCycle.currentWalker,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .plagueCountdown = plague, .resultX = ResultCellX(s),
        .resultY = ResultCellY(s), .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .walkImage = &groups[681][0],
        .deathImage = &groups[684][0], .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = stats, .random = s->host->gameRandomGenerator,
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[22] = HostProtestorAction;
    walkerActions[97] = showmanRetireAction;
    walkerActions[98] = plagueCitizenAction;
    walkerActions[106] = frogAction;
    walkerActions[109] = mummyAction;
}

/* ---- constable 88 (0x004ABE40), magistrate 89 (0x004AC450), festival
   priest 91 (0x004ACEB0) ---- */

static int32_t LawFirstTarget(void *data, int32_t x, int32_t y, const int32_t *offsets,
    int32_t count) /* 0x00518B30 */
{
    return MapRoutingCitizenFindFirstOfAny(
        MissionSceneRouteSearch(Sim(data)->scene), x, y, offsets, count);
}

static void LawEngage(void *data, int32_t walker) /* 0x0048E6F0 */
{
    WindowsSimulation *s = Sim(data);
    const ScenarioPlayerRuntime *player = &s->saved->view.players[*s->tick.currentPlayer];
    int32_t breach;
    memcpy(&breach, &player->lawBreach, sizeof breach); /* 0x00EA5DB4 */
    (void)ConstableTryEngageEnemy(s->saved->view.walkers, s->ferry.slotWalkers,
        walker, breach, (int32_t)*s->soldierFormations.totals[3], &s->g.enemyCount,
        &s->g.rangedLimit, s->g.enemyIds, s->g.enemyOffsets, &s->g.distanceX,
        &s->g.distanceY, LawFirstTarget, s);
}

static int32_t LawTargetLost(void *data, int32_t walker) /* 0x004B46B0 */
{
    return (int32_t)WalkerLinkedTargetValid(Sim(data)->saved->view.walkers, walker);
}

static void ConstableAction(void *data)
{
    WalkerSoundRefresh(Sim(data));
    WalkerConstableActionLive(&Sim(data)->constable);
}

static void MagistrateAction(void *data)
{
    WalkerSoundRefresh(Sim(data));
    WalkerMagistrateActionLive(&Sim(data)->magistrate);
}

static void HostFestivalPriestAction(void *data)
{
    WindowsSimulation *s = Sim(data);
    const ScenarioPlayerRuntime *player = &s->saved->view.players[*s->tick.currentPlayer];
    s->festivalPriest.festivalX = (const int32_t *)(const void *)&player->festivalSquareX;
    s->festivalPriest.festivalY = (const int32_t *)(const void *)&player->festivalSquareY;
    WalkerFestivalPriestActionLive(&s->festivalPriest);
}

static void BindLaw(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    const uint8_t *models = (const uint8_t *)s->host->figureModels; /* 0x007090CC */
    if (s->soldierFormations.totals[3] == NULL ||
        MissionSceneRouteSearch(s->scene) == NULL) return;
    s->constable = (ConstableLive){.userData = s, .lookForCriminals = LawEngage,
        .playSound = SoldierSound, .melee = WalkerMelee, .corpseTick = GathererWait,
        .roadWithin = CriminalRoadWithin, .setCrossCountry = MiscCrossCountry,
        .moveCrossCountry = SpearAdvance, .initRoaming = MiscPatrol,
        .roamTicks = RoamUpdate, .removeRoute = WalkerDetachSlot,
        .moveTicks = GathererMove, .targetLost = LawTargetLost,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = ResultCellX(s), .resultY = ResultCellY(s),
        .buildingGrid = routing->buildingIds, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .walkImage = &groups[59][0],
        .deathImage = &groups[60][0], .attackImage = &groups[61][0],
        .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = (const int32_t *)(const void *)(models + 4), /* 0x007090D0 */
        .buildings = v->buildings, .walkers = v->walkers};
    s->magistrate = (MagistrateLive){.common = s->constable,
        .walkImage = &groups[251][0], .deathImage = &groups[252][0]};
    s->festivalPriest = (FestivalPriestLive){.userData = s, .moveTicks = GathererMove,
        .removeRoute = WalkerDetachSlot, .templeGod = TickGroup, .crtRandom = s->random,
        .currentWalker = s->walkerCycle.currentWalker, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection, .imageGroups = &groups[0][0],
        .walkerTypeSpeeds = &s->host->figureModels[0].speed, /* 0x007090EC */
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[88] = ConstableAction;
    walkerActions[89] = MagistrateAction;
    walkerActions[91] = HostFestivalPriestAction;
}

/* ---- sled 86 (0x004AB980), sled puller 96 (0x004AF2C0) ---- */

/* 0x005700F4, four rows of three grid offsets, read from the pinned EXE. */
static const int32_t monumentNeighborOffsets[12] = {
    458, 2, 456, 454, 456, -2, -458, -2, -456, -454, -456, 2};

/* 0x005DF72C */
static const char monumentFollowText[] = "follow_figure_closely following off pyramid\r\n";

static void MonumentDebug(const char *text) /* OutputDebugStringA */
{
    WindowsDiagnosticLog(text);
}

static int32_t SledOfPuller(void *data, int32_t walker, int32_t *depth) /* 0x004A34F0 */
{
    return WalkerFindChainType55(Sim(data)->saved->view.walkers, walker, depth);
}

static void SledFollow(void *data, int32_t walker, int32_t leader, int32_t steps,
    int32_t delay) /* 0x004B23C0 */
{
    WalkerFollowCloselyLive(&Sim(data)->follower, walker, leader, steps, delay);
}

static void HostSledAction(void *data)
{
    WalkerSledActionLive(&Sim(data)->sled);
}

static void SledPullerAction(void *data)
{
    WalkerSledPullerActionLive(&Sim(data)->sledPuller);
}

static void BindSleds(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    const int32_t *style = MissionScenePyramidStyle(s->scene); /* 0x005E4EF4 */
    if (style == NULL) return;
    s->monumentMotion = (MonumentWorkerMotionContext){.walkers = v->walkers,
        .buildings = v->buildings, .currentWalkerId = s->walkerCycle.currentWalker,
        .tileChains = &s->tileChain,
        .mapOrigin = (const uint32_t *)(const void *)&geometry->gridStart,
        .viewOrientation = (const uint32_t *)(const void *)surface->orientation,
        .pyramidStyle = (const uint32_t *)(const void *)style,
        .buildingIdGrid = routing->buildingIds, .neighborOffsets = monumentNeighborOffsets,
        .pyramidPartCounts = pyramidPartCounts,
        .mastabaPartCounts = mastabaPartCounts,
        .pyramidShapes = (const int32_t *)(const void *)
            &pyramidImageInitialData.regular[0][0], /* 0x005E4EF8 */
        .mastabaShapes = (const int32_t *)(const void *)
            &pyramidImageInitialData.mastaba[0][0]}; /* 0x005E6578 */
    s->follower = (FollowerLive){.walkers = v->walkers, .chain = &s->tileChain,
        .monument = &s->monumentMotion, .mapBase = &geometry->gridStart,
        .terrain = v->terrain, .bridge = v->buildingDamageGrid, /* 0x00ADC36C */
        .debugText = monumentFollowText, .debug = MonumentDebug};
    s->sled = (SledLive){.userData = s, .sledOfPuller = SledOfPuller,
        .followClosely = SledFollow, .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .imageGroups = &groups[0][0], .walkers = v->walkers};
    s->sledPuller = (SledPullerLive){.userData = s, .sledOfPuller = SledOfPuller,
        .followClosely = SledFollow, .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .pullImage = &groups[160][0],
        .walkImage = &groups[161][0], .walkers = v->walkers};
    walkerActions[86] = HostSledAction;
    walkerActions[96] = SledPullerAction;
}

/* ---- guild builders: carpenter 79 (0x004A7600), bricklayer 80 (0x004A7EA0),
   stonemason 81 (0x004A8800) ---- */

/* Constant delays at 0x005E4EE8/0x005E4EEC/0x005E4EF0; the pinned executable
   only reads them. */
static const int32_t guildBuildDelays[3] = {41, 69, 40};

/* The native qsort compare 0x004F24B0 and the pyramid finder 0x004F0190 take
   no context; they read the simulation's globals. */
static WindowsSimulation *guildBuilderSimulation;

static int FrontierCompare(const void *left, const void *right) /* 0x004F24B0 */
{
    WindowsSimulation *s = guildBuilderSimulation;
    const PyramidSummaryContext *summary = s->pyramidSelection.summary;
    return PyramidFrontierCompare(&s->frontierSort, s->saved->view.buildings,
        (uint32_t)*summary->style,
        (const MonumentLayoutPair *)(const void *)
            &pyramidWorkWords[PyramidWorkPyramidPairs],
        (const MonumentLayoutPair *)(const void *)
            &pyramidWorkWords[PyramidWorkMastabaPairs],
        left, right);
}

static void FrontierSort(void *data, int32_t *parts, uint32_t count) /* 0x00562069 */
{
    guildBuilderSimulation = data;
    CrtQsort(parts, count, sizeof parts[0], FrontierCompare);
}

static int32_t BuilderFindJob(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC140 */
{
    return LaborerFindMonumentJob(&((WindowsSimulation *)data)->laborerDispatch,
        x, y, walker);
}

static int32_t PyramidAssign(void *data, int32_t a, int32_t b, int32_t walker,
    int32_t mode) /* 0x004EFE30 */
{
    return PyramidAssignWorker(&((WindowsSimulation *)data)->pyramidAssign,
        a, b, walker, mode);
}

static int32_t BricklayerFindJob(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC480 */
{
    return PyramidDispatchWorkerMode0(
        &((WindowsSimulation *)data)->pyramidDispatch, x, y, walker);
}

static int32_t PriorityPyramid(int32_t x, int32_t y, int32_t walker) /* 0x004F0190 */
{
    return PyramidAssignWorkerMode1(&guildBuilderSimulation->pyramidDispatch,
        x, y, walker);
}

static int32_t PriorityTombE5(void *data, int32_t x, int32_t y, int32_t walker) /* 0x00545BE0 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    return TombFindWorkE5(&s->monumentLaborer, &s->tombJobs[0], walker);
}

static int32_t PriorityTombEa(void *data, int32_t x, int32_t y, int32_t walker) /* 0x005590C0 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    return TombFindWorkEa(&s->monumentLaborer, &s->tombJobs[1], walker);
}

static int32_t PriorityTombEb(void *data, int32_t x, int32_t y, int32_t walker) /* 0x00556430 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    return TombFindWorkEb(&s->monumentLaborer, &s->tombJobs[2], walker);
}

static int32_t PriorityTombEc(void *data, int32_t x, int32_t y, int32_t walker) /* 0x0054FB40 */
{
    WindowsSimulation *s = data;
    (void)x; (void)y;
    return TombFindWorkEc(&s->monumentLaborer, &s->tombJobs[3], walker);
}

static int32_t StonemasonFindJob(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004BC1E0 */
{
    guildBuilderSimulation = data;
    return LaborerFindPriorityJob(&((WindowsSimulation *)data)->laborerPriority,
        x, y, walker);
}

static void BuilderResetTravel(void *data, int32_t walker) /* 0x004F1CB0 */
{
    WindowsSimulation *s = data;
    MonumentWorkerResetTravel(s->saved->view.walkers, s->saved->view.buildingIds, walker);
}

static int32_t BuilderAdvanceTravel(void *data, int32_t walker, int32_t amount) /* 0x004F1D10 */
{
    return MonumentWorkerAdvanceTravel(&((WindowsSimulation *)data)->monumentMotion,
        walker, (int16_t)amount);
}

static void BuilderSnap(void *data, int32_t walker) /* 0x004F2410 */
{
    MonumentWorkerSnapToTarget(&((WindowsSimulation *)data)->monumentMotion, walker);
}

static void BuilderRamp(void *data, int32_t walker, int32_t mode, int32_t failed,
    int32_t ready) /* 0x004F04D0 */
{
    PyramidWalkerWalkOnRamp(&((WindowsSimulation *)data)->pyramidSelection,
        walker, mode, (uint8_t)failed, (uint8_t)ready);
}

static void BuilderSelectPiece(void *data, int32_t walker, int32_t refresh, int32_t failed,
    int32_t ready, int32_t travelling) /* 0x004F0EF0 */
{
    PyramidWorkerSelectPiece(&((WindowsSimulation *)data)->pyramidSelection,
        walker, (uint8_t)refresh, (uint8_t)failed, (uint8_t)ready, (uint8_t)travelling);
}

static void StonemasonArrive(void *data, int32_t walker) /* 0x004F2230 */
{
    PyramidStonemasonArrivePart(&((WindowsSimulation *)data)->pyramidSelection,
        walker);
}

static void BuilderPyramidWork(void *data, int32_t part, int32_t walker) /* 0x004EF3A0 */
{
    WindowsSimulation *s = data;
    PyramidCarpenterWorkTick(&s->pyramidConstruction, s->saved->view.walkers, part,
        walker);
}

static void BuilderBlockWork(void *data, int32_t part, int32_t walker) /* 0x004EEB60 */
{
    PyramidBlockWorkTickLive(&((WindowsSimulation *)data)->blockWork, part,
        walker);
}

static void BuilderTempleWork(void *data, int32_t a, int32_t b, int32_t phase) /* 0x004EEF10 */
{
    PyramidTempleWorkerLive(&((WindowsSimulation *)data)->templeWorker, a, b,
        (uint8_t)phase);
}

static void BuilderSphinxWork(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x00420130 */
{
    WindowsSimulation *s = data;
    (void)building;
    s->sphinxWork.stage = &s->saved->view.players[*s->tick.currentPlayer].sphinxStage;
    SphinxWalkerWorkTick(&s->sphinxWork, walker, (uint8_t)phase);
}

static void BuilderObeliskWork(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x004E5D10 */
{
    ObeliskWalkerWorkTick(&((WindowsSimulation *)data)->obeliskWork, building,
        walker, (uint8_t)phase);
}

/* Monument object vtable +0x20: library 0x0040EB90, caesareum 0x00417490 and
   lighthouse 0x004E6AE0. */
static void BuilderWorkTile(void *data, void *object, int32_t building, int32_t *x, int32_t *y)
{
    WindowsSimulation *s = data;
    const BuildingTypeRecord *buildings = s->saved->view.buildings;
    if (object == &s->complexJobs[2])
        (void)LibraryWorkTile(buildings, (const LibraryEntranceDefinition *)(const void *)
            &s->monumentImages->libraryObject.parts[0].preservedWord2, building, x, y); /* 0x006FD62C */
    else if (object == &s->complexJobs[0])
        (void)CaesareumWorkTile(buildings,
            *MissionSceneSurface(s->scene)->orientation, building, x, y);
    else if (object == &s->complexJobs[1])
        (void)LighthouseWorkTile(buildings, building, x, y);
}

static void BuilderCaesareumSpot(void *data, int32_t building, int32_t walker,
    uint8_t done) /* 0x00420E20 */
{
    CaesareumWalkerWorkTickSpot(&((WindowsSimulation *)data)->complexSpots[0],
        building, walker, done);
}

static void BuilderLighthouseSpot(void *data, int32_t building, int32_t walker,
    uint8_t done) /* 0x00421120 */
{
    LighthouseWalkerWorkTickSpot(&((WindowsSimulation *)data)->complexSpots[1],
        building, walker, done);
}

static void BuilderLibrarySpot(void *data, int32_t building, int32_t walker,
    uint8_t done) /* 0x004207E0 */
{
    LibraryWalkerWorkTickSpot(&((WindowsSimulation *)data)->complexSpots[2],
        building, walker, done);
}

static void BuilderUnboundWork(const char *monument)
{
    char line[96];
    snprintf(line, sizeof line, "LostTomb: %s work skipped (monument context unbound)\n", monument);
    WindowsDiagnosticLog(line);
}

static void BuilderSunTempleWork(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x00541DE0 */
{
    WindowsSimulation *s = data;
    if (s->sunTempleWork.images == NULL) {
        BuilderUnboundWork("sun temple");
        return;
    }
    SunTempleWalkerWorkTick(&s->sunTempleWork, building, walker, (uint8_t)phase);
}

static void BuilderMausoleumWork(void *data, int32_t building, int32_t walker,
    int32_t phase) /* 0x004E0050 */
{
    WindowsSimulation *s = data;
    if (s->monumentImages == NULL) {
        BuilderUnboundWork("mausoleum");
        return;
    }
    MausoleumWalkerWorkTick(&s->monumentImages->mausoleum, building, walker, (uint8_t)phase);
}

static void BuilderComplexWork(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase, const char *name,
    void (*tick)(MonumentStageContext *, void *, int32_t, int32_t, uint8_t))
{
    WindowsSimulation *s = data;
    if (s->monumentStage.caesareumParts == NULL || s->monumentStage.getWorkTile == NULL) {
        BuilderUnboundWork(name);
        return;
    }
    tick(&s->monumentStage, object, building, walker, (uint8_t)phase);
}

static void BuilderCaesareumWork(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00417940 */
{
    BuilderComplexWork(data, object, building, walker, phase, "caesareum",
        CaesareumWalkerWorkTick);
}

static void BuilderLighthouseWork(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x004E6E70 */
{
    BuilderComplexWork(data, object, building, walker, phase, "lighthouse",
        LighthouseWalkerWorkTick);
}

static void BuilderLibraryWork(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x0040F0D0 */
{
    BuilderComplexWork(data, object, building, walker, phase, "library",
        LibraryWalkerWorkTick);
}

static void BuilderAbuSimbelWork(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00401F50 */
{
    (void)object;
    AbuSimbelWalkerWorkTick(&((WindowsSimulation *)data)->abuSimbelWork,
        building, walker, (uint8_t)phase);
}

static void BuilderAbuSimbelFind(void *data, void *object, int32_t x, int32_t y, int32_t walker,
    int32_t mode) /* 0x00401ED0 */
{
    (void)object; (void)x; (void)y;
    (void)AbuSimbelFindBuildingForWalker(
        &((WindowsSimulation *)data)->monumentLaborer, walker, (uint8_t)mode);
}

static void BuilderRoyalTombWork(void *data, void *object, int32_t building, int32_t walker,
    int32_t phase) /* 0x00547E20 */
{
    RoyalTombWalkerWorkTick(&((WindowsSimulation *)data)->monumentStage,
        object, building, walker, (uint8_t)phase);
}

static void BuilderQueueRefresh(void *data, int32_t building) /* 0x004F60D0 */
{
    PyramidQueueSurfaceRefresh(
        MissionSceneSurface(((WindowsSimulation *)data)->scene), building);
}

static void BuilderPublishRefresh(void *data) /* 0x004F6130 */
{
    PyramidPublishSurfaceQueue(
        MissionSceneSurface(((WindowsSimulation *)data)->scene));
}

static uint8_t CaesareumBlocked(void *self, int32_t building) /* vtable +0x24, 0x00417590 */
{
    WindowsSimulation *s = self;
    return CaesareumMonumentWorkerActive(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static uint8_t LighthouseBlocked(void *self, int32_t building) /* vtable +0x24, 0x004E6B20 */
{
    WindowsSimulation *s = self;
    return LighthouseMonumentWorkerActive(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static uint8_t AbuSimbelBlocked(void *self, int32_t building) /* vtable +0x24, 0x00401B40 */
{
    WindowsSimulation *s = self;
    return AbuSimbelMonumentWorkerActive(s->saved->view.buildings,
        s->saved->view.walkers, building);
}

static uint8_t LibraryBlocked(void *self, int32_t building) /* vtable +0x24, 0x0040EC20 */
{
    WindowsSimulation *s = self;
    return LibraryMonumentWorkerActive(s->saved->view.buildings, s->saved->view.walkers,
        building);
}

static void HostCarpenterAction(void *data)
{
    WalkerCarpenterActionLive(&((WindowsSimulation *)data)->carpenter);
}

static void HostBricklayerAction(void *data)
{
    WalkerBricklayerActionLive(&((WindowsSimulation *)data)->bricklayer);
}

static void HostStonemasonAction(void *data)
{
    WalkerStonemasonActionLive(&((WindowsSimulation *)data)->stonemason);
}

static void HostLaborerAction(void *data)
{
    WalkerLaborerActionLive(&((WindowsSimulation *)data)->laborer);
}

static int32_t LaborerCreate(void *data, int32_t owner, int32_t type, int32_t x, int32_t y,
    int32_t direction) /* 0x004B4800 */
{
    return CreateWalker(data, (uint8_t)owner, type, x, y, (int8_t)direction);
}

static void HostLaborerArriveAtFarm(void *data, int32_t walker) /* 0x004BF920 */
{
    WindowsSimulation *s = data;
    const int32_t *locusts = (const int32_t *)(const void *)s->saved->destinations[40];
    LaborerArriveAtFarm(s->saved->view.walkers, s->saved->view.buildings,
        (const BuildingModelRecord *)(const void *)s->host->buildingModels,
        locusts != NULL ? *locusts : 0, walker);
}

static void LaborerTombParts(void *data, void *tomb, int32_t site) /* 0x00547B60 */
{
    RoyalTombUpdatePartImages(&((WindowsSimulation *)data)->monumentStage,
        tomb, site);
}

static void LaborerStorageReturn(void *data, int32_t player, int32_t building,
    int32_t resource, int32_t amount) /* 0x0045B2A0 */
{
    (void)CartStorageDeliver(data, player, building, resource, amount);
}

static uint8_t LaborerPyramidActive(void *data, int32_t building) /* 0x004EEA10 */
{
    WindowsSimulation *s = data;
    return PyramidWorkerClaimActive(s->laborerJobs.summary, building);
}

static uint8_t LaborerSunTempleActive(void *data, int32_t building) /* 0x00542110 */
{
    WindowsSimulation *s = data;
    return SunTempleMonumentWorkerActive(s->saved->view.buildings,
        s->saved->view.walkers, building);
}

static uint8_t LaborerMausoleumActive(void *data, int32_t building) /* 0x004E0530 */
{
    WindowsSimulation *s = data;
    return MausoleumMonumentWorkerActive(s->saved->view.buildings,
        s->saved->view.walkers, building);
}

static void LaborerLayoutTarget(void *data, int32_t walker, int32_t building) /* 0x004F3000 */
{
    (void)GenPyramidTarget(data, walker, building);
}

static void LaborerPairWithMason(void *data, int32_t walker) /* 0x004F2CF0 */
{
    PyramidLaborerPairWithMason(&((WindowsSimulation *)data)->pyramidSelection,
        walker);
}

static uint8_t LaborerPartnerWorking(void *data, int32_t walker) /* 0x004A9730 */
{
    return LaborerPartnerIsWorking(&((WindowsSimulation *)data)->laborerJobs,
        walker);
}

static uint8_t LaborerRouteHasGap(void *data, int32_t walker) /* 0x004F2BA0 */
{
    WindowsSimulation *s = data;
    const PyramidSummaryContext *summary = s->laborerJobs.summary;
    return MonumentWorkerRouteHasGap(s->saved->view.walkers, s->saved->view.buildings,
        s->saved->view.buildingIds, walker, (uint32_t)*summary->style, summary->partCounts,
        summary->mastabaPartCounts);
}

static uint8_t LaborerLevelTile(void *data, int32_t building, int32_t *x, int32_t *y,
    int32_t flag) /* 0x004F3370 */
{
    return GenLevelTile(data, building, x, y, (uint8_t)flag);
}

/* The laborer tests only AL of 0x004F4320, so the zero-extended level-tile
   result is enough here. */
static uint32_t LaborerLevelTileEax(void *data, int32_t building, int32_t *x, int32_t *y,
    uint8_t flag)
{
    return GenLevelTile(data, building, x, y, flag);
}

static uint8_t LaborerRetarget(void *data, int32_t walker) /* 0x004F4320 */
{
    WindowsSimulation *s = data;
    const PyramidRetargetLive c = {s->saved->view.walkers, s->saved->view.buildings,
        &MissionSceneGeometry(s->scene)->gridStart, s->saved->view.buildingIds,
        LaborerLevelTileEax, s};
    return (uint8_t)PyramidRetargetWorker(&c, walker);
}

static int32_t LaborerWaitingMason(void *data, int32_t building, int32_t flag) /* 0x004F29E0 */
{
    return GenWaitingMason(data, building, (uint8_t)flag);
}

static void LaborerBeginTravel(void *data, int32_t walker, int32_t building, int32_t position,
    int32_t select) /* 0x004F02F0 */
{
    MonumentWorkerBeginTravel(&((WindowsSimulation *)data)->monumentMotion,
        walker, building, (uint16_t)position, (uint8_t)select);
}

static uint8_t LaborerAdvanceTravel(void *data, int32_t walker, int32_t amount) /* 0x004F1D10 */
{
    return (uint8_t)BuilderAdvanceTravel(data, walker, amount);
}

static void LaborerDeliverBlock(void *data, int32_t walker) /* 0x004F2960 */
{
    PyramidLaborerDeliverBlock(&((WindowsSimulation *)data)->pyramidSelection,
        walker);
}

static void LaborerSunTempleFind(void *data, int32_t x, int32_t y, int32_t walker) /* 0x00542A80 */
{
    (void)x; (void)y;
    (void)SunTempleFindWorkForLaborer(&((WindowsSimulation *)data)->monumentLaborer,
        walker);
}

static void LaborerLibraryWork(void *data, int32_t building, int32_t walker, int32_t phase) /* 0x0040F0D0 */
{
    BuilderLibraryWork(data, &((WindowsSimulation *)data)->complexJobs[2], building,
        walker, phase);
}

static void LaborerLibraryFind(void *data, int32_t x, int32_t y, int32_t walker) /* 0x0040F070 */
{
    WindowsSimulation *s = data;
    (void)LibraryFindBuildingForWalker(&s->complexChecks[2], s->saved->view.buildings,
        x, y, walker, LibraryCheckWorkForWalker);
}

static uint8_t LaborerLevelWait(void *data, int32_t walker) /* 0x004F4440 */
{
    WindowsSimulation *s = data;
    PyramidLevelWaitLiveState c = {s->saved->view.walkers, s->saved->view.buildings,
        &MissionSceneGeometry(s->scene)->gridStart, s->saved->view.buildingIds,
        (const uint32_t *)(const void *)s->laborerJobs.summary->style,
        pyramidRegularSpecial, pyramidMastabaSpecial,
        &s->pyramidConstruction};
    return PyramidLevelWaitLive(&c, walker);
}

static uint8_t LaborerProcessingBlocked(void *data) /* 0x004BF9D0 */
{
    return WalkerPhraseProcessingBlocked(&((WindowsSimulation *)data)->tradeChecks);
}

static void LaborerMausoleumFind(void *data, int32_t x, int32_t y, int32_t walker) /* 0x004E0C00 */
{
    (void)x; (void)y;
    (void)MausoleumFindWorkForWalker(&((WindowsSimulation *)data)->monumentLaborer,
        walker);
}

static uint8_t LaborerFerry(void *data, int32_t walker) /* 0x004A35E0 */
{
    return (uint8_t)HunterFerry(data, walker);
}

static void LaborerOutputDebug(void *data, const char *text) /* OutputDebugStringA */
{
    (void)data;
    OutputDebugStringA(text);
}

/* The construction operations share one user pointer owned by the scene. */
static WindowsSimulation *pyramidOwner;
static void HostPyramidCreateParts(void *data, uint32_t owner, int32_t x, int32_t y,
    uint32_t size, int32_t building) /* 0x004EE780 */
{
    WindowsSimulation *const s = pyramidOwner;
    (void)data;
    PyramidCreateParts(&s->pyramidParts, owner, x, y, (int32_t)size, building);
}

static void BindGuildBuilders(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    SceneRouting *routing = MissionSceneRouting(s->scene);
    const SavedGameGeometry *geometry = MissionSceneGeometry(s->scene);
    PyramidSummaryContext *summary = MissionScenePyramidSummary(s->scene);
    ComplexProgressContext *complex = MissionSceneComplexProgress(s->scene);
    ConstructionLoadContext *load = MissionSceneConstruction(s->scene);
    const SceneMonumentAssets *assets = MissionSceneMonumentAssets(s->scene);
    CrtRandom *random = MissionSceneRandom(s->scene); /* 0x00604950 */
    const RoadAccessMap *access = MissionSceneAccessMap(s->scene);
    /* The saved monument rows are live spot bindings, as for the royal tomb entries. */
    MonumentSceneData *spots = (MonumentSceneData *)(void *)(uintptr_t)
        &s->saved->monumentData;
    const int32_t *entrance = pyramidEntranceWords; /* 0x005F3878 */
    const int32_t *work = pyramidWorkWords;         /* 0x005F5898 */
    const int32_t *currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer;
    if (summary == NULL || complex == NULL || load == NULL || random == NULL || access == NULL ||
            summary->style == NULL || s->monumentMotion.walkers == NULL) {
        WindowsDiagnosticLog("LostTomb: guild builders unbound (monument scene data missing)\n");
        return;
    }
    s->frontierSort = (PyramidFrontierSortState){
        .buildings = (PyramidBuildingRecord *)(void *)v->buildings,
        .frontierParts = summary->frontierParts,
        .regularLayouts = (const PyramidLayoutEntry *)(const void *)&entrance[1200], /* 0x005F4B38 */
        .mastabaLayouts = (const PyramidLayoutEntry *)(const void *)
            &entrance[MastabaEntranceFirstWord], /* 0x005F5498 */
        .sort = FrontierSort, .sortUserData = s};
    s->pyramidSelection = (PyramidWorkerSelectionContext){.motion = &s->monumentMotion,
        .summary = summary, .frontierSort = &s->frontierSort,
        .pyramidPairs = (const MonumentLayoutPair *)(const void *)
            &work[PyramidWorkPyramidPairs],
        .mastabaPairs = (const MonumentLayoutPair *)(const void *)
            &work[PyramidWorkMastabaPairs],
        .workSegments = (const PyramidWorkSegment *)(const void *)
            &work[PyramidWorkSegments],
        .pyramidSelection = (const PyramidWorkSelectionEntry *)(const void *)&entrance[1200],
        .mastabaSelection = (const PyramidWorkSelectionEntry *)(const void *)
            &entrance[MastabaEntranceFirstWord]};
    s->laborerJobs = (LaborerJobContext){.summary = summary, .walkers = v->walkers,
        .rampCounts = summary->descriptorCounts,
        .ramps = (const PyramidRampEntry (*)[48])(const void *)entrance,
        .mastabaFirstPartBySize = &entrance[MastabaEntranceFirstWord],
        .pyramidFirstPartBySize = entrance,
        .players = v->players, .currentPlayer = currentPlayer,
        .obeliskSingleEntries = (const AbuSimbelWorkEntry *)(const void *)spots->smallObelisk,
        .obeliskPairEntries = (const AbuSimbelWorkEntry *)(const void *)spots->largeObelisk,
        .pyramidSelection = &s->pyramidSelection};
    s->complexJobs[0] = (MonumentJobObject){.self = s, .blocked = CaesareumBlocked,
        .fetchFlag = &s->complexFetch[0]};
    s->complexJobs[1] = (MonumentJobObject){.self = s, .blocked = LighthouseBlocked,
        .fetchFlag = &s->complexFetch[1]};
    s->complexJobs[2] = (MonumentJobObject){.self = s, .blocked = LibraryBlocked,
        .fetchFlag = &s->complexFetch[2]};
    s->complexJobs[3] = (MonumentJobObject){.self = s, .blocked = AbuSimbelBlocked,
        .fetchFlag = &s->complexFetch[3]};
    {
        /* this+0x58: the kind word of each 13-DWORD part record at this+0x4C
           (0x00401D40 and the material checks read it per part). */
        SceneMonumentImages *images = MissionSceneMonumentImages(s->scene);
        for (int32_t k = 0; images != NULL && k < SceneMonumentCount; ++k)
            if (images->complex[k].parts != NULL)
                s->complexJobs[k].stageByPart = &images->complex[k].parts[0].kind;
    }
    s->complexChecks[0] = (MonumentCheckObject){&s->monumentLaborer, &s->complexJobs[0],
        (const MonumentWorkAssignment *)(const void *)spots->caesareum};
    s->complexChecks[1] = (MonumentCheckObject){&s->monumentLaborer, &s->complexJobs[1],
        (const MonumentWorkAssignment *)(const void *)spots->lighthouse};
    s->complexChecks[2] = (MonumentCheckObject){&s->monumentLaborer, &s->complexJobs[2],
        (const MonumentWorkAssignment *)(const void *)spots->library};
    s->monumentLaborer.abuSimbelAssignments =
        (const MonumentWorkAssignment *)(const void *)spots->abuSimbel;
    s->monumentLaborer.abuSimbel = &s->complexJobs[3];
    s->monumentLaborer.sunTempleAssignments =
        (const MonumentWorkAssignment *)(const void *)spots->sunTemple;
    s->monumentLaborer.sunTempleParts = (const uint32_t *)(const void *)complex->sunTempleParts;
    s->monumentLaborer.mausoleumParts = (const uint32_t *)(const void *)complex->mausoleumParts;
    s->laborerDispatch = (LaborerDispatchContext){.jobs = &s->laborerJobs,
        .monuments = &s->monumentLaborer,
        .sphinxEntries = (const SphinxWorkEntry *)(const void *)spots->sphinx,
        .players = (const uint8_t *)(const void *)v->players,
        .currentPlayer = (const uint32_t *)(const void *)currentPlayer,
        .caesareum = &s->complexChecks[0], .lighthouse = &s->complexChecks[1],
        .library = &s->complexChecks[2],
        .caesareumCheck = CaesareumCheckWorkForWalker,
        .lighthouseCheck = LighthouseCheckWorkForWalker,
        .libraryCheck = LibraryCheckWorkForWalker};
    s->laborerPriority = (LaborerPriorityLive){.dispatch = &s->laborerDispatch,
        .pyramid = PriorityPyramid,
        .tomb = {PriorityTombE5, PriorityTombEa, PriorityTombEb, PriorityTombEc}};
    s->pyramidImages = (PyramidImageContext){.surface = surface,
        .data = &pyramidImageInitialData,
        .regularCounts = pyramidPartCounts, .mastabaCounts = mastabaPartCounts};
    s->pyramidDemolition = (PyramidDemolitionContext){surface, NULL};
    s->pyramidConstruction = (PyramidConstructionContext){.summary = summary,
        .images = &s->pyramidImages, .demolition = &s->pyramidDemolition,
        .frontierSort = &s->frontierSort, .surface = surface, .allocation = &s->allocation,
        .construction = load, .routing = routing,
        .currentPlayer = (const uint32_t *)(const void *)currentPlayer,
        .viewOrientation = surface->orientation,
        .gridStart = &geometry->gridStart, .mapWidth = &geometry->width,
        .mapHeight = &geometry->height, .terrain = v->terrain, .tileImages = v->images,
        .tileRandom = v->random,
        .groundImageBase = (const int32_t *)(const void *)
            &s->host->spriteTags[500].imageIndex, /* 0x00F56B54 */
        .complexTempleByVariant = pyramidComplexTempleOffsets,
        .variantEntryOffsets = pyramidComplexTempleOffsets, /* 0x005F5D08 */
        .segmentBlocked = (const int32_t *)(const void *)&surface->pyramidPlacement->missingTile,
        .segmentKind = (const int32_t *)(const void *)&surface->pyramidPlacement->missingType,
        .farPartOffsets = &work[PyramidWorkFarPartOffsets],
        .stageDistanceMode = &work[PyramidWorkStageDistanceMode],
        .cornerDx = &work[PyramidWorkCornerDx],
        .cornerDy = &work[PyramidWorkCornerDy],
        .cornerOffsets = &work[PyramidWorkCornerOffsets],
        .stepFlags = summary->bentHalfLayerBytes, /* 0x005E68D8 */
        .rampCounts = summary->descriptorCounts,
        .ramps = (const PyramidRampEntry (*)[48])(const void *)entrance};
    {
        /* The pyramid tool's commit 0x004EE780 and its entry tile 0x004F5F10. */
        ConstructionLoadOperations *ops = MissionSceneConstructionOperations(s->scene);
        ConstructionSupportContext *support = MissionSceneConstructionSupport(s->scene);
        const MapBuildingUndo *undo = MissionSceneUndo(s->scene);
        const int32_t *placement = pyramidPlacementWords;
        if (ops != NULL && support != NULL && undo != NULL && load->properties != NULL) {
            s->pyramidEntry = (PyramidEntryContext){.pyramid = &s->pyramidConstruction,
                .undo = (MapBuildingUndo *)(uintptr_t)undo,
                .diamondXMin = &surface->geometry->diamondXMin,
                .diamondYMin = &surface->geometry->diamondYMin,
                .entryOffsets = &placement[PyramidPlacementEntryOffsets],
                .mastabaEntryOffsets = &placement[PyramidPlacementMastabaEntryOffsets],
                .entrySize = (const int32_t *)(const void *)load->properties[215].native00}; /* 0x005D17A8 */
            s->pyramidParts = (PyramidPartsContext){.entry = &s->pyramidEntry,
                .support = support,
                .variant = MissionScenePyramidSizeSelector(s->scene), /* 0x005E6970 */
                .partOffsets = (const int32_t (*)[2])(const void *)
                    &placement[PyramidPlacementPartXy],               /* 0x0056F898 */
                .mastabaPartOffsets = (const int32_t (*)[2])(const void *)
                    &placement[PyramidPlacementMastabaPartXy],       /* 0x0056FD18 */
                .cornerLists = pyramidCornerLists,                    /* 0x005F6CD0 */
                .mastabaCornerLists = mastabaCornerLists,            /* 0x005F6D58 */
                .farmDisplayTileOffsets = (const int32_t *)(const void *)surface->footprints, /* 0x005CC8C0 */
                .terrain = v->terrain, .buildingIds = v->buildingIds,
                .markCursor = (int32_t *)(void *)surface->currentTile};        /* 0x00BC9768 */
            ops->pyramidCreateParts = HostPyramidCreateParts;
            pyramidOwner = s;
        }
    }
    s->pyramidAssign = (PyramidAssignContext){.construction = &s->pyramidConstruction,
        .walkers = v->walkers, .styleOneThreeColumnRows = summary->bentHalfLayerBytes,
        .mastabaEntries = (const PyramidWorkSelectionEntry (*)[16])(const void *)
            &entrance[MastabaEntranceFirstWord]};
    s->pyramidDispatch = (PyramidWorkerDispatchContext){.pyramidStyle = summary->style,
        .userData = s, .assignWorker = PyramidAssign};
    s->templeWorker = (TempleWorkerLive){.buildings = v->buildings, .walkers = v->walkers,
        .style = summary->style, .templeTypes = pyramidComplexTempleOffsets,
        .templeOffsets = pyramidComplexTempleOffsets,
        .gridOrigin = &geometry->gridStart, .mapWidth = &geometry->width,
        .mapHeight = &geometry->height, .currentPlayer = currentPlayer,
        .targetCell = (const int32_t *)(const void *)&surface->pyramidPlacement->missingTile,
        .targetKind = (const int32_t *)(const void *)&surface->pyramidPlacement->missingType,
        .surface = surface, .allocation = &s->allocation, .construction = load,
        .routing = routing, .terrain = v->terrain, .buildingIds = v->buildingIds,
        .noncitizen = routing->noncitizen};
    s->blockWork = (PyramidBlockWorkContext){.buildings = v->buildings,
        .walkers = v->walkers, .pyramidStyle = summary->style,
        .buildDelayA = &guildBuildDelays[0], .buildDelayB = &guildBuildDelays[1],
        .removeDelay = &guildBuildDelays[2], .viewOrientation = surface->orientation,
        .styleOneLayerFlags = summary->bentHalfLayerBytes,
        .pyramidParts = summary->partCounts, .mastabaParts = summary->mastabaPartCounts,
        .workSegments = (const PyramidWorkSegment *)(const void *)
            &work[PyramidWorkSegments],
        .summary = summary, .selection = &s->pyramidSelection, .motion = &s->monumentMotion,
        .image = &s->pyramidImages, .demolition = &s->pyramidDemolition};
    s->sphinxWork = (SphinxWorkContext){
        .entries = (SphinxWorkEntry *)(void *)spots->sphinx, .walkers = v->walkers,
        .scripts = monumentAnimationScripts,
        .scriptCount = MonumentAnimationScriptCount, .random = random,
        .spriteLibraries = assets != NULL ? assets->libraries : NULL,
        .stageLibraryNames = load->sphinxStageNames,
        .fixedLibraryName = load->sphinxFixedLibrary};
    s->obeliskWork = (ObeliskWorkContext){.buildings = v->buildings, .walkers = v->walkers,
        .smallEntries = (ObeliskWorkEntry *)(void *)spots->smallObelisk,
        .largeEntries = (ObeliskWorkEntry *)(void *)spots->largeObelisk,
        .scripts = monumentAnimationScripts,
        .scriptCount = MonumentAnimationScriptCount, .random = random,
        .support = MissionSceneConstructionSupport(s->scene)};
    s->abuSimbelWork = (AbuSimbelWorkContext){.stageContext = &s->monumentStage,
        .walkers = v->walkers, .monumentObject = &s->complexJobs[3],
        .entries = (AbuSimbelWorkEntry *)(void *)spots->abuSimbel,
        .scripts = monumentAnimationScripts,
        .scriptCount = MonumentAnimationScriptCount, .random = random};
    s->sunTempleJob = (MonumentJobObject){.self = s};
    s->monumentImages = MissionSceneMonumentImages(s->scene);
    s->sunTempleSpots = (MonumentWorkSpotContext){.stageContext = &s->monumentStage,
        .walkers = v->walkers,
        .entries = (MonumentWorkEntry *)(void *)spots->sunTemple, /* 0x00596088 */
        .entryCount = (int32_t)(sizeof spots->sunTemple / sizeof spots->sunTemple[0]),
        .monumentObject = &s->sunTempleJob, .scripts = monumentAnimationScripts,
        .scriptCount = MonumentAnimationScriptCount, .random = random};
    s->sunTempleWork = (SunTempleWorkContext){.buildings = v->buildings,
        .walkers = v->walkers, .partKinds = &sunTempleParts[0].kind, /* 0x00601DE4 */
        .spots = &s->sunTempleSpots, .images = &s->monumentImages->sunTemple};
    s->monumentLaborer.mausoleumImages = &s->monumentImages->mausoleum;
    {
        MonumentWorkSpotBinding *spotRows[3] = {spots->caesareum, spots->lighthouse,
            spots->library};
        /* Spot rows: caesareum 0x005AD218, lighthouse 0x005B0060, library 0x0059EDF0. */
        static const int32_t spotCounts[3] = {27, 15, 27};
        for (int32_t k = 0; k < 3; ++k)
            s->complexSpots[k] = (MonumentWorkSpotContext){
                .stageContext = &s->monumentStage, .walkers = v->walkers,
                .entries = (MonumentWorkEntry *)(void *)spotRows[k],
                .entryCount = spotCounts[k], .monumentObject = &s->complexJobs[k],
                .scripts = monumentAnimationScripts,
                .scriptCount = MonumentAnimationScriptCount, .random = random};
        s->monumentStage.caesareumParts = (const MonumentPartDesc *)(const void *)
            &s->monumentImages->caesareumObject.parts[0].preservedWord2; /* 0x006FD3BC */
        s->monumentStage.lighthouseParts = (const MonumentPartDesc *)(const void *)
            &lighthouseParts[0].size; /* 0x006DE59C */
        s->monumentStage.abuSimbelStageTable = abuSimbelStageTable; /* 0x0056F348 */
        s->monumentStage.caesareumSpotTick = BuilderCaesareumSpot;
        s->monumentStage.lighthouseSpotTick = BuilderLighthouseSpot;
        s->monumentStage.librarySpotTick = BuilderLibrarySpot;
        s->monumentStage.getWorkTile = BuilderWorkTile;
    }
    const int32_t *stats = (const int32_t *)(const void *)
        ((const uint8_t *)s->host->figureModels + 4); /* 0x007090D0 */
    s->carpenter = (CarpenterLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .queuedForFerry = HunterFerry, .findJob = BuilderFindJob,
        .removeRoute = WalkerDetachSlot, .roadWithin = CriminalRoadWithin,
        .roamTicks = RoamUpdate, .moveTicks = GathererMove,
        .resetTravel = BuilderResetTravel, .pyramidWork = BuilderPyramidWork,
        .sphinxWork = BuilderSphinxWork, .obeliskWork = BuilderObeliskWork,
        .sunTempleWork = BuilderSunTempleWork, .mausoleumWork = BuilderMausoleumWork,
        .caesareumWork = BuilderCaesareumWork, .lighthouseWork = BuilderLighthouseWork,
        .libraryWork = BuilderLibraryWork, .abuSimbelWork = BuilderAbuSimbelWork,
        .abuSimbelFind = BuilderAbuSimbelFind, .walkOnRamp = BuilderRamp,
        .caesareum = &s->complexJobs[0], .lighthouse = &s->complexJobs[1],
        .library = &s->complexJobs[2], .abuSimbel = &s->complexJobs[3],
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = access->resultX, .resultY = access->resultY,
        .buildingGrid = v->buildingIds, .orientation = surface->orientation,
        .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[180][0], .deathImage = &groups[181][0],
        .workImage = &groups[182][0], .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = stats, .random = s->host->gameRandomGenerator,
        .buildings = v->buildings, .walkers = v->walkers};
    s->bricklayer = (BricklayerLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .queuedForFerry = HunterFerry, .findJob = BricklayerFindJob,
        .removeRoute = WalkerDetachSlot, .roadWithin = CriminalRoadWithin,
        .roamTicks = RoamUpdate, .moveTicks = GathererMove,
        .resetTravel = BuilderResetTravel, .templeWork = BuilderTempleWork,
        .blockWork = BuilderBlockWork, .sphinxWork = BuilderSphinxWork,
        .walkOnRamp = BuilderRamp, .selectPiece = BuilderSelectPiece,
        .advanceTravel = BuilderAdvanceTravel, .snapToTarget = BuilderSnap,
        .crtRandom = RiverBoatRandom,
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = access->resultX, .resultY = access->resultY,
        .buildingGrid = v->buildingIds, .terrain = v->terrain,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[144][0], .deathImage = &groups[145][0],
        .workImage = &groups[146][0], .carryImage = &groups[147][0],
        .buildDelay = &guildBuildDelays[0], .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = stats, .random = s->host->gameRandomGenerator,
        .buildings = v->buildings, .walkers = v->walkers};
    s->stonemason = (StonemasonLive){.userData = s, .corpseTick = GathererWait,
        .melee = WalkerMelee, .queuedForFerry = HunterFerry, .findJob = StonemasonFindJob,
        .removeRoute = WalkerDetachSlot, .roadWithin = CriminalRoadWithin,
        .roamTicks = RoamUpdate, .moveTicks = GathererMove,
        .resetTravel = BuilderResetTravel, .queueSurfaceRefresh = BuilderQueueRefresh,
        .publishSurfaceQueue = BuilderPublishRefresh, .detachFromTile = WalkerDetachTile,
        .attachToTile = TickAttach, .templeWork = BuilderTempleWork,
        .blockWork = BuilderBlockWork, .sphinxWork = BuilderSphinxWork,
        .obeliskWork = BuilderObeliskWork, .sunTempleWork = BuilderSunTempleWork,
        .mausoleumWork = BuilderMausoleumWork, .caesareumWork = BuilderCaesareumWork,
        .royalTombWork = BuilderRoyalTombWork, .lighthouseWork = BuilderLighthouseWork,
        .libraryWork = BuilderLibraryWork, .abuSimbelWork = BuilderAbuSimbelWork,
        .walkOnRamp = BuilderRamp, .selectPiece = BuilderSelectPiece,
        .arrivePart = StonemasonArrive, .advanceTravel = BuilderAdvanceTravel,
        .snapToTarget = BuilderSnap, .crtRandom = RiverBoatRandom,
        .caesareum = &s->complexJobs[0], .smallTomb = &s->tombJobs[0],
        .mediumTomb = &s->tombJobs[1], .largeTomb = &s->tombJobs[2],
        .grandTomb = &s->tombJobs[3], .lighthouse = &s->complexJobs[1],
        .library = &s->complexJobs[2], .abuSimbel = &s->complexJobs[3],
        .currentWalker = s->walkerCycle.currentWalker,
        .resultX = access->resultX, .resultY = access->resultY,
        .buildingGrid = v->buildingIds, .terrain = v->terrain,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .walkImage = &groups[185][0], .deathImage = &groups[186][0],
        .workImage = &groups[187][0], .carryImage = &groups[190][0],
        .buildDelay = &guildBuildDelays[0], .corpseOffsets = walkerCorpseOffsets,
        .walkerTypeStats = stats, .random = s->host->gameRandomGenerator,
        .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[79] = HostCarpenterAction;
    walkerActions[80] = HostBricklayerAction;
    walkerActions[81] = HostStonemasonAction;
    {
        /* The lighthouse object 0x006DE548 keeps its mode word +0x04 zero. */
        static const int32_t lighthouseMode = 0;
        SceneMonumentImages *o = s->monumentImages;
        s->laborer = (LaborerLive){.userData = s, .melee = WalkerMelee,
            .corpseTick = GathererWait, .roadWithin = CriminalRoadWithin,
            .crossCountrySetup = MiscCrossCountry, .crossCountryAdvance = SpearAdvance,
            .findWork = GenLaborerFindWork, .moveTicks = GathererMove,
            .arriveAtFarm = HostLaborerArriveAtFarm, .detachSlot = WalkerDetachSlot,
            .roamTicks = RoamUpdate, .outputDebug = LaborerOutputDebug,
            .updateTombParts = LaborerTombParts, .storageWithdraw = WarehouseWithdraw,
            .storageReturn = LaborerStorageReturn, .create = LaborerCreate,
            .pyramidActive = LaborerPyramidActive, .sunTempleActive = LaborerSunTempleActive,
            .libraryActive = LibraryBlocked, .caesareumActive = CaesareumBlocked,
            .lighthouseActive = LighthouseBlocked, .mausoleumActive = LaborerMausoleumActive,
            .setLayoutTarget = LaborerLayoutTarget, .routeToDestination = WalkerRouteStart,
            .pairWithMason = LaborerPairWithMason, .resetTravel = BuilderResetTravel,
            .partnerWorking = LaborerPartnerWorking, .routeHasGap = LaborerRouteHasGap,
            .levelTile = LaborerLevelTile, .retarget = LaborerRetarget,
            .waitingMason = LaborerWaitingMason, .walkOnRamp = BuilderRamp,
            .beginTravel = LaborerBeginTravel, .advanceTravel = LaborerAdvanceTravel,
            .deliverBlock = LaborerDeliverBlock, .sunTempleWork = BuilderSunTempleWork,
            .sunTempleFind = LaborerSunTempleFind, .libraryWork = LaborerLibraryWork,
            .libraryFind = LaborerLibraryFind, .levelWait = LaborerLevelWait,
            .processingBlocked = LaborerProcessingBlocked,
            .mausoleumWork = BuilderMausoleumWork, .mausoleumFind = LaborerMausoleumFind,
            .queuedForFerry = LaborerFerry,
            .smallTomb = &s->tombJobs[0], .mediumTomb = &s->tombJobs[1],
            .largeTomb = &s->tombJobs[2], .grandTomb = &s->tombJobs[3],
            .smallTombBusy = &s->tombFetch[0], .mediumTombBusy = &s->tombFetch[1],
            .largeTombBusy = &s->tombFetch[2], .grandTombBusy = &s->tombFetch[3],
            .caesareumPending = &o->caesareumObject.header.pending,
            .caesareumMode = &o->caesareumObject.header.mode,
            .lighthousePending = &o->lighthousePending, .lighthouseMode = &lighthouseMode,
            .libraryPending = &o->libraryObject.header.pending,
            .libraryMode = &o->libraryObject.header.mode,
            .pyramidCountdown = Native(s, SceneNativePyramidCountdown, 4),
            .currentPlayer = currentPlayer, .currentWalker = s->walkerCycle.currentWalker,
            .resultX = access->resultX, .resultY = access->resultY,
            .buildingGrid = v->buildingIds, .orientation = surface->orientation,
            .imageDirection = &s->g.walkerDirection,
            /* 0x00F5608C, 0x00F56094, 0x00F560B4, 0x00F5609C */
            .walkImage = &groups[155][0], .deathImage = &groups[156][0],
            .haulImage = &groups[160][0], .workImage = &groups[157][0],
            .corpseOffsets = walkerCorpseOffsets, .walkerTypeStats = stats,
            .buildings = v->buildings, .walkers = v->walkers};
        walkerActions[85] = HostLaborerAction;
    }
}

static void InvasionCapacityWarning(void *data) /* 0x004CE6E0 of 0x005DA174 */
{
    (void)data;
    WindowsDiagnosticLog("LostTomb: the event list is full\n");
}

/* The editor list owner over a copy of the native manager; year and month
   are the live calendar. */
static EditorEventList *InvasionList(WindowsSimulation *s)
{
    static EditorEventList list;
    const uint8_t *manager = InvasionManager(s);
    const int16_t *start = Native(s, SceneNativeScenarioStartYear, 2);
    memcpy(&list.count, manager, 4u + sizeof list.events);
    list.currentYear = *s->day.year;
    list.currentMonth = *s->day.month;
    list.scenarioStartYear = *start;
    list.formations = Native(s, SceneNativeFormations, 50u * 144u);
    list.walkers = (const WalkerQueryRecord *)(const void *)s->saved->view.walkers;
    list.capacityWarning = InvasionCapacityWarning;
    list.userData = s;
    return &list;
}

static uint8_t InvasionDue(void *data, ScenarioEvent *e, int32_t mode) /* 0x0044D680 */
{ return EditorEventDue(InvasionList(data), e, mode != 0); }

static ScenarioEvent *InvasionAppend(void *data, int32_t flags) /* 0x00448D10 */
{
    WindowsSimulation *s = data;
    EditorEventList *list = InvasionList(s);
    uint8_t *manager = InvasionManager(s);
    ScenarioEvent *e = EditorEventAppend(list, flags != 0);
    memcpy(manager, &list->count, 4u + sizeof list->events);
    return e != NULL ? (ScenarioEvent *)(void *)(manager + 4) + (e - list->events) : NULL;
}

static void InvasionReset(void *data, ScenarioEvent *e) /* 0x00448A90 */
{
    WindowsSimulation *s = data;
    const int16_t *x = SCENARIO_CELL(s, earthquakeX), *y = SCENARIO_CELL(s, earthquakeY);
    (void)ScenarioEventReset(e, &s->host->gameRandomGenerator,
        x != NULL ? *x : 0, y != NULL ? *y : 0);
}

static uint8_t InvasionResourceInRange(void *data, ScenarioEvent *e, int32_t resource)
{ (void)data; return EventResourceInRange(e, resource); }

static uint8_t InvasionDeferred(void *data, int32_t id) /* 0x0044C430 */
{
    WindowsSimulation *s = data;
    const uint8_t *manager = InvasionManager(s);
    const DeferredEventFilter f = {.minimumIndex = &s->g.currentEventIndex,
        .eventCount = (const volatile int32_t *)(const void *)manager,
        .events = (const volatile ScenarioEvent *)(const void *)(manager + 4),
        .phase = &s->g.invasionSearchFlag};
    return EventDeferredAllows(&f, id);
}

static void EventsProcess(void *data, ScenarioEvent *e);

static void InvasionFollowup(void *data, ScenarioEvent *e, int32_t linked,
    int16_t phrase) /* 0x0044C490 */
{
    WindowsSimulation *s = data;
    const uint8_t *manager = InvasionManager(s);
    const EventFollowupContext c = {
        .events = (const ScenarioEvent *)(const void *)(manager + 4),
        .eventCount = (const int32_t *)(const void *)manager,
        .month = s->day.month, .year = s->day.year,
        .startYear = Native(s, SceneNativeScenarioStartYear, 2)};
    const EventFollowupOperations o = {.userData = s, .append = InvasionAppend,
        .reset = InvasionReset, .resourceInRange = InvasionResourceInRange,
        .deferredAllows = InvasionDeferred, .processInvasion = InvasionEvent,
        .process = EventsProcess};
    EventScheduleFollowup(&c, &o, e, linked, phrase);
}

static uint8_t InvasionByFavour(void *data, ScenarioEvent *e) /* 0x0044EF60 */
{
    const EventQueryContext q = InvasionQuery(data);
    return EventParentByFavour(&q, e);
}
static void InvasionPayload(void *data, ScenarioEvent *e, EventMessagePayload *p)
{
    WindowsSimulation *s = data;
    const EventQueryContext q = InvasionQuery(s);
    const EventCalendarView calendar = InvasionCalendar(s);
    EventBuildMessagePayload(e, p,
        (const EmpireCityRecord *)(const void *)s->saved->view.empireCities,
        q.events, q.eventCount, &calendar);
}
static uint8_t InvasionRunning(void *data, ScenarioEvent *e) /* 0x0044D700 */
{
    const EventCalendarView calendar = InvasionCalendar(data);
    return EventIsRunning(e, &calendar);
}
static void InvasionEventPost(void *data, int32_t message, int32_t a0, int32_t a1,
    EventMessagePayload *p) /* 0x004E0CF0 (.., 0) */
{
    CityMessagePost(&Sim(data)->messages.publish, message, (uint32_t)a0, (uint32_t)a1,
        (const int16_t *)(const void *)p, 0);
}
static void InvasionCalledOff(void *data, ScenarioEvent *e) /* 0x0044EF90 */
{ (void)data; EventInvasionCalledOff(e); }
static int32_t InvasionMonths(void *data, ScenarioEvent *e) /* 0x0044D750 */
{
    const EventCalendarView calendar = InvasionCalendar(data);
    return EventMonthsRemaining(e, &calendar);
}
static int32_t InvasionReason(void *data, ScenarioEvent *e, int32_t reason)
{
    const EventQueryContext q = InvasionQuery(data);
    return EventReasonPhrase(&q, e, reason);
}

static void InvasionEvent(void *data, ScenarioEvent *e) /* 0x00451540 */
{
    WindowsSimulation *s = data;
    InvasionLaunchContext c;
    InvasionLaunchOperations launch;
    const InvasionEventState state = {
        .players = (const uint8_t *)(const void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer, .eventPopup = &s->g.eventPopup,
        .enemyKind = SCENARIO_CELL(s, enemyKind), .invasionPoint = Native(s, SceneNativeInvasionSequence, 2)};
    const InvasionEventOperations o = {.userData = s,
        .parentByFavour = InvasionByFavour, .buildPayload = InvasionPayload,
        .isRunning = InvasionRunning, .post = InvasionEventPost,
        .calledOff = InvasionCalledOff, .monthsRemaining = InvasionMonths,
        .launch = HostInvasionLaunch, .reasonPhrase = InvasionReason,
        .scheduleFollowup = InvasionFollowup, .due = InvasionDue};
    if (!s->messagesBound || state.enemyKind == NULL || state.invasionPoint == NULL ||
        Native(s, SceneNativeScenarioStartYear, 2) == NULL ||
        !InvasionBind(s, &c, &launch)) {
        s->unboundCallbacks |= MissingInvasion;
        return;
    }
    InvasionEventProcess(&state, &o, e);
}

/* ---- the scenario event processor 0x0044C660 ---- */

static size_t EventsCount(WindowsSimulation *s)
{
    int32_t count;
    memcpy(&count, InvasionManager(s), sizeof count);
    return count > 0 ? (size_t)count : 0u;
}
static ScenarioEvent *EventsFirst(WindowsSimulation *s)
{ return (ScenarioEvent *)(void *)(InvasionManager(s) + 4); }

static bool EventsIsDue(void *data, const ScenarioEvent *e, int32_t any) /* 0x0044D680 */
{ return EditorEventDue(InvasionList(data), e, any != 0); }
static ScenarioEvent *EventsById(void *data, int32_t id) /* 0x0044C0D0 */
{
    WindowsSimulation *s = data;
    return (ScenarioEvent *)(uintptr_t)ScenarioEventById(EventsFirst(s),
        EventsCount(s), id);
}
static int16_t EventsAnnouncement(void *data, const ScenarioEvent *e) /* 0x0044F660 */
{ (void)data; return (int16_t)EventAnnouncementText(e); }
static void EventsPayload(void *data, const ScenarioEvent *e, int16_t *phrases)
{ InvasionPayload(data, (ScenarioEvent *)(uintptr_t)e, (EventMessagePayload *)(void *)phrases); }
static void EventsPost(void *data, int32_t type, int32_t a, int32_t b, const int16_t *phrases,
    uint8_t force) /* 0x004E0CF0 */
{
    CityMessagePost(&Sim(data)->messages.publish, type, (uint32_t)a, (uint32_t)b,
        phrases, force);
}
static bool EventsChainTarget(void *data, const ScenarioEvent *e, int32_t target) /* 0x004496D0 */
{
    WindowsSimulation *s = data;
    return EventLinkDistinctResult(EventsFirst(s), EventsCount(s), e, target) != 0;
}
static int32_t EventsReason(void *data, const ScenarioEvent *e, int32_t action)
{ return InvasionReason(data, (ScenarioEvent *)(uintptr_t)e, action); }
static void EventsChain(void *data, ScenarioEvent *e, int32_t target, int32_t phrase)
{ InvasionFollowup(data, e, target, (int16_t)phrase); }
static int32_t EventsMonths(void *data, const ScenarioEvent *e)
{ return InvasionMonths(data, (ScenarioEvent *)(uintptr_t)e); }

static RequestTravelContext EventsTravel(WindowsSimulation *s)
{
    return (RequestTravelContext){
        (const EmpireObjectRecord *)(const void *)s->saved->view.empireObjects,
        (const EmpireCityRecord *)(const void *)s->saved->view.empireCities,
        Native(s, SceneNativeEmpireRoutes, 50u * 0x144u)};
}
static int32_t EventsUntilDue(void *data, const ScenarioEvent *e) /* 0x0044C9A0 */
{
    WindowsSimulation *s = data;
    const EventCalendarView calendar = InvasionCalendar(s);
    const RequestTravelContext travel = EventsTravel(s);
    return RequestMonthsUntilDue(e, &calendar, &travel);
}
static int32_t EventsTravelMonths(void *data, const ScenarioEvent *e) /* 0x0044C110 */
{
    const RequestTravelContext travel = EventsTravel(data);
    return RequestTravelMonths(&travel, e);
}

/* The legion request owners over the live legion orders. */
static int EventsLegions(WindowsSimulation *s, NativeLegionOrderContext *orders,
    LegionRequestContext *legions)
{
    *orders = (NativeLegionOrderContext){0};
    if (!WindowsSimulationBindLegionOrders(s, orders)) return 0;
    *legions = (LegionRequestContext){.formations = orders->formations,
        .formationCount = 50, .walkers = orders->walkers, .walkerCount = 2000,
        .currentPlayer = (uint8_t)*s->tick.currentPlayer,
        .currentWalkerId = (int32_t *)(uintptr_t)orders->currentWalkerId, /* 0x00D056F8 */
        .forceRequestResolution = PLAYER_FIELD(s, forceRequestResolution),
        .requestDefinitions = (const TroopRequestDefinition *)(const void *)EventsFirst(s),
        .requestDefinitionCount = (int32_t)EventsCount(s)};
    return 1;
}
static int32_t EventsTroopsDispatched(void *data, int32_t id) /* 0x00446260 */
{
    WindowsSimulation *s = data;
    NativeLegionOrderContext orders;
    LegionRequestContext legions;
    if (!EventsLegions(s, &orders, &legions)) {
        s->unboundCallbacks |= MissingArmies;
        return 0;
    }
    return ScenarioTroopsRequestDispatched(&legions, id);
}
static void EventsRecall(void *data, int32_t id) /* 0x004B8690 */
{
    WindowsSimulation *s = data;
    NativeLegionOrderContext orders;
    LegionRequestContext legions;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const RoadAccessContext *road = MissionSceneRoadAccess(s->scene);
    if (surface == NULL || road == NULL || !EventsLegions(s, &orders, &legions)) {
        s->unboundCallbacks |= MissingArmies;
        return;
    }
    FerryMapContext shore = {
        .origin = (const uint32_t *)(const void *)&MissionSceneGeometry(s->scene)->gridStart,
        .terrain = s->saved->view.terrain, .ringOffsets = road->ringOffsets,
        .ringXy = (const int32_t (*)[2])(const void *)road->ringXy,
        .currentTile = surface->currentTile, .adjacentFlags = surface->adjacent,
        .resultX = surface->areaX, .resultY = surface->areaY};
    const RequestRecallLive c = {.legions = &legions,
        .buildings = s->saved->view.buildings, .line = &orders.line, .ferry = &shore,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .mapResultX = surface->areaX, .mapResultY = surface->areaY};
    FormationRecallRequestLive(&c, id);
}

static void EventsKingdom(void *data, int32_t amount) /* 0x004E96C0 */
{ CityRatingsChangeKingdom(PLAYER_FIELD((WindowsSimulation *)data, kingdomRating), amount); }
static void EventsHealth(void *data, int32_t amount) /* 0x004E85D0 */
{ CityHealthChange(PLAYER_FIELD((WindowsSimulation *)data, healthRating), amount); }
static int32_t EventsDestroyFirst(void *data, int32_t type) /* 0x00469F80 */
{
    CellCollapseContext c;
    if (!CollapseContext(data, &c)) {
        Sim(data)->unboundCallbacks |= MissingInvasion;
        return 0;
    }
    return CityDestroyFirstOfType(&c, type);
}
static int32_t EventsRouteCity(void *data, int32_t route) /* 0x004449D0 */
{
    return EmpireCityForTradeRoute((const EmpireCityRecord *)(const void *)
        Sim(data)->saved->view.empireCities, (uint32_t)route);
}
static int32_t EventsRouteOpen(void *data, int32_t route) /* 0x00444980 */
{
    return EmpireCityIsTradeRouteOpen((const EmpireCityRecord *)(const void *)
        Sim(data)->saved->view.empireCities, (uint32_t)route);
}
static uint16_t EventsCityImage(void *data, int32_t object) /* 0x004425C0 */
{
    WindowsSimulation *s = data;
    const EmpireImagesContext *images = MissionSceneEmpireImages(s->scene);
    return (uint16_t)EmpireObjectCityImage(images->objects, object,
        *images->scenarioRank, images->catalog);
}
static int32_t EventsObjectSells(void *data, int32_t object, int32_t resource) /* 0x00443000 */
{
    return (int32_t)EmpireObjectCitySellsResource((const EmpireObjectRecord *)
        (const void *)Sim(data)->saved->view.empireObjects, object, (uint32_t)resource);
}
static int32_t EventsObjectBuys(void *data, int32_t object, int32_t resource) /* 0x00443040 */
{
    return (int32_t)EmpireObjectCityBuysResource((const EmpireObjectRecord *)
        (const void *)Sim(data)->saved->view.empireObjects, object, (uint32_t)resource);
}
static void EventsTradeStatus(void *data, int32_t resource) /* 0x005599C0 */
{
    WindowsSimulation *s = data;
    const TradeModeContext t = {
        .players = (TradeModePlayer *)(void *)s->saved->view.players,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .cities = (const EmpireCityRecord *)(const void *)s->saved->view.empireCities,
        .routeLimits = Native(s, SceneNativeTradeLimits, 4)};
    if (t.routeLimits != NULL) (void)TradeDisableUnavailableMode(&t, resource);
}

/* 0x0044E7B0: its due query 0x0044D680 is a method of the processed event. */
static ScenarioEvent *eventsFloodEvent;
static uint8_t EventsFloodDue(void *data, int32_t mode)
{ return EventsIsDue(data, eventsFloodEvent, mode); }
static void EventsFloodLower(void *data) /* 0x004BED00 */
{ FloodManagerDecreaseNextFloodQuality(&Sim(data)->floodBegin); }
static void EventsFloodRaise(void *data) /* 0x004BED40 */
{ FloodManagerIncreaseNextFloodQuality(&Sim(data)->floodBegin); }
static int32_t EventsAnnouncement32(void *data, ScenarioEvent *e)
{ (void)data; return EventAnnouncementText(e); }
static void EventsFloodPost(void *data, int32_t message, EventMessagePayload *p)
{ InvasionEventPost(data, message, 0, 0, p); }
static uint8_t EventsLinkDistinct(void *data, ScenarioEvent *e, int32_t linked)
{ return EventsChainTarget(data, e, linked) ? 1u : 0u; }
static void EventsFlood(void *data, ScenarioEvent *e, int32_t quality)
{
    WindowsSimulation *s = data;
    const FloodChangeState state = {.editorActive = &s->host->editorFlag605a3c,
        .eventPopup = &s->g.eventPopup};
    const FloodChangeOperations o = {.userData = s, .due = EventsFloodDue,
        .reduceFlood = EventsFloodLower, .increaseFlood = EventsFloodRaise,
        .announcementText = EventsAnnouncement32, .buildPayload = InvasionPayload,
        .post = EventsFloodPost, .linkDistinct = EventsLinkDistinct,
        .reasonPhrase = InvasionReason, .scheduleFollowup = InvasionFollowup};
    if (s->floodBegin.world == NULL) {
        s->unboundCallbacks |= MissingInvasion;
        return;
    }
    eventsFloodEvent = e;
    FloodManagerOverrideNextFloodQuality(&state, &o, e, quality);
    eventsFloodEvent = NULL;
}

/* 0x0044E890 stores the gift through the storage owners of the god effects. */
static int32_t EventsGiftCapacity(void *data, uint32_t player, int32_t resource) /* 0x0045AAC0 */
{
    WindowsSimulation *s = data;
    GodEffectBinding b;
    int32_t room;
    if (!GodEffectsBind(s, &b)) { s->unboundCallbacks |= MissingGodEffect; return 0; }
    room = CityUndoProbeStoreCapacity(&b.storage, (int32_t)player, resource);
    GodEffectsStore(s, &b);
    return room;
}
static int32_t EventsGiftStore(void *data, int32_t resource, int32_t amount, int32_t flags) /* 0x0045AFE0 */
{
    WindowsSimulation *s = data;
    GodEffectBinding b;
    int32_t stored;
    if (!GodEffectsBind(s, &b)) { s->unboundCallbacks |= MissingGodEffect; return 0; }
    stored = CityUndoStoreAnywhere(&b.storage, resource, amount, (uint8_t)flags);
    GodEffectsStore(s, &b);
    return stored;
}
static void EventsGiftPost(void *data, int32_t message, int32_t id, EventMessagePayload *p)
{ InvasionEventPost(data, message, id, 0, p); }
static void EventsGift(void *data, ScenarioEvent *e) /* 0x0044E890 */
{
    WindowsSimulation *s = data;
    const GiftEventState state = {.players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = s->tick.currentPlayer, .eventPopup = &s->g.eventPopup,
        .year = s->day.year, .month = s->day.month,
        .startYear = Native(s, SceneNativeScenarioStartYear, 2)};
    const GiftEventOperations o = {.userData = s,
        .announcementText = EventsAnnouncement32, .buildPayload = InvasionPayload,
        .storeCapacity = EventsGiftCapacity, .storeAnywhere = EventsGiftStore,
        .post = EventsGiftPost, .linkDistinct = EventsLinkDistinct,
        .reasonPhrase = InvasionReason, .scheduleFollowup = InvasionFollowup};
    GiftEventProcess(&state, &o, e);
}

void WindowsSimulationProcessGift(WindowsSimulation *simulation,
    ScenarioEvent *event)
{
    if (simulation != NULL) EventsGift(simulation, event);
}

static int EventsBind(WindowsSimulation *s, EventActionContext *c)
{
    const int8_t *mission = &s->host->settings.missionId; /* 0x00E38EA8 */
    static const int32_t potteryMission = 2; /* 0x00579590, read from the pinned EXE */
    if (!s->messagesBound || s->tick.currentPlayer == NULL || s->day.year == NULL ||
        s->day.month == NULL || s->tutorial.flags == NULL ||
        Native(s, SceneNativeScenarioStartYear, 2) == NULL)
        return 0;
    *c = (EventActionContext){.players = (uint8_t *)(void *)s->saved->view.players,
        .currentPlayer = (const int32_t *)(const void *)s->tick.currentPlayer,
        .eventPopup = (int32_t *)(void *)&s->g.eventPopup,
        .currentYear = s->day.year, .currentMonth = s->day.month,
        .scenarioStartYear = Native(s, SceneNativeScenarioStartYear, 2),
        .currentRequest = &s->messages.currentRequest,
        .tradePrices = Native(s, SceneNativeResourcePrices, 4), .tradeRouteLimits = Native(s, SceneNativeTradeLimits, 4),
        .cities = (EmpireCityRecord *)(void *)s->saved->view.empireCities,
        .objects = (EmpireObjectRecord *)(void *)s->saved->view.empireObjects,
        .climate = Native(s, SceneNativeSavedDifficulty, 1), /* 0x00784CB0 */
        .potteryTutorialSet = s->tutorial.flags + 8, /* 0x007027C0 */
        .missionId = mission, .potteryTutorialMission = &potteryMission,
        .customScenario = Native(s, SceneNativeScenarioMode, 4),
        .isDue = EventsIsDue, .eventById = EventsById,
        .announcementText = EventsAnnouncement, .buildPayload = EventsPayload,
        .postMessage = EventsPost, .isChainTarget = EventsChainTarget,
        .reasonPhrase = EventsReason, .chainEvent = EventsChain,
        .monthsRemaining = EventsMonths, .monthsUntilDue = EventsUntilDue,
        .travelMonths = EventsTravelMonths, .troopsDispatched = EventsTroopsDispatched,
        .recallLegions = EventsRecall, .changeKingdom = EventsKingdom,
        .changeHealth = EventsHealth, .templeWageBonus = RatingsWageBonus,
        .setTutorialFlag = MoodTutorial, .destroyFirstBuilding = EventsDestroyFirst,
        .cityForTradeRoute = EventsRouteCity, .tradeRouteOpen = EventsRouteOpen,
        .objectCityImage = EventsCityImage, .objectSellsResource = EventsObjectSells,
        .objectBuysResource = EventsObjectBuys, .tradeStatusUpdate = EventsTradeStatus,
        .startLocusts = CheatLocusts, .frogPlague = CheatFrogs,
        .hailstorm = CheatHailstorm, .bloodRiver = CheatHealthSweep,
        .crimeWave = CheatCriminals, .mummies = CheatSpawnEffect,
        .processFlood = EventsFlood, .processGift = EventsGift, .userData = s};
    return c->tradePrices != NULL && c->tradeRouteLimits != NULL && c->climate != NULL &&
        c->customScenario != NULL;
}

static void EventsProcess(void *data, ScenarioEvent *e) /* 0x0044C660 */
{
    WindowsSimulation *s = data;
    EventActionContext c;
    if (!EventsBind(s, &c)) {
        s->unboundCallbacks |= MissingInvasion;
        return;
    }
    EventProcess(&c, e);
}

/* ---- the earthquake step 0x0044BE30 and its tile break 0x0044BD50 ---- */

static void QuakeDestroyByFire(void *data, int32_t building, uint8_t origin) /* 0x0046D100 */
{ BuildingDestroyByFire(&Sim(data)->lifecycle, building, origin); }
static void QuakeFaultImage(void *data, int32_t x, int32_t y, int32_t value) /* 0x004798E0 */
{ MapSetFaultImage(MissionSceneSurface(Sim(data)->scene), x, y, value); }
static void QuakeRefreshRoads(void *data) /* 0x0047B570 */
{ MapRefreshRoads(MissionSceneSurface(Sim(data)->scene)); }
static void QuakeRefreshPaved(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t mode) /* 0x00475720 */
{
    MapRefreshPavedRegion(MissionSceneSurface(Sim(data)->scene),
        x0, y0, x1, y1, (uint32_t)mode);
}

static void QuakeBreakTile(void *data, int32_t x, int32_t y) /* 0x0044BD50 */
{
    WindowsSimulation *s = data;
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    const EarthquakeTileState state = {.buildings = s->saved->view.buildings,
        .buildingIds = s->saved->view.buildingIds, .terrain = s->saved->view.terrain,
        .gridStart = &g->gridStart, .mapWidth = &g->width, .mapHeight = &g->height};
    const EarthquakeTileOperations o = {.userData = s,
        .destroyByFire = QuakeDestroyByFire, .destroyLinked = CollapseLinkedParts,
        .sound = CollapseSound, .setFaultImage = QuakeFaultImage,
        .refreshGardens = RefreshGardens, .refreshRoads = QuakeRefreshRoads,
        .refreshPaved = QuakeRefreshPaved, .routingCitizen = MergeCitizenRect,
        .routingNoncitizen = MergeNoncitizenRect, .routingWalls = CollapseRoutingWalls,
        .spawnDust = CollapseDust};
    EarthquakeBreakTile(&state, &o, x, y);
}

static int32_t QuakeTileFree(void *data, int32_t x, int32_t y) /* 0x0044BD20 */
{
    WindowsSimulation *s = data;
    return ScenarioEarthquakeTileFree(s->saved->view.terrain,
        MissionSceneGeometry(s->scene)->gridStart, x, y) ? 1 : 0;
}

static void QuakePost(void *data, int32_t message, int32_t tile, EventMessagePayload *p)
{ InvasionEventPost(data, message, 0, tile, p); }

static uint8_t HostEarthquakeStep(void *data, ScenarioEvent *event)
{
    WindowsSimulation *s = data;
    const SavedGameGeometry *g = MissionSceneGeometry(s->scene);
    const EarthquakeStepState state = {.eventPopup = &s->g.eventPopup,
        .mapGridStart = &g->gridStart, .mapWidth = &g->width, .mapHeight = &g->height,
        .random = &s->host->gameRandomGenerator.values->random1_7Bit}; /* 0x00D3B374 */
    const EarthquakeStepOperations o = {.userData = s, .due = InvasionDue,
        .breakTile = QuakeBreakTile, .tileFree = QuakeTileFree,
        .announcementText = EventsAnnouncement32, .buildPayload = InvasionPayload,
        .post = QuakePost};
    if (!s->messagesBound || !LifecycleBoundOk(s) ||
        MissionSceneSurface(s->scene) == NULL ||
        s->host->gameRandomGenerator.values == NULL ||
        Native(s, SceneNativeScenarioStartYear, 2) == NULL) {
        s->unboundCallbacks |= MissingEarthquake;
        return 0;
    }
    return EarthquakeStep(&state, &o, event);
}

/* ---- fireman, type 10 (0x0048DED0) ---- */

static int32_t FiremanDispatch(void *data, int32_t walker) /* 0x0048E5E0 */
{
    return WalkerDispatchToFire(&Sim(data)->fireDispatch, walker);
}

static int32_t FiremanDirection(void *data, int32_t x, int32_t y, int32_t toX, int32_t toY)
{
    return (int32_t)NavalDirection(data, x, y, toX, toY); /* 0x0051CBA0 */
}

static void HostFiremanAction(void *data)
{
    WalkerFiremanActionLive(&Sim(data)->fireman);
}

static void BindFireman(WindowsSimulation *s, const int32_t (*groups)[2])
{
    const SavedSceneViews *v = &s->saved->view;
    MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    const SceneRouting *routing = MissionSceneRouting(s->scene);
    const int32_t *burningTotal = Native(s, SceneNativeBurningTotal, 4);  /* 0x0078D804 */
    const int16_t *burningList = Native(s, SceneNativeBurningList, 2);    /* 0x0078DD90 */
    const int32_t *burningCount = NativeOr(s, SceneNativeBurningCount, 4,
        &s->g.burningCount);                                                         /* 0x0078D7FC */
    if (surface == NULL || routing == NULL || burningTotal == NULL || burningList == NULL) return;
    s->fireDispatch = (WalkerFireDispatchContext){.walkers = v->walkers,
        .buildings = v->buildings, .burningCount = burningTotal, .burningIds = burningList,
        .burningListCount = burningCount,
        .dispatchCount = &s->fireSearch.bestUnassignedDistance,
        .search = &s->fireSearch, .slotWalkers = s->ferry.slotWalkers};
    s->fireman = (FiremanLive){.userData = s, .dispatchToFire = FiremanDispatch,
        .melee = WalkerMelee, .corpseTick = GathererWait, .roadWithin = CriminalRoadWithin,
        .moveCrossCountry = SpearAdvance, .patrol = MiscPatrol, .roamUpdate = RoamUpdate,
        .detachSlot = WalkerDetachSlot, .move = GathererMove,
        .crossCountrySetup = MiscCrossCountry, .playSound = SpearSound,
        .directionTo = FiremanDirection, .currentWalker = s->walkerCycle.currentWalker,
        .orientation = surface->orientation, .imageDirection = &s->g.walkerDirection,
        .resultX = surface->areaX, .resultY = surface->areaY,
        .distanceX = &s->g.distanceX, .distanceY = &s->g.distanceY,
        .walkerTypeStats = (const int32_t *)(const void *)
            ((const uint8_t *)s->host->figureModels + 4), /* 0x007090D0 */
        .buildingIds = routing->buildingIds, .imageGroups = groups,
        .corpseOffsets = walkerCorpseOffsets, .buildings = v->buildings, .walkers = v->walkers};
    walkerActions[10] = HostFiremanAction;
}

/* ---- kingdom road access 0x00457AF0 -------------------------------- */

/* The monument access finders write the road tile of each monument kind. */
static const BuildingTypeRecord *AccessBuildings(void *data)
{
    return ((WindowsSimulation *)data)->saved->view.buildings;
}

static uint8_t AccessSunTemple(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00542F40 */
{
    /* The finder indexes the part rows 0x00601DD8 at their fourth DWORD 0x00601DE4. */
    return SunTempleAccessTile(AccessBuildings(data), id,
        (const SunTemplePartDefinition *)(const void *)&sunTempleParts[0].kind,
        x, y);
}

static uint8_t AccessLibrary(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0040EB90 */
{
    WindowsSimulation *s = data;
    if (s->monumentImages == NULL) return 0;
    return LibraryWorkTile(AccessBuildings(data),
        (const LibraryEntranceDefinition *)(const void *)
            &s->monumentImages->libraryObject.parts[0].preservedWord2, id, x, y);
}

static uint8_t AccessEntrance(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00401AF0 */
{
    return MonumentEntranceOffset6Minus8(AccessBuildings(data), id, x, y);
}

static uint8_t AccessCaesareum(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00417490 */
{
    WindowsSimulation *s = data;
    const MapSurfaceContext *surface = MissionSceneSurface(s->scene);
    if (surface == NULL || surface->orientation == NULL) return 0;
    return CaesareumWorkTile(AccessBuildings(data), *surface->orientation, id, x, y);
}

static uint8_t AccessLighthouse(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E6AE0 */
{
    return LighthouseWorkTile(AccessBuildings(data), id, x, y);
}

static uint8_t AccessMausoleum(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x004E0C50 */
{
    return MausoleumGetWorkTile(
        (const MausoleumWorkTileRecord *)(const void *)AccessBuildings(data), id, x, y);
}

static BuildingTypeRecord *AccessTombBuildings(void *data)
{
    return (BuildingTypeRecord *)(void *)((WindowsSimulation *)data)->saved->view.buildings;
}

static uint8_t AccessSmallTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00545A30 */
{
    return (uint8_t)SmallRoyalTombGetAccessTile(AccessTombBuildings(data), id, x, y);
}

static uint8_t AccessMediumTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00558F00 */
{
    return (uint8_t)MediumRoyalTombGetAccessTile(AccessTombBuildings(data), id, x, y);
}

static uint8_t AccessLargeTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x00556230 */
{
    return (uint8_t)LargeRoyalTombGetAccessTile(AccessTombBuildings(data), id, x, y);
}

static uint8_t AccessGrandTomb(void *data, int32_t id, int32_t *x, int32_t *y) /* 0x0054F8A0 */
{
    return (uint8_t)GrandRoyalTombGetAccessTile(AccessTombBuildings(data), id, x, y);
}

static void AccessExplosion(void *data, int32_t x, int32_t y, int32_t size, int32_t mode) /* 0x0048C0E0 */
{
    CollapseDust(data, x, y, size, (uint8_t)mode);
}

/* The houses without a road, the obstructed kingdom road and its repair
   reach the same city owners as the collapse handler. */
static void BindKingdomAccess(WindowsSimulation *s)
{
    BuildingAccessOperations *ops = MissionSceneKingdomOperations(s->scene);
    if (ops == NULL) return;
    *ops = (BuildingAccessOperations){.userData = s,
        .sunTemplePosition = AccessSunTemple, .libraryPosition = AccessLibrary,
        .entrancePosition = AccessEntrance, .caesareumPosition = AccessCaesareum,
        .lighthousePosition = AccessLighthouse, .mausoleumPosition = AccessMausoleum,
        .smallTombPosition = AccessSmallTomb, .mediumTombPosition = AccessMediumTomb,
        .largeTombPosition = AccessLargeTomb, .grandTombPosition = AccessGrandTomb,
        .displaceHouse = MiscDisplaced, .postProblem = SentimentPostWarning,
        .postMessage = InvasionPostMessage, .removeSpecial = CollapseComplexParts,
        .removeFootprint = CollapseClearRect, .clearFarmTiles = CollapseUndoVenue,
        .explosionCloud = AccessExplosion, .clearParts = CollapseLinkedParts,
        .refreshWater = MergeCitizenRect, .refreshCitizen = MergeNoncitizenRect};
}

/* ---- city ambient stream of the game frame 0x004D6F9F ---------------- */

_Static_assert(offsetof(SettingsFile, soundCityVolume) -
    offsetof(SettingsFile, soundMusicVolume) == 2 * sizeof(int32_t),
    "stream volumes 0x00E38EC8 are music, speech and city");

/* 0x005F9058: the monument value the selector compares with 1000; no native
   code writes it, so it keeps its initial 10000. */
static const int32_t ambientMonumentValue = 10000;

static void AmbientRaise(void *data, uint32_t channel) /* 0x0053B790 */
{
    WindowsSimulation *s = data;
    WindowsStartupHost *h = s->host;
    const SoundVolumeStepBindings step = {.enabled = &h->sound.ready,
        .streamEnabled = h->sound.state.streamHandles,
        .maxVolume = &h->settings.soundMusicVolume, .device = &h->sound.state,
        .ops = &h->sound.streamOperations};
    SoundStreamRaiseVolume(&step, channel);
}

void WindowsSimulationAmbientStream(WindowsSimulation *s, uint8_t window,
    const uint32_t scores[12], const uint32_t *total)
{
    WindowsStartupHost *h;
    const int32_t *locusts, *soundSecond, *soundThird;
    if (s == NULL || scores == NULL || total == NULL) return;
    h = s->host;
    locusts = Native(s, SceneNativeLocustCountdown, 4);
    soundThird = Native(s, SceneNativeSoundCountdownThird, 4);
    soundSecond = Native(s, SceneNativeSoundCountdownSecond, 4);
    if (locusts == NULL || soundThird == NULL || soundSecond == NULL) return;
    if (*locusts != 0 || *soundThird != 0 || *soundSecond != 0) return;
    if (h->cityScrollRequested != 0) {
        /* 0x0053B6F0 on channel 2 while the camera scrolls. */
        int32_t unusedMusic = 0, unusedSpeech = 0;
        const SoundStreamFadeContext fade = {&h->sound.state,
            &h->sound.streamOperations, &h->sound.ready, &unusedMusic, &unusedSpeech};
        SoundStreamFadeDown(&fade, 2);
    } else if (window == WindowCity || window == WindowBuildingInfo ||
            window == WindowMessageDialog) {
        const ScenarioPlayerRuntime *player =
            &s->saved->view.players[*s->saved->view.currentPlayer];
        AmbientSelectContext c = {.enabled = &h->sound.ready,
            .scores = (const int32_t *)(const void *)scores,
            .total = (const int32_t *)(const void *)total,
            .population = &player->population, .monumentValue = &ambientMonumentValue,
            .active = &h->settings.soundCityEnabled, .current = &s->ambientStreamCurrent,
            .sound = &h->sound.state, .ops = &h->sound.streamOperations,
            .user = s, .fadeUp = AmbientRaise};
        AmbientSelectLive(&c);
    } else if (DigitalSoundStreamIsPlaying(&h->sound.state, 2,
            &h->sound.streamOperations) != 0) {
        DigitalSoundStreamClose(&h->sound.state, 2, &h->sound.streamOperations);
    }
}

const CityOverlayRefreshContext *WindowsSimulationTombOverlay(
    WindowsSimulation *s)
{
    if (s == NULL || s->tombImages == NULL || s->lifecycle.highestBuildingId == NULL)
        return NULL;
    for (int32_t k = 0; k < 4; ++k)
        if (!s->tombImages(s->tombImagesData, k, &s->tombOverlayImages[k])) return NULL;
    s->tombOverlay = (CityOverlayRefreshContext){
        .highestBuildingId = (const int32_t *)(const void *)s->lifecycle.highestBuildingId,
        .buildings = s->saved->view.buildings,
        .tombs = {&s->tombOverlayImages[0].images, &s->tombOverlayImages[1].images,
            &s->tombOverlayImages[2].images, &s->tombOverlayImages[3].images}};
    return &s->tombOverlay;
}
