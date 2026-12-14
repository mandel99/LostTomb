#pragma once

#include "map/SurfaceTiles.h"
#include "core/PercentageScale.h"

typedef struct TempleWageBonusContext {
    const BuildingTypeRecord *buildings;
    const uint16_t *templeCount; /* 0x00EA5CE8 + player*0x49D8 */
    const int32_t *templeBuilding; /* 0x00EA5F9C + player*0x49D8 */
} TempleWageBonusContext;
typedef struct CompletedMonumentContext {
    MapSurfaceContext *surface;
    const int32_t *pyramidAnchorOffsets; /* 0x005F5D08 */
    const int16_t *sphinxStage; /* 0x00EA5BAA + player*0x49D8 */
} CompletedMonumentContext;
typedef struct ProsperityExplanationContext {
    /* Actual DWORD cells in native sum order; the player cells are player
       0's, each player record is 0x49D8 bytes further. */
    const int32_t *income[4]; /* 0x00EA601C, 0x00EA5CC4, 0x00EA44C0, 0x00EA44D8 */
    const int32_t *expense[5]; /* 0x00EA44F8, 0x00EA4500, 0x00EA44E8, 0x00EA448C, 0x00EA44E0 */
    const int32_t *constructionThisYear; /* 0x00EA44FC */
    const int32_t *supplyLevel; /* 0x00EA41E4 */
    const int32_t *unfilled;     /* 0x00EA4474 */
    const int32_t *unemployment; /* 0x00EA446C */
    const int32_t *wageUnitsLastYear; /* 0x00EA5E18 */
    const int32_t *kingdomWage; /* 0x00EA447C */
    const int32_t *poorHousingPopulation; /* 0x00EA3F78 */
    const int32_t *fineHousingPopulation; /* 0x00EA3F7C */
    const int32_t *population;   /* 0x00EA1894 */
    const int32_t *tributeUnpaid; /* 0x00EA5D58 */
    const int32_t *senetHouseShows; /* 0x00EA5BE8 */
    const int32_t *prosperity; /* 0x00EA5B40 */
    const int32_t *cap;        /* 0x00EA5F18 */
    int32_t *trend;            /* 0x00EA5B54 */
    int32_t *explanation;      /* 0x00EA5CA8 */
    const int32_t *currentYear; /* 0x0078D7BC */
    const int16_t *scenarioStartYear; /* 0x007848D8 */
    const TempleWageBonusContext *temple;
    const CompletedMonumentContext *monuments;
} ProsperityExplanationContext;

/* Complete004C38F0 and00451B10. Monument result is logical AL only; no
   residual upper EAX/flags are exposed. Surface mode3 uses real map logic
   and the actual pyramid-placement scratch, without rendering callbacks. */
int32_t CityTempleComplexWageBonus(
    const TempleWageBonusContext *);
uint8_t CityHasCompletedMonument(
    const CompletedMonumentContext *);
/* Complete0046E410. All player pointers bind the same actual current player.
   Real children leave that selector unchanged. Percentage faults propagate
   before monument checks/output stores, as the original exception does. */
PercentageScaleStatus CityRatingsProsperityExplanation(
    const ProsperityExplanationContext *);
