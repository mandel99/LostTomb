/* Native global addresses of the saved scene chunks. */
#include "scenario/SavedSceneNative.h"

#include <stddef.h>

#include "scenario/SavedGameSchema.h"

const uint32_t savedSceneNativeAddresses[SavedSceneChunks] = {
    0x00E38EA8u, 0x00E38EA9u, 0x00E38EAAu, 0x00E38EABu, 0x00E945C0u, 0x00E945C4u,
    0x00E92E50u, 0x00B7482Cu, 0x00B67D1Cu, 0x00B4E6FCu, 0x00AF598Cu, 0x00AE8E7Cu,
    0x00B350DCu, 0x00B285CCu, 0x00ADC36Cu, 0x00ACF85Cu, 0x00AC2D4Cu, 0x00AB623Cu,
    0x00A9CC1Cu, 0x009D1B1Cu, 0x009C500Cu, 0x00BCD5F8u, 0x00D04E58u, 0x00C8AD38u,
    0x00BCB9C8u, 0x00BCB9BCu, 0x00BCB9B8u, 0x00BCB9B4u, 0x00EA1870u, 0x00EA186Cu,
    0x00EA182Cu, 0x00EAAC28u, 0x007999D8u, 0x00E94E04u, 0x0078D7CCu, 0x0078D7C4u,
    0x0078D7C0u, 0x0078D7BCu, 0x0078D7C8u, 0x0078D78Cu, 0x0078D79Cu, 0x00D3B384u,
    0x00D3B380u, 0x00BCA2BCu, 0x00BCA2C0u, 0x00605A40u, 0x0078D7A0u, 0x00775910u,
    0x0077590Cu, 0x00784F14u, 0x0077DE00u, 0x0078D6DCu, 0x0078D64Cu, 0x005D2C48u,
    0x00D056E0u, 0x00D056DCu, 0x00D056D8u, 0x00D056D4u, 0x00D056D0u, 0x00D056CCu,
    0x00D056C8u, 0x00D056C4u, 0x00D056C0u, 0x00D056BCu, 0x00D056B8u, 0x00D056B4u,
    0x00D056B0u, 0x00D056ACu, 0x00D056A8u, 0x00D056A4u, 0x00D056A0u, 0x00D0569Cu,
    0x00D05698u, 0x00D05694u, 0x00D05690u, 0x007848D8u, 0x0078D7B8u, 0x00E95228u,
    0x00E951F0u, 0x00E951ECu, 0x00E951E8u, 0x00E951C4u, 0x00E95174u, 0x00E95124u,
    0x0078D804u, 0x0078D800u, 0x00D056FCu, 0x00E38EB0u, 0x00E38EB4u, 0x00E38EB8u,
    0x0077D160u, 0x00E38EBCu, 0x00702900u, 0x0078D790u, 0x0077AF00u, 0x0077AEFCu,
    0x0078DD90u, 0x0078D9A8u, 0x0078E178u, 0x0078D830u, 0x0078D828u, 0x00D0564Cu,
    0x00D05648u, 0x00D05644u, 0x00D05640u, 0x0078D7A8u, 0x0078D7A4u, 0x0078D7ACu,
    0x00D0563Cu, 0x00D05638u, 0x00D05634u, 0x00D05630u, 0x00D0562Cu, 0x007900B8u,
    0x0077646Cu, 0x0077592Cu, 0x00BCB9ACu, 0x0078D7B4u, 0x00EADFDCu, 0x00EADFD8u,
    0x00EADFD4u, 0x00EADFD0u, 0x00BCA318u, 0x00BCA31Cu, 0x00BCA320u, 0x00BCA324u,
    0x00775900u, 0x0078D5C4u, 0x0078D5C0u, 0x00E37078u, 0x00E94DDCu, 0x0078D7B0u,
    0x00BC96C4u, 0x00BC96C0u, 0x00E38EF4u, 0x00A5D4CCu, 0x00785D70u, 0x00EAAF68u,
    0x009784D8u, 0x00D056E4u, 0x009763B8u, 0x007843D8u, 0x0077F748u, 0x00776FB0u,
    0x00A43EACu, 0x00978D88u, 0x005C1140u, 0x00D38360u, 0x00978D9Cu, 0x005C1350u,
    0x00D0568Cu, 0x00D05688u, 0x00D05684u, 0x00D05680u, 0x00D0567Cu, 0x00D05678u,
    0x00D05674u, 0x00D05670u, 0x00D0566Cu, 0x00D05668u, 0x00D05664u, 0x00D05660u,
    0x00D0565Cu, 0x00D05658u, 0x00D05654u, 0x00D05650u, 0x007027B8u, 0x006FDC88u,
    0x00A9010Cu, 0x007027B4u, 0x00A509BCu, 0x005E45B0u, 0x005E46A0u, 0x0078D798u,
    0x00E39080u, 0x006FDCE0u, 0x005C1F80u, 0x005C1488u, 0x005C1E18u, 0x005C2208u,
    0x005C1710u,
};

