#include "simulation/FloodStateIds.h"
#include "building/FarmHarvest.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerTypeIds.h"

enum {
    WalkerOnFerry = 6,
    WalkerWaitForFerry = 7,
    /* City warnings 204/205 (0x004E2970), absent from WarningIds.h. */
    WarningBuildGranary = 204,
    WarningBuildGranaries = 205
};

/* Pharaoh.exe 0x00488400: the loads a farm delivers on harvest day. */
int32_t FarmHarvestLoads(
    FarmHarvestContext *context, int32_t buildingId)
{
    BuildingRecord *building;
    int32_t crop = -1;
    uint8_t floodplain;
    int32_t loads;

    if (context->day != 0 && context->day != 7) return 0;
    building = &context->buildings[buildingId];
    if (context->operations.isFarm(context->userData, buildingId)) {
        /* Crop row of the farm types (jump table 0x00488584/0x004885AC). */
        switch (building->buildingType) {
        case BarleyFarm: crop = 0; break;
        case FlaxFarm: crop = 1; break;
        case GrainFarm: crop = 2; break;
        case LettuceFarm: crop = 3; break;
        case PomegranatesFarm: crop = 4; break;
        case ChickpeasFarm: crop = 5; break;
        case FigFarm: crop = 7; break;
        case ReedGatherer: crop = 8; break;
        case HennaFarm: crop = 9; break;
        default: break;
        }
    }
    floodplain = context->operations.isOnFloodplain(
        context->userData, buildingId);
    if (floodplain) {
        if (context->floodState != FloodStateImminent) return 0;
    } else if (!context->cropHarvestEnabled[crop] || context->day != 0) {
        return 0;
    }

    loads = (int32_t)((uint32_t)context->operations.growthPercentage(
        context->userData, buildingId) << 3);
    context->operations.startNewProduction(context->userData, buildingId);
    context->operations.placeFarm(context->userData, buildingId, 0);
    context->operations.reduceFertility(context->userData, buildingId,
        context->operations.hasWaterAccess(context->userData, buildingId) ?
            50 : 80);
    if (floodplain) {
        int32_t walkerId;
        if (context->osirisDoubleFarmYield != 0) {
            loads = (int32_t)((uint32_t)loads + (uint32_t)loads);
            *context->osirisDoubleYieldUsed = 1;
        }
        building->farmLaborDays = 0; /* farm labor days */
        building->numWorkers = 0;
        walkerId = building->farmLaborerId; /* assigned laborer */
        if (walkerId != 0) {
            const WalkerRecord *walker = &context->walkers[walkerId];
            if (walker->state != WalkerStateDead &&
                walker->type == Laborer &&
                walker->actionState != WalkerOnFerry &&
                walker->actionState != WalkerWaitForFerry) {
                context->operations.laborerFindWork(
                    context->userData, walkerId);
            }
            building->farmLaborerId = 0;
        }
    }
    return loads;
}

/* Complete typed orchestration translation of Pharaoh.exe 0x00489510,
 * migrated from the prior LostTomb C owner. */
static int32_t FarmStorageExpected(FarmStorageContext *context,
    int32_t buildingId)
{
    const uint32_t produce = (uint32_t)context->operations.expectedProduce(
        context->userData, buildingId, 1);
    const uint32_t growth = (uint32_t)context->operations.growthPercentage(
        context->userData, buildingId);
    return (int32_t)((produce + growth) * UINT32_C(8));
}

void FarmWarnFoodStorage(FarmStorageContext *context)
{
    int32_t produced = 0;
    int32_t stored = 0;
    int32_t buildingId;

    /* Native 0x00489510 walks every building record; granaries add their
       first food word, floodplain food farms their expected harvest. */
    for (buildingId = 1; buildingId < BuildingRecordCount;
         ++buildingId) {
        const BuildingRecord *building =
            &context->buildings[buildingId];
        if (building->state != BuildingStateInUse) continue;
        if (context->operations.isFloodplainFarm(
                context->userData, (int32_t)buildingId)) {
            int32_t amount = FarmStorageExpected(context, buildingId);
            /* The native recomputes the amount when it is not below 800. */
            if (amount < 800) amount = 800;
            else if ((amount = FarmStorageExpected(context, buildingId)) == 0) continue;
            /* Each crop test asks the farm object again before the type. */
            if (context->operations.isFarm(context->userData, buildingId) &&
                building->buildingType == BarleyFarm) continue;
            if (context->operations.isFarm(context->userData, buildingId) &&
                building->buildingType == FlaxFarm) continue;
            if (context->operations.isFarm(context->userData, buildingId) &&
                building->buildingType == HennaFarm) continue;
            if (context->osirisDoubleFarmYield != 0)
                amount = (int32_t)((uint32_t)amount + (uint32_t)amount);
            produced = (int32_t)((uint32_t)produced + (uint32_t)amount);
        } else if (building->buildingType == Granary ||
                   building->buildingType == GranaryUp) {
            stored = (int32_t)((uint32_t)stored +
                (uint32_t)building->granaryFood[0]);
        }
    }
    {
        const int32_t gap = (int32_t)((uint32_t)produced - (uint32_t)stored);
        if (gap > 3200)
            context->operations.showWarning(
                context->userData, WarningBuildGranaries);
        else if (gap > 50)
            context->operations.showWarning(
                context->userData, WarningBuildGranary);
    }
}

void *FarmObjectConstruct(void *farm)
{
    return farm;
}

void *FarmObjectStaticInit(void *farm)
{
    return FarmObjectConstruct(farm);
}
