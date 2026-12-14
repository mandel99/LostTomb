#include "simulation/IndustryQueries.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"

enum {
    MonthsPerYear = 12,
    HarvestsPerCrop = 4,
    
    
    GroupLimestoneQuarry = 119,
    GroupGraniteQuarry = 192,
    GroupSandstoneQuarry = 194,
    FarmBarley = 100,
    FarmFlax = 101,
    FarmGrain = 102,
    FarmLettuce = 103,
    FarmPomegranates = 104,
    FarmChickpeas = 105,
    
    FarmFigs = 196,
    FarmHenna = 224
};

int32_t FarmNextHarvestMonth(
    const IndustryQueryContext *c, int32_t building)
{
    int32_t crop = -1, nearest = MonthsPerYear, month = -1, i;
    if (c->isFarm(c->userData, building)) {
        /* Crop row of the farm types (jump table 0x00489314/0x0048933C). */
        switch (c->buildings[building].buildingType) {
        case FarmBarley: crop = 0; break;
        case FarmFlax: crop = 1; break;
        case FarmGrain: crop = 2; break;
        case FarmLettuce: crop = 3; break;
        case FarmPomegranates: crop = 4; break;
        case FarmChickpeas: crop = 5; break;
        case ReedGatherer: crop = 8; break;
        case FarmFigs: crop = 7; break;
        case FarmHenna: crop = 9; break;
        default: break;
        }
    }
    if (c->isOnFloodplain(c->userData, building)) return c->floodSeasonMonth;
    for (i = 0; i < HarvestsPerCrop; ++i) {
        int32_t harvest = c->farmHarvestMonths[crop * HarvestsPerCrop + i];
        int32_t ahead;
        if (harvest == -1) break;
        ahead = harvest - c->currentMonth;
        if (ahead <= 0) ahead += MonthsPerYear;
        if (ahead < nearest) { nearest = ahead; month = harvest; }
    }
    return month;
}

int32_t BuildingIsFloodplainFarm(
    const IndustryQueryContext *c, int32_t building)
{
    return c->isFarm(c->userData, building) &&
        c->isOnFloodplain(c->userData, building);
}

void DrawQuarry(const QuarryDrawContext *c, int32_t resource)
{
    int32_t group = resource == Limestone ? GroupLimestoneQuarry :
        (resource == Granite ? GroupGraniteQuarry :
            GroupSandstoneQuarry);
    c->drawRawProducer(c->userData, c->quarryHelp, resource, group, 0);
}