/* Single address registry for runtime adapters. Native addresses stay here;
   simulation and scene code refer to semantic symbols from the header. */
static uint32_t NativeSymbolAddress(SavedSceneNativeSymbolContext symbol)
{
    switch(symbol){
    case SceneNativeMenuCounts:return 0x006fdc58u;
    case SceneNativeMenuFlags:return 0x006fdc88u;
    case SceneNativeTutorialFlags:return 0x007027b8u;
    case SceneNativeDay:return 0x0078d7c4u;
    case SceneNativeTotalDays:return 0x0078d7c8u;
    case SceneNativeCurrentMonth:return 0x0078d7c0u;
    case SceneNativeTickCounter:return 0x0078d7ccu;
    case SceneNativeTutorialSecond:return 0x007027beu;
    case SceneNativeTutorialThird:return 0x007027b9u;
    case SceneNativeSoundCountdownSecond:return 0x0078d7a8u;
    case SceneNativeSoundCountdownThird:return 0x0078d7a0u;
    case SceneNativeSweepCountdown:return 0x0078d7b0u;
    case SceneNativeSweepTotal:return 0x0078d7acu;
    case SceneNativePyramidCountdown:return 0x0078d7a4u;
    case SceneNativeObeliskState:return 0x00775678u;
    case SceneNativePavedRefresh:return 0x0077567cu;
    case SceneNativeTraderNext:return 0x0077aefcu;
    case SceneNativeTraders:return 0x0077af00u;
    case SceneNativeRouteState:return 0x0077de00u;
    case SceneNativeScenarioStartYear:return 0x007848d8u;
    case SceneNativeFoodEditor:return 0x00784bbcu;
    case SceneNativeSavedDifficulty:return 0x00784cb0u;
    case SceneNativeInterestRate:return 0x00784ddcu;
    case SceneNativeResourceFlags:return 0x00784e7cu;
    case SceneNativeRoutingDirty:return 0x0078d588u;
    case SceneNativeRepairAttempts:return 0x0078d5c0u;
    case SceneNativeRepairFailures:return 0x0078d5c4u;
    case SceneNativeYearExports:return 0x0078d668u;
    case SceneNativeYearImports:return 0x0078d66cu;
    case SceneNativeHighestBuilding:return 0x0078d790u;
    case SceneNativeLocustCountdown:return 0x0078d79cu;
    case SceneNativeNextBuildingSerial:return 0x0078d7b4u;
    case SceneNativeCurrentYear:return 0x0078d7bcu;
    case SceneNativeHouseTickScratch:return 0x0078d7e4u;
    case SceneNativeWellCount:return 0x0078d7f0u;
    case SceneNativeWellIndex:return 0x0078d7f4u;
    case SceneNativeBurningCount:return 0x0078d7fcu;
    case SceneNativeBurningScratch:return 0x0078d800u;
    case SceneNativeBurningTotal:return 0x0078d804u;
    case SceneNativeFireDirection:return 0x0078d808u;
    case SceneNativeHouseCursor:return 0x0078d838u;
    case SceneNativeWellList:return 0x0078d9a8u;
    case SceneNativeBurningList:return 0x0078dd90u;
    case SceneNativeStorageSlots:return 0x007900c0u;
    case SceneNativeDockQueues:return 0x009783a4u;
    case SceneNativeRepairQueue:return 0x009783c0u;
    case SceneNativeGroupChildren:return 0x009784d8u;
    case SceneNativeHousesFrozen:return 0x00978d70u;
    case SceneNativeCriminalTick:return 0x00978d80u;
    case SceneNativeDesirabilityGrid:return 0x00ac2d4cu;
    case SceneNativeRandomGrid:return 0x00acf85cu;
    case SceneNativeBuildingFootprints:return 0x00b285ccu;
    case SceneNativeUndoCursor:return 0x00bc9684u;
    case SceneNativeUndoTicks:return 0x00bc9688u;
    case SceneNativeBuildingTool:return 0x00bc9690u;
    case SceneNativePlacementCursor:return 0x00bc9728u;
    case SceneNativeTilesOutOfRange:return 0x00bc9734u;
    case SceneNativeFloodRevalidation:return 0x00bca30cu;
    case SceneNativeDockCount:return 0x00bcb9b0u;
    case SceneNativeLegionCount:return 0x00bcb9b4u;
    case SceneNativeLastLegionId:return 0x00bcb9b8u;
    case SceneNativeFormations:return 0x00bcb9c8u;
    case SceneNativeSlotWalkers:return 0x00d04e58u;
    case SceneNativeCelebrantCounters:return 0x00d0569cu;
    case SceneNativeCurrentWalker:return 0x00d056f8u;
    case SceneNativeWalkerSequence:return 0x00d056fcu;
    case SceneNativeWalkerNameCounters:return 0x00d05640u;
    case SceneNativeWarningMode:return 0x00e38ea8u;
    case SceneNativeScenarioMode:return 0x00e38ebcu;
    case SceneNativeRuntimeDifficulty:return 0x00e39080u;
    case SceneNativeFireMessageFlag:return 0x00e950e0u;
    case SceneNativeLastCollapseTick:return 0x00e950ecu;
    case SceneNativeLastFireTick:return 0x00e950f0u;
    case SceneNativeFireCount:return 0x00e95178u;
    case SceneNativeCollapseCount:return 0x00e9517cu;
    case SceneNativeMessageNewest:return 0x00e951e8u;
    case SceneNativePopulationMilestones:return 0x00e951c5u;
    case SceneNativeAllowedLegions:return 0x00784d2au;
    case SceneNativeGoalDefinitions:return 0x00784de0u;
    case SceneNativeRiverEntry:return 0x00784c8cu;
    case SceneNativeVegetationRates:return 0x00978d88u;
    case SceneNativeRouteSearchCount:return 0x00eadfd4u;
    case SceneNativeWaterLiftList:return 0x0078e178u;
    case SceneNativeEventManager:return 0x00785d70u;
    case SceneNativeTradeLimits:return 0x0077646cu;
    case SceneNativeDeadlineYear:return 0x0078d7b8u;
    case SceneNativePredatorKind:return 0x00784b94u;
    case SceneNativeRouteBytes:return 0x00c8ad38u;
    case SceneNativeFoodUpdateEditor:return 0x00ea624au;
    case SceneNativeFerryQueues:return 0x00eaaf68u;
    case SceneNativeNegativeInfluence:return 0x00eadcd4u;
    case SceneNativeFormationTotal0:return 0x00d05630u;
    case SceneNativeCityBookmarks:return 0x00e94ddcu;
    case SceneNativeFormationTotal1:return 0x00d05634u;
    case SceneNativeFormationTotal2:return 0x00d05638u;
    case SceneNativeFormationTotal3:return 0x00d0563cu;
    case SceneNativeEmpireRoutes:return 0x00776fb0u;
    case SceneNativeResourcePrices:return 0x005d2c48u;
    case SceneNativeMonumentGoals:return 0x00784de0u;
    case SceneNativeMonumentRequired:return 0x00784de8u;
    case SceneNativeMonumentDelivered:return 0x00784e78u;
    case SceneNativePlayerTitle:return 0x00784f0cu;
    case SceneNativeGraphMode:return 0x00605a40u;
    case SceneNativeIndustryTotal:return 0x0078d6dcu;
    case SceneNativeIndustryActive:return 0x0078d64cu;
    case SceneNativeLegionStarts:return 0x006fdce4u;
    case SceneNativeResourceImportable:return 0x007756f0u;
    case SceneNativeResourceExportable:return 0x00775780u;
    case SceneNativeInvasionSequence:return 0x00775900u;
    case SceneNativeTradeTraded:return 0x0077592cu;
    case SceneNativeSpecialWalkerSpawned:return 0x0078d584u;
    case SceneNativeGatherResource:return 0x0078d58cu;
    case SceneNativeMummyLimit:return 0x0078d798u;
    case SceneNativeTutorialCounter:return 0x0078d828u;
    case SceneNativeStorageRecords:return 0x007900b8u;
    case SceneNativeImageGrid:return 0x00b7482cu;
    case SceneNativeEdgeGrid:return 0x00b67d1cu;
    case SceneNativeOsirisDoubleYieldUsed:return 0x00bca348u;
    case SceneNativeSoldiersAvailable:return 0x00bcb9acu;
    case SceneNativeHighestFormationId:return 0x00bcb9bcu;
    case SceneNativePriestNameCounters:return 0x00d056a0u;
    case SceneNativeFloodQuality:return 0x00d3837cu;
    case SceneNativeCheatRevenge:return 0x00ea137cu;
    case SceneNativeCurrentPharaoh:return 0x00784f08u;
    case SceneNativeEmpireScrollX:return 0x00775910u;
    case SceneNativeEmpireScrollY:return 0x0077590cu;
    case SceneNativeEmpireSlotViews:return 0x007843d8u;
    default:return 0;
    }
}

