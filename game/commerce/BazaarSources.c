/* Bazaar buyer source lists. */
#include "commerce/BazaarSources.h"

#include "building/TypeQueries.h"
#include "commerce/StorageSource.h"
#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/TradeIds.h"

static const int32_t luxuryIndex[4] = {9, 11, 10, 8};
static const int32_t luxuryResource[4] = {Pottery, LuxuryGoods, Linen, Beer};

static BuildingTypeRecord *Bld(const BazaarSourceContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

static const StorageSourceSlot *StorageSlot(const BazaarSourceContext *c, int32_t slot)
{
    return (const StorageSourceSlot *)(const void *)c->storages + slot;
}

static int Nearby(const BazaarSourceContext *c, const BuildingTypeRecord *source,
    const BuildingTypeRecord *target)
{
    int32_t dx = source->x - target->x;
    int32_t dy = source->y - target->y;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    *c->distanceX = dx;
    *c->distanceY = dy;
    return (dx > dy ? dx : dy) < 40;
}

static void Append(const BazaarSourceContext *c, int32_t index, int32_t id,
    const BuildingTypeRecord *source)
{
    const int32_t n = c->counts[index];
    c->sources[index][n] = id;
    c->tiles[index][n] = *c->mapGridStart + source->roadAccessX + source->roadAccessY * 0xe4;
    c->counts[index] = n + 1;
}

static const ScenarioPlayerRuntime *Player(const BazaarSourceContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

void BazaarFindSources(const BazaarSourceContext *c,
    const BazaarSourceOperations *o, int32_t walker, int32_t building)
{
    BuildingTypeRecord *target = Bld(c, building);
    const StorageSourceSlot *profile = StorageSlot(c, target->storageId);
    BuildingTypeRecord *home;

    memset(c->counts, 0, 27u * sizeof *c->counts);
    memset(c->tiles, 0, 27u * sizeof *c->tiles);
    memset(c->sources, 0, 27u * sizeof *c->sources);
    memset(c->selected, 0, 27u * sizeof *c->selected);
    for (int32_t store = 1; store <= *c->storageCount; ++store) {
        const StorageSourceSlot *s = StorageSlot(c, store);
        const int32_t id = s->buildingId;
        const BuildingTypeRecord *source;
        int16_t kind;
        if (s->inUse == 0 || id == 0) {
            continue;
        }
        source = Bld(c, id);
        if (source->state != BuildingStateInUse) {
            continue;
        }
        kind = source->buildingType;
        if (kind == Granary || kind == GranaryUp) {
            if (*c->editorActive != 0 || source->hasRoadAccess == 0 || source->distanceFromEntry <= 0
                    || source->roadNetworkId != target->roadNetworkId || !Nearby(c, source, target)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                if (source->granaryResourceStored[r] != 0 && profile->resourceState[r] != 1
                        && target->resourceStock[r - 1] < 20000) {
                    Append(c, r - 1, id, source);
                }
            }
        } else if (kind == StorageYard || kind == StorageYardUp) {
            if (source->hasRoadAccess == 0 || source->distanceFromEntry <= 0 || !Nearby(c, source, target)) {
                continue;
            }
            for (int32_t r = 1; r <= 8; ++r) {
                int16_t trade;
                if (Player(c)->resourceStockpiled[r] != 0 || o->storageAmount(o->userData, id, r) <= 0) {
                    continue;
                }
                if (profile->resourceState[r] == StorageOrderRefuse || target->resourceStock[r - 1] >= 20000) {
                    continue;
                }
                trade = Player(c)->tradeStatus[r];
                if (trade == 1 || trade == 3) {
                    Append(c, r - 1, id, source);
                }
            }
            for (int32_t i = 0; i < 4; ++i) {
                const int32_t index = luxuryIndex[i], r = luxuryResource[i];
                if (Player(c)->resourceStockpiled[r] != 0 || o->storageAmount(o->userData, id, r) <= 0) {
                    continue;
                }
                if (profile->resourceState[r] != 1
                        && target->resourceStock[index] < 20000) {
                    Append(c, index, id, source);
                }
            }
        }
    }
    for (int32_t index = 0; index < 27; ++index) {
        int32_t pick;
        if (c->counts[index] == 0) {
            continue;
        }
        pick = o->nearestTile(o->userData, target->roadAccessX, target->roadAccessY,
            c->tiles[index], c->counts[index]);
        if (pick != 0) {
            c->selected[index] = o->followLink(o->userData, c->sources[index][pick - 1]);
        }
    }
    home = Bld(c, ((const WalkerQueryRecord *)(const void *)c->walkers + walker)->buildingId);
    for (int32_t i = 0; i < 4; ++i) {
        const int16_t left = home->bazaarSupply[i];
        if (left > 0) {
            home->bazaarSupply[i] = (int16_t)(left - 1);
        } else {
            c->counts[luxuryIndex[i]] = 0;
            c->selected[luxuryIndex[i]] = 0;
        }
    }
}
