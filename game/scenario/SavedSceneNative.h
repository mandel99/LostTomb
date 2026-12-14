#pragma once

#include <stdint.h>

#include "scenario/SavedSceneStorage.h"

/* Native process address of each saved chunk: Pharaoh.exe descriptor table
   0x005E09A0 (stride 0x14: codec, address, element size, count, migrations),
   with entries 147..180 filled at startup by 0x004D1350. */
extern const uint32_t savedSceneNativeAddresses[SavedSceneChunks];

/* Semantic IDs for native globals consumed by runtime adapters. Callers must
   not repeat executable addresses; the central resolver below owns them. */
typedef enum SavedSceneNativeSymbolContext {
    SceneNativeMenuCounts, SceneNativeMenuFlags,
    SceneNativeTutorialFlags, SceneNativeObeliskState,
    SceneNativeDay, SceneNativeTotalDays,
    SceneNativeCurrentMonth, SceneNativeTickCounter,
    SceneNativeTutorialSecond, SceneNativeTutorialThird,
    SceneNativeSoundCountdownSecond,
    SceneNativeSoundCountdownThird,
    SceneNativeSweepCountdown, SceneNativeSweepTotal,
    SceneNativePyramidCountdown,
    SceneNativePavedRefresh, SceneNativeTraderNext,
    SceneNativeTraders, SceneNativeRouteState,
    SceneNativeScenarioStartYear, SceneNativeFoodEditor,
    SceneNativeSavedDifficulty, SceneNativeInterestRate,
    SceneNativeResourceFlags, SceneNativeRoutingDirty,
    SceneNativeRepairAttempts, SceneNativeRepairFailures,
    SceneNativeYearExports, SceneNativeYearImports,
    SceneNativeHighestBuilding, SceneNativeLocustCountdown,
    SceneNativeNextBuildingSerial, SceneNativeCurrentYear,
    SceneNativeHouseTickScratch, SceneNativeWellCount,
    SceneNativeWellIndex, SceneNativeBurningCount,
    SceneNativeBurningScratch, SceneNativeBurningTotal,
    SceneNativeFireDirection, SceneNativeHouseCursor,
    SceneNativeWellList, SceneNativeBurningList,
    SceneNativeStorageSlots, SceneNativeDockQueues,
    SceneNativeRepairQueue, SceneNativeGroupChildren,
    SceneNativeHousesFrozen, SceneNativeCriminalTick,
    SceneNativeDesirabilityGrid, SceneNativeRandomGrid,
    SceneNativeBuildingFootprints, SceneNativeUndoCursor,
    SceneNativeUndoTicks, SceneNativeBuildingTool,
    SceneNativePlacementCursor, SceneNativeTilesOutOfRange,
    SceneNativeFloodRevalidation, SceneNativeDockCount,
    SceneNativeLegionCount, SceneNativeLastLegionId,
    SceneNativeFormations, SceneNativeSlotWalkers,
    SceneNativeCelebrantCounters, SceneNativeCurrentWalker,
    SceneNativeWalkerSequence, SceneNativeWalkerNameCounters,
    SceneNativeWarningMode,
    SceneNativeScenarioMode, SceneNativeRuntimeDifficulty,
    SceneNativeFireMessageFlag, SceneNativeLastCollapseTick,
    SceneNativeLastFireTick, SceneNativeFireCount,
    SceneNativeCollapseCount, SceneNativeFoodUpdateEditor,
    SceneNativeFerryQueues, SceneNativeNegativeInfluence,
    SceneNativeMessageNewest,
    SceneNativePopulationMilestones,
    SceneNativeAllowedLegions, /* 784D2A, three WORDs (tutorial messages) */
    SceneNativeGoalDefinitions, /* 784DE0, three int16 goal ids (build popup) */
    SceneNativeRiverEntry, /* 784C8C, two WORDs (x, y) */
    SceneNativeVegetationRates, /* 978D88, four DWORDs */
    SceneNativeRouteSearchCount, /* EADFD4 */
    SceneNativeWaterLiftList, /* 78E178, 4000 WORDs */
    SceneNativeEventManager, /* 785D70: count, events, BYTEs +0x48B4/+0x48B5 */
    SceneNativeTradeLimits, /* 77646C, 36 DWORDs per route */
    SceneNativeDeadlineYear, /* 78D7B8 */
    SceneNativePredatorKind, /* 784B94, signed WORD */
    SceneNativeRouteBytes, /* C8AD38, 1000 slots of 500 bytes */
    SceneNativeFormationTotal0, /* D05630..D0563C, four saved DWORDs */
    SceneNativeCityBookmarks, /* E94DDC, five (grid offset, spare) DWORD pairs */
    SceneNativeFormationTotal1,
    SceneNativeFormationTotal2,
    SceneNativeFormationTotal3,
    SceneNativeEmpireRoutes, /* 776FB0, 50 x 0x144; route kind BYTE at +0x140 (7770F0) */
    SceneNativeResourcePrices, /* 5D2C48, 36 x {buy, sell} DWORD pairs */
    SceneNativeMonumentGoals, /* 784DE0, 3 WORD monument goal definitions */
    SceneNativeMonumentRequired, /* 784DE8, 36 DWORD provisions required */
    SceneNativeMonumentDelivered, /* 784E78, 36 DWORD provisions delivered */
    SceneNativePlayerTitle, /* 784F0C, DWORD text 0x98 entry of the player title */
    SceneNativeGraphMode, /* 605A40, DWORD population advisor graph layout 0..5 */
    SceneNativeIndustryTotal, /* 78D6DC, 36 DWORDs industry buildings per resource */
    SceneNativeIndustryActive, /* 78D64C, 36 DWORDs working industry buildings */
    SceneNativeLegionStarts, /* 6FDCE4, three saved legion ids, stride 12; the saved chunk 0x006FDCE0 holds 12 bytes */
    SceneNativeResourceImportable, /* 7756F0, 36 DWORDs */
    SceneNativeResourceExportable, /* 775780, 36 DWORDs */
    SceneNativeInvasionSequence, /* 775900, WORD */
    SceneNativeTradeTraded, /* 77592C, 36 DWORDs per route */
    SceneNativeSpecialWalkerSpawned, /* 78D584 */
    SceneNativeGatherResource, /* 78D58C */
    SceneNativeMummyLimit, /* 78D798 */
    SceneNativeTutorialCounter, /* 78D828 */
    SceneNativeStorageRecords, /* 7900B8, 200 storage records of 0xC4 bytes */
    SceneNativeImageGrid, /* B7482C, 228 x 228 DWORDs */
    SceneNativeEdgeGrid, /* B67D1C, 228 x 228 BYTEs */
    SceneNativeOsirisDoubleYieldUsed, /* BCA348, BYTE */
    SceneNativeSoldiersAvailable, /* BCB9AC */
    SceneNativeHighestFormationId, /* BCB9BC */
    SceneNativePriestNameCounters, /* D056A0, five DWORDs */
    SceneNativeFloodQuality, /* D3837C */
    SceneNativeCheatRevenge, /* EA137C, BYTE */
    SceneNativeCurrentPharaoh, /* 784F08, DWORD text 151 entry of the ruling pharaoh */
    SceneNativeEmpireScrollX, /* 775910, the empire map's view left */
    SceneNativeEmpireScrollY, /* 77590C, the empire map's view top */
    SceneNativeEmpireSlotViews, /* 7843D8, 40 x 0x20: the empire file's slot headers (view points) */
} SavedSceneNativeSymbolContext;

/* Runtime-only globals are not serialized and must be owned by the host. */
void *SavedSceneNativeSymbol(const SavedSceneStorage *storage,
    SavedSceneNativeSymbolContext symbol, uint32_t bytes);
void *SavedSceneNativeSymbolElement(const SavedSceneStorage *storage,
    SavedSceneNativeSymbolContext symbol, uint32_t element, uint32_t stride,
    uint32_t bytes);
/* A native address that no symbol names. The chunks carry their own native
   bases, so a range the original keeps contiguous may be split over several
   of them, and each cell has to be resolved on its own address. */
void *SavedSceneNativeAddress(const SavedSceneStorage *storage,
    uint32_t address, uint32_t bytes);
