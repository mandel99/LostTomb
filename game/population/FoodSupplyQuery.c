#include "population/FoodSupplyQuery.h"
#include "building/BuildingTypeIds.h"

#include "core/PercentageAdjust.h"
#include "core/X87Numeric.h"
#include "simulation/IndustryQueries.h"
#include "commerce/EmpireQueries.h"
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(BuildingTypeRecord) == 264 &&
    sizeof(BuildingModelRecord) == 40 &&
    offsetof(BuildingModelRecord, laborers) == 20 &&
    offsetof(BuildingTypeRecord, templeUpgrade) == 0xa9 &&
    sizeof(EmpireCityRecord) == 106 &&
    offsetof(EmpireCityRecord, sells) == 42,
    "native food-supply building/model/trade views");

/* Native binary64 constants 56F520/56F5A0/56F560/56F5B0/56F588/56F5A8. */
static const double foodOne = 1.0, foodZero = 0.0, foodTen = 10.0;
static const double foodProducePerWorker = 0.16;
static const double foodSoilScale = 0.010101010101010102;

static int32_t Truncate80(const Float80 *value)
{
    return (int32_t)(uint32_t)X87Truncate80(value);
}

static void IncrementDenominator(Float80 *value)
{
    __asm {
        mov eax, value
        fld tbyte ptr [eax]
        fadd foodOne
        fstp tbyte ptr [eax]
    }
}

int32_t FoodSupplyAreaQuality(const FoodSupplyQueryContext *c,
    int32_t x, int32_t y, int32_t columns, int32_t rows)
{
    Float80 denominator, quotient;
    const uint32_t base = (uint32_t)*c->mapOrigin + (uint32_t)y * 228u +
        (uint32_t)x;
    uint32_t sum = 0;
    int32_t result;
    __asm { fld foodZero }
    __asm { fstp tbyte ptr denominator }
    *c->currentTile = base;
    if (rows > 0) for (uint32_t row = 0; row < (uint32_t)rows; ++row) {
        if (columns > 0) for (uint32_t col = 0; col < (uint32_t)columns; ++col) {
            const uint32_t offset = c->footprints[row][col].gridOffset;
            IncrementDenominator(&denominator);
            sum += (uint32_t)c->soilValues[base + offset] + 1u;
        }
    }
    /* Keep the denominator live under FTOL, as the native ST1 guard. */
    __asm {
        fld tbyte ptr denominator
        fild sum
        fdiv st(0), st(1)
        fstp tbyte ptr quotient
    }
    result = Truncate80(&quotient);
    __asm { fstp st(0) }
    return (int32_t)((uint32_t)result + 1u);
}

static uint8_t HasActiveOccupant(const FoodSupplyQueryContext *c,
    int32_t building)
{
    const BuildingTypeRecord *b = &c->buildings[building];
    c->occupancy->gridOrigin = (uint32_t)*c->mapOrigin;
    const uint8_t result = (uint8_t)RegionHasActiveOccupant(
        c->occupancy, b->x, b->y, 3, 3);
    *c->currentTile = c->occupancy->lastOrigin;
    return result;
}

static bool QueryIsFarm(void *data, int32_t building)
{
    const FoodSupplyQueryContext *c = data;
    return (uint8_t)BuildingIsFarm(c->buildings, building) != 0;
}

static bool QueryIsOnFloodplain(void *data, int32_t building)
{
    return HasActiveOccupant(data, building) != 0;
}

static uint8_t IsFloodplainFarm(const FoodSupplyQueryContext *c,
    int32_t building)
{
    const IndustryQueryContext industry = {
        .isFarm = QueryIsFarm, .isOnFloodplain = QueryIsOnFloodplain,
        .userData = (void *)c
    };
    return (uint8_t)BuildingIsFloodplainFarm(&industry, building);
}

int32_t FoodSupplyFarmQuality(const FoodSupplyQueryContext *c,
    int32_t building)
{
    const BuildingTypeRecord *b = &c->buildings[building];
    uint32_t score = (uint32_t)FoodSupplyAreaQuality(c,
        b->x, b->y, 3, 3);
    if (FarmHasWaterAccess(c->buildings, building) &&
        (uint8_t)BuildingIsCropFarm(c->buildings, building))
        score += HasActiveOccupant(c, building) != 0 ? 20u : 40u;
    return (int32_t)score > 99 ? 99 : (int32_t)score;
}

static void CapacityValue(int32_t quality, int32_t workers,
    Float80 *extended, double *spill)
{
    __asm {
        fild quality
        fld foodProducePerWorker
        fmul foodSoilScale
        fmulp st(1), st(0)
        fimul workers
        fmul foodTen
        mov eax, spill
        fst qword ptr [eax]
        mov eax, extended
        fstp tbyte ptr [eax]
    }
}

static void CapacityReload(Float80 *value, double spill, int doubled)
{
    __asm { fld qword ptr spill }
    if (doubled != 0) { __asm { fadd st(0), st(0) } }
    __asm { mov eax, value }
    __asm { fstp tbyte ptr [eax] }
}