static void *NativeAtAddress(const SavedSceneStorage *storage,
    uint32_t address, uint32_t bytes);

void *SavedSceneNativeSymbol(const SavedSceneStorage *storage,
    SavedSceneNativeSymbolContext symbol,uint32_t bytes)
{
    const uint32_t address=NativeSymbolAddress(symbol);
    return address!=0?NativeAtAddress(storage,address,bytes):NULL;
}

void *SavedSceneNativeSymbolElement(const SavedSceneStorage *storage,
    SavedSceneNativeSymbolContext symbol,uint32_t element,uint32_t stride,uint32_t bytes)
{
    const uint32_t base=NativeSymbolAddress(symbol);
    if(base==0||(stride!=0&&element>(UINT32_MAX-base)/stride))return NULL;
    return NativeAtAddress(storage,base+element*stride,bytes);
}

static void *NativeAtAddress(const SavedSceneStorage *storage, uint32_t address,
    uint32_t bytes)
{
    ChunkDescriptor shape[SavedSceneChunks];

    SavedGameSchemaBind(shape, storage->destinations, NULL, NULL);
    for (uint32_t i = 0; i < SavedSceneChunks; ++i) {
        const uint32_t base = savedSceneNativeAddresses[i];
        const uint32_t size = (uint32_t)shape[i].elementSize * (uint32_t)shape[i].elementCount;
        if (storage->destinations[i] != NULL && address >= base && bytes <= size
                && address - base <= size - bytes) {
            return (uint8_t *)storage->destinations[i] + (address - base);
        }
    }
    return NULL;
}

void *SavedSceneNativeAddress(const SavedSceneStorage *storage,
    uint32_t address, uint32_t bytes)
{
    return NativeAtAddress(storage, address, bytes);
}
