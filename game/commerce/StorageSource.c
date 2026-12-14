/* Nearest storage source for monument and building supply. */
#include "commerce/StorageSource.h"
#include "building/BuildingTypeIds.h"

#include <string.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/TradeIds.h"

enum {
    
    YardParts = 8,
    FullLoad = 400,
    Far = 10000
};

static int32_t Stockpiled(const StorageSourceContext *c, int32_t resource)
{
    int32_t value;
    value = ((const ScenarioPlayerRuntime *)(const void *)c->players +
        *c->currentPlayer)->resourceStockpiled[resource];
    return value;
}

static int32_t GranaryStock(const BuildingTypeRecord *b, int32_t resource)
{
    return b->granaryResourceStored[resource];
}

static int32_t Distance(const StorageSourceContext *c, const BuildingTypeRecord *from,
    const BuildingTypeRecord *to)
{
    return MapDistanceWithPenalty(c->distance, from->x, from->y, to->x, to->y,
        to->distanceFromEntry, from->distanceFromEntry);
}

int32_t StorageFindSource(StorageSourceContext *c, int32_t buildingId,
    int32_t resource, int8_t requireStock)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    const int granaryResource = resource >= 1 && resource <= GameMeat;
    int sameNetwork = 1;
    int32_t best = 0, bestDistance = Far;

    if (Stockpiled(c, resource) != 0) {
        return 0;
    }
    switch (b->buildingType) {
    case Granary: case StorageYard:
        if (c->slots[b->runtimeValueC1].resourceState[resource] != StorageOrderGet) {
            break;
        }
        sameNetwork = 0;
        break;
    case Pyramid: case SunTemple: case Mausoleum: case AlexandriaLibrary: case Caesareum: case Lighthouse:
    case SmallRoyalTomb: case AbuSimbel: case MediumRoyalTomb: case LargeRoyalTomb: case GrandRoyalTomb:
        sameNetwork = 0;
        break;
    default:
        break;
    }
    for (int32_t slot = 1; slot <= *c->slotCount; ++slot) {
        const StorageSourceSlot *s = &c->slots[slot];
        const int32_t id = s->buildingId;
        const BuildingTypeRecord *source;
        const uint8_t state = s->resourceState[resource];

        if (s->inUse == 0 || id == 0) {
            continue;
        }
        source = &c->buildings[id];
        if (source->state != BuildingStateInUse || id == buildingId ||
                (sameNetwork && source->roadNetworkId != b->roadNetworkId)) {
            continue;
        }
        if (source->buildingType == StorageYard) {
            int32_t total = 0, part = id;
            for (int32_t k = 0; k < YardParts; ++k) {
                const BuildingTypeRecord *p;
                part = c->buildings[part].nextPartBuildingId;
                p = &c->buildings[part];
                /* StorageYard parts keep their stored loads at +0x3C (0x0045BCBE). */
                if (part > 0 && p->storageLinkAmount > 0 && p->subtype == resource) {
                    total += p->storageLinkAmount;
                }
            }
            if ((total >= FullLoad || requireStock == 0) && total > 0 &&
                    (state != StorageOrderGet || requireStock != 0)) {
                const int32_t d = Distance(c, source, b);
                if (d < bestDistance) {
                    bestDistance = d;
                    best = id;
                }
            }
        } else if (granaryResource && source->buildingType == Granary &&
                GranaryStock(source, resource) >= FullLoad && state != StorageOrderGet) {
            const int32_t d = Distance(c, source, b);
            if (d < bestDistance) {
                bestDistance = d;
                best = id;
            }
        }
    }
    if (best > 0) {
        *c->resultY = c->buildings[best].roadAccessY;
        *c->resultX = c->buildings[best].roadAccessX;
        return best;
    }
    return 0;
}