int32_t FoodSupplyFarmCapacity(const FoodSupplyQueryContext *c,
    int32_t building, uint8_t configured)
{
    const BuildingTypeRecord *b = &c->buildings[building];
    const int32_t workers = configured != 0 ?
        c->models[b->buildingType].laborers : b->numWorkers;
    const int32_t quality = FoodSupplyFarmQuality(c, building);
    const uint8_t upgraded = b->templeUpgrade;
    Float80 value;
    double spill;
    int doubled = 0;
    int32_t result;
    CapacityValue(quality, workers, &value, &spill);
    if (upgraded != 0) {
        /* These are actual native calls; each type is reloaded after its
         * predicate. The flag-zero path retains the extended result. */
        if ((uint8_t)BuildingIsFarm(c->buildings, building) != 0 &&
            b->buildingType == GrainFarm) doubled = 1;
        else if ((uint8_t)BuildingIsFarm(c->buildings, building) != 0 &&
            b->buildingType == BarleyFarm) doubled = 1;
        CapacityReload(&value, spill, doubled);
    }
    result = Truncate80(&value);
    return result < 1 ? 1 : result;
}

static int32_t WeightedTotal(uint32_t farms, uint32_t other)
{
    Float80 value;
    __asm {
        fild farms
        fdiv foodTen
        fild other
        faddp st(1), st(0)
        fstp tbyte ptr value
    }
    return Truncate80(&value);
}

FoodSupplyQueryResult CityFoodSupplyQuery(
    const FoodSupplyQueryContext *c)
{
    FoodSupplyQueryResult result = {PercentageScaleValue, 0};
    const CityRecord *initial = &c->players[*c->currentPlayer];
    uint32_t ratioFirst = 0, ratioSecond = 0, first = 0, second = 0;
    uint32_t other = 0, town = 0, player;
    int32_t divisor, dividend, amount;

    divisor = initial->importsCurrentYear;
    if (divisor != 0) {
        dividend = initial->importsPreviousYear;
        if (dividend == INT32_MIN && divisor == -1) goto divideFault;
        ratioFirst = (uint32_t)(dividend / divisor) * *c->firstRatioPrice;
    }
    divisor = initial->exportsCurrentYear;
    if (divisor != 0) {
        dividend = initial->exportsPreviousYear;
        if (dividend == INT32_MIN && divisor == -1) goto divideFault;
        ratioSecond = (uint32_t)(dividend / divisor) * *c->secondRatioPrice;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        const BuildingTypeRecord *b = &c->buildings[id];
        if (b->state != BuildingStateInUse) continue;
        if ((uint8_t)BuildingIsFarm(c->buildings, id) == 0 &&
            b->buildingType != CattleRanch) continue;
        if ((uint8_t)BuildingIsFarm(c->buildings, id) != 0 &&
            (uint8_t)BuildingIsFoodFarm(c->buildings, id) == 0)
            continue;
        if (IsFloodplainFarm(c, id) != 0) {
            first += (uint32_t)FoodSupplyFarmCapacity(c, id, 1);
            continue;
        }
        if ((uint8_t)BuildingIsFarm(c->buildings, id) != 0) {
            second += (uint32_t)FoodSupplyFarmCapacity(c, id, 1);
            continue;
        }
        if (b->numWorkers <= 0 || b->farmProgress <= 0) continue;
        const uint32_t price = (uint32_t)c->models[b->buildingType].laborers << 4;
        other += (uint32_t)((int32_t)price / 4);
    }
    other = (uint32_t)AdjustByPercentage((int32_t)other, 80);
    player = *c->currentPlayer;
    first *= 48u; second <<= 6;
    for (uint32_t i = 0; i < EmpireCityCount; ++i) {
        const EmpireCityRecord *city = &c->cities[i];
        if (city->inUse == 0 ||
            (city->kind != EmpireCityPharaohTrade && city->kind != EmpireCityEgyptianTrade && city->kind != EmpireCityForeignTrade) ||
            city->isOpen == 0) continue;
        for (uint32_t resource = Grain; resource <= GameMeat; ++resource) {
            const uint16_t permission = c->players[player].tradeStatus[resource];
            if (permission != 1 && permission != 3) continue;
            if (city->sells[resource] != 1) continue;
            const uint32_t price =
                (uint32_t)c->tradeAmounts[city->routeId].resource[resource] * 100u;
            town += (uint32_t)((int32_t)price / 12);
        }
    }
    amount = WeightedTotal(first + second, town + other + ratioSecond + ratioFirst);
    const TempleWageBonusContext requested = {
        c->buildings, (const uint16_t *)&c->players[player].templeComplexPlaced,
        &c->players[player].templeComplexBuildingId
    };
    const uint32_t selectedPlayer = *c->currentPlayer;
    const TempleWageBonusContext selected = {
        c->buildings, (const uint16_t *)&c->players[selectedPlayer].templeComplexPlaced,
        &c->players[selectedPlayer].templeComplexBuildingId
    };
    const FoodRateContext rate = {&requested, &selected};
    divisor = CityFoodConsumptionRate(&rate); /* Always20 or25. */
    result.value = (int32_t)((uint32_t)amount * 100u) / divisor;
    return result;

divideFault:
    result.status = PercentageScaleSignedDivideOverflow;
    return result;
}
