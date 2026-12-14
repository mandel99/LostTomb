/* Storage yard destination for cart pushers. */
#include "commerce/StorageDeliveryDestination.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>

#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "core/PercentageScale.h"
#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"
#include "building/BuildingStateIds.h"

static const BuildingTypeRecord *Bld(const StorageDestinationContext *c, int32_t id)
{
    return (const BuildingTypeRecord *)(const void *)c->buildings + id;
}

/* The storage record of a yard or granary; storagePolicies views its resource states. */
static const BuildingStorageRecord *Storage(const StorageDestinationContext *c,
    const BuildingTypeRecord *b)
{
    return (const BuildingStorageRecord *)(const void *)(c->storagePolicies
        - offsetof(BuildingStorageRecord, resourceState)) + b->storageId;
}

static int Accepts(const StorageDestinationContext *c,
    const StorageDestinationOperations *o, int32_t source, int32_t id, int32_t resource)
{
    const BuildingTypeRecord *b = Bld(c, id);
    const int32_t root = o->followLink(o->userData, id);
    const BuildingTypeRecord *r = Bld(c, root);
    const BuildingStorageRecord *slot = Storage(c, r);
    const uint8_t policy = slot->resourceState[resource];
    int16_t limit;

    if (source == root && policy != 2) {
        return 0;
    }
    if (policy != 0 && policy != 2) {
        return 0;
    }
    limit = policy == 0 ? slot->acceptAmount[resource] : slot->getAmount[resource];
    if (o->storageAmount(o->userData, root, resource) >= limit) {
        return 0;
    }
    if (ScaleValueToPercent(r->numWorkers,
            c->modelWorkers[(size_t)r->buildingType * 10u]).value < 100) {
        ++*c->understaffed;
        return 0;
    }
    if (b->subtype != 0 && (b->subtype != resource || b->storageLinkAmount >= 400)) {
        return 0;
    }
    return 1;
}

int32_t StorageDeliveryDestination(const StorageDestinationContext *c,
    const StorageDestinationOperations *o, int32_t source, uint32_t walker,
    int32_t resource, uint32_t network)
{
    int32_t index, selected, root;
    const BuildingTypeRecord *r;

    *c->candidateCount = 0;
    if (resource == Gold) {
        return 0;
    }
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        const BuildingTypeRecord *b = Bld(c, id);
        if (b->state != BuildingStateInUse || b->buildingType != StorageRoom || b->hasRoadAccess == 0 || b->distanceFromEntry <= 0
                || b->roadNetworkId != network || !Accepts(c, o, source, id, resource)) {
            continue;
        }
        root = o->followLink(o->userData, id);
        r = Bld(c, root);
        if (r->hasRoadAccess == 1) {
            c->candidateBuildings[*c->candidateCount] = id;
            c->candidateTiles[*c->candidateCount] = *c->mapGridStart + r->roadAccessX
                + r->roadAccessY * 0xe4;
            ++*c->candidateCount;
        } else if (o->roadAccess(o->userData, r->x, r->y, 3) != 0) {
            c->candidateBuildings[*c->candidateCount] = id;
            c->candidateTiles[*c->candidateCount] = *c->roadX + *c->roadY * 0xe4
                + *c->mapGridStart;
            ++*c->candidateCount;
        }
    }
    if (*c->candidateCount == 0) {
        return 0;
    }
    index = o->nearest(o->userData, walker, c->candidateTiles, *c->candidateCount);
    if (index == 0) {
        return 0;
    }
    selected = c->candidateBuildings[index - 1];
    root = o->followLink(o->userData, selected);
    r = Bld(c, root);
    *c->roadX = r->roadAccessX;
    *c->roadY = r->roadAccessY;
    if (r->hasRoadAccess == 1 || o->roadAccess(o->userData, r->x, r->y, 3) != 0) {
        return selected;
    }
    return 0;
}

static int GranaryAccepts(const StorageDestinationContext *c,
    const BuildingTypeRecord *b, int32_t resource)
{
    const BuildingStorageRecord *slot = Storage(c, b);
    const uint8_t policy = slot->resourceState[resource];
    const int16_t stock = b->granaryResourceStored[resource];
    int16_t limit;

    if (policy != 0 && policy != 2) {
        return 0;
    }
    limit = policy == 0 ? slot->acceptAmount[resource] : slot->getAmount[resource];
    if (stock >= limit) {
        return 0;
    }
    if (b->destinationWalkerCount >= 1 && limit - b->destinationPayloadTotal - stock <= 0) {
        return 0;
    }
    return b->granaryResourceStored[0] > 99;
}

int32_t FoodDeliveryDestination(const FoodDestinationContext *c,
    const FoodDestinationOperations *o, int32_t force, int32_t walker, int32_t resource,
    uint32_t network)
{
    const StorageDestinationContext *s = &c->base;
    int32_t stop, index, selected;
    BuildingTypeRecord *b;

    if (*c->editorActive != 0 || resource < Grain || resource > GameMeat) {
        return 0;
    }
    stop = ((const ScenarioPlayerRuntime *)(const void *)c->players
        + *c->currentPlayer)->resourceStockpiled[resource];
    if (stop != 0 && force == 0) {
        return 0;
    }
    *s->candidateCount = 0;
    for (int32_t id = 1; id <= *s->highestBuilding; ++id) {
        const BuildingTypeRecord *g = Bld(s, id);
        const int16_t type = g->buildingType;
        if (g->state != BuildingStateInUse || (type != Granary && type != GranaryUp) || g->hasRoadAccess == 0 || g->distanceFromEntry <= 0
                || g->roadNetworkId != network) {
            continue;
        }
        if (ScaleValueToPercent(g->numWorkers, s->modelWorkers[(size_t)type * 10u]).value
                < 100) {
            ++*s->understaffed;
            continue;
        }
        if (!GranaryAccepts(s, g, resource)) {
            continue;
        }
        s->candidateBuildings[*s->candidateCount] = id;
        (void)o->granaryRoadAccess(o->userData, g->x, g->y);
        s->candidateTiles[*s->candidateCount] = *s->roadX + *s->roadY * 0xe4 + *s->mapGridStart;
        ++*s->candidateCount;
    }
    if (*s->candidateCount == 0) {
        return 0;
    }
    index = o->nearest(o->userData, walker, s->candidateTiles, *s->candidateCount);
    if (index == 0) {
        return 0;
    }
    selected = s->candidateBuildings[index - 1];
    b = (BuildingTypeRecord *)(void *)c->granaries + selected;
    *s->roadX = b->roadAccessX;
    *s->roadY = b->roadAccessY;
    if (selected != 0) {
        const int16_t load = (int16_t)((const WalkerQueryRecord *)(const void *)c->walkers
            + walker)->destinationPayload074;
        ++b->destinationWalkerCount;
        b->destinationPayloadTotal = (int16_t)(b->destinationPayloadTotal + load);
    }
    return selected;
}
