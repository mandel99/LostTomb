/* Industry production progress. */
#include "building/IndustryProduction.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"

#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"

/* modelWorkers views the laborers of the building model rows; the native reads the low WORD. */
static int16_t ModelLaborers(const IndustryProductionContext *c, int32_t type)
{
    const BuildingModelRecord *rows = (const BuildingModelRecord *)(const void *)
        (c->modelWorkers - offsetof(BuildingModelRecord, laborers));
    return (int16_t)rows[type].laborers;
}

static int FestivalGroup2(const IndustryProductionContext *c,
    const IndustryProductionOperations *o, int32_t *god)
{
    const ScenarioPlayerRuntime *p = (const ScenarioPlayerRuntime *)(const void *)c->players
        + *c->currentPlayer;
    const int16_t festival = p->templeComplexEnabled;
    *god = p->templeComplexBuildingId;
    return festival != 0 && o->godGroup(o->userData, *god) == 2;
}

void IndustryProductionUpdate(const IndustryProductionContext *c,
    const IndustryProductionOperations *o)
{
    o->prepareFarms(o->userData);
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        BuildingTypeRecord *b = (BuildingTypeRecord *)(void *)c->buildings + id;
        const int16_t type = b->buildingType;
        int32_t god;

        if (b->state != BuildingStateInUse || b->resourceId == ResourceNone) {
            if (type == CarpentersGuild && b->state != BuildingStateUnused && b->numWorkers > 0
                    && (b->subtype == 0 || b->storageLinkAmount > 0)) {
                b->industryProgress = (int16_t)(b->industryProgress + b->numWorkers);
                if (b->industryProgress > 400) {
                    b->industryProgress = 400;
                }
            }
            continue;
        }
        if (o->isFloodplainFarm(o->userData, id) != 0) {
            if (b->assignedWalkerCount != 0 && o->resourceBlocked(o->userData, id) == 0) {
                b->numWorkers = ModelLaborers(c, type);
            } else {
                b->numWorkers = 0;
            }
        }
        if (b->housesCovered < 1 && o->isFloodplainFarm(o->userData, id) == 0) {
            continue;
        }
        if (b->numWorkers <= 0 || (b->subtype != 0 && b->storageLinkAmount < 100)) {
            continue;
        }
        if (b->secondaryResourceModel != 0 && b->secondaryInputStock < (type != Brickworks ? 100 : 25)) {
            continue;
        }
        if (b->industryCurseDays != 0) {
            --b->industryCurseDays;
            continue;
        }
        if (b->industryPauseDays != 0) {
            --b->industryPauseDays;
        }
        if (o->productionPaused(o->userData, id) == 0) {
            b->industryProgress = (int16_t)(b->industryProgress + b->numWorkers);
        }
        switch (type) {
        case Shipwright: case ClayPit: case Weaver: case Jeweler: case GoldMine: case GemstoneMine: case CopperMine:
            if (FestivalGroup2(c, o, &god)) {
                b->industryProgress = (int16_t)(b->industryProgress + b->numWorkers / 2);
            }
            break;
        case StoneQuarry: case LimestoneQuarry: case CarpentersGuild: case BricklayersGuild: case StonemasonsGuild: case Brickworks: case GraniteQuarry: case SandstoneQuarry:
        case ArtisansGuild:
            if (FestivalGroup2(c, o, &god) && o->templeUpgradePresent(o->userData, god, 1) != 0) {
                b->industryProgress = (int16_t)(b->industryProgress + b->numWorkers / 2);
            }
            break;
        default:
            break;
        }
        if (o->isFarm(o->userData, id) == 0) {
            const int32_t limit = b->subtype != 0 ? 400 : 200;
            if (b->industryProgress > limit) {
                b->industryProgress = (int16_t)(limit);
            }
        }
    }
}
