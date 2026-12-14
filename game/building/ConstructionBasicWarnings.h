#pragma once
#include "runtime/CityWarning.h"
#include "building/ModelTypes.h"
#include "scenario/ScenarioInitCustom.h"
#include "map/TileAdjacency.h"
#include "population/FoodSupplyQuery.h"

typedef struct ConstructionBasicWarnings {
    const uint32_t *editorActive; /* 0x00605A3C */
    CityWarningContext *warnings;
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    /* Building type totals: granary 71, booth 31, bandstand 32, pavilion 33, fort. */
    const int32_t *granaryCount,*boothCount,*bandstandCount,*pavilionCount,*fortCount; /* 0x00705854 0x007057CC 0x007057C4 0x007057C8 0x007058B8 */
    const MapTerrainView *map;
    const uint32_t *nativeMode784bbc; /* 0x00784BBC */
    const FoodSupplyQueryContext *foodSupply;
} ConstructionBasicWarnings;
void ConstructionWarningWorkers(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningGranary(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningBooth(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningBandstand(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningPavilion(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningFort(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningRecruiter(const ConstructionBasicWarnings *,int32_t tool);
void ConstructionWarningWell(const ConstructionBasicWarnings *,int32_t tool,int32_t x,int32_t y);
/* Native004E3330, normal logical return is void. The status exposes native
 * signed-IDIV faults only; on fault the later percentage/post is not reached.
 * foodSupply must share the same actual player selector and49D8 bank. */
PercentageScaleStatus ConstructionWarningFoodSupply(
    const ConstructionBasicWarnings *,int32_t tool);
/* Native selectors stored at605A48. Only AL is consumed by482720. */
uint8_t ConstructionTerrainRule00405b40(uint32_t terrain);
uint8_t ConstructionTerrainRule00405b60(uint32_t terrain);
uint8_t ConstructionTerrainRule00405b80(uint32_t terrain);
