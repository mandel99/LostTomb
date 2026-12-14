/* Storage yard supplying a trader's exports. */
#include "commerce/ExportYardSearch.h"
#include "building/BuildingTypeIds.h"

#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/TradeIds.h"

static const BuildingTypeRecord *Record(const uint8_t *buildings, int32_t id)
{
    return (const BuildingTypeRecord *)(const void *)buildings + id;
}

static const BuildingTypeRecord *Bld(const ExportYardContext *c, int32_t id)
{
    return Record(c->buildings, id);
}

/* The storage record of a yard; storagePolicies views its resource states. */
static const BuildingStorageRecord *Storage(const uint8_t *policies,
    const BuildingTypeRecord *yard)
{
    return (const BuildingStorageRecord *)(const void *)(policies
        - offsetof(BuildingStorageRecord, resourceState)) + yard->storageId;
}

static ScenarioPlayerRuntime *Player(uint8_t *players, int32_t index)
{
    return (ScenarioPlayerRuntime *)(void *)players + index;
}

static int32_t GetResource(const ExportYardContext *c)
{
    return Player(c->players, *c->currentPlayer)->tradeExportResource;
}

static void SetResource(const ExportYardContext *c, int32_t v)
{
    Player(c->players, *c->currentPlayer)->tradeExportResource = v;
}

static void AdvanceResource(const ExportYardContext *c)
{
    const int32_t next = GetResource(c) + 1;
    SetResource(c, next >= 0x24 ? 1 : next);
}

int32_t ExportYardSearch(const ExportYardContext *c,
    const ExportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network)
{
    int32_t best = 10000, bestId = 0;
    const BuildingTypeRecord *b;

    AdvanceResource(c);
    for (int32_t r = 1; r < 0x24; ++r) {
        c->exportable[r] = o->canExport(o->userData, *c->currentPlayer, trader, r) != 0;
    }
    for (int32_t i = 1; i < 0x24 && c->exportable[GetResource(c)] == 0; ++i) {
        AdvanceResource(c);
    }
    if (c->exportable[GetResource(c)] == 0) {
        return 0;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        int32_t score = 0x20, part = id;
        b = Bld(c, id);
        if (b->state != BuildingStateInUse || (b->buildingType != StorageYard && b->buildingType != StorageYardUp) || b->hasRoadAccess == 0
                || b->distanceFromEntry <= 0 || b->roadNetworkId != network
                || o->storageAmount(o->userData, id, GetResource(c)) < 100) {
            continue;
        }
        /* Native walks eight +0x3A links and keeps reading record 0 after a zero link. */
        for (int32_t n = 0; n < 8; ++n) {
            part = Bld(c, part)->nextStorageBuildingId;
            if (part != 0 && Bld(c, part)->subtype == GetResource(c)
                    && Bld(c, part)->storageLinkAmount > 0) {
                --score;
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->userData, b->x, b->y, x, y, region,
            b->distanceFromEntry);
        if (score < best) {
            best = score;
            bestId = id;
        }
    }
    b = Bld(c, bestId);
    if (b->hasRoadAccess == 1) {
        *c->roadX = b->roadAccessX;
        *c->roadY = b->roadAccessY;
        return bestId;
    }
    return o->roadAccess(o->userData, b->x, b->y, 3) != 0 ? bestId : 0;
}

static int32_t ImportResource(const ImportYardContext *c)
{
    return Player(c->players, *c->currentPlayer)->tradeImportResource;
}

static void AdvanceImport(const ImportYardContext *c)
{
    const int32_t next = ImportResource(c) + 1;
    Player(c->players, *c->currentPlayer)->tradeImportResource = next >= 0x24 ? Grain : next;
}

int32_t ImportYardSearch(const ImportYardContext *c,
    const ImportYardOperations *o, int32_t x, int32_t y, int32_t trader,
    int32_t region, uint32_t network)
{
    int32_t best = 10000, bestId = 0;
    const BuildingTypeRecord *b;

    AdvanceImport(c);
    for (int32_t r = 1; r < 0x24; ++r) {
        c->importable[r] = o->canImport(o->userData, *c->currentPlayer, trader, r) != 0;
    }
    for (int32_t i = 1; i < 0x24 && c->importable[ImportResource(c)] == 0; ++i) {
        AdvanceImport(c);
    }
    if (c->importable[ImportResource(c)] == 0) {
        return 0;
    }
    for (int32_t id = 1; id < 4000; ++id) {
        const int32_t r = ImportResource(c);
        int32_t score = 0x20, part = id;
        const BuildingStorageRecord *slot;
        uint8_t policy;
        int16_t limit;
        b = Record(c->buildings, id);
        if (b->state != BuildingStateInUse || (b->buildingType != StorageYard && b->buildingType != StorageYardUp) || b->hasRoadAccess == 0
                || b->distanceFromEntry <= 0 || b->roadNetworkId != network || b->numWorkers <= 0) {
            continue;
        }
        slot = Storage(c->storagePolicies, b);
        policy = slot->resourceState[r];
        if (policy != 0 && policy != 2) {
            continue;
        }
        limit = policy == 0 ? slot->acceptAmount[r] : slot->getAmount[r];
        if (o->storageAmount(o->userData, id, r) >= limit
                || o->importCapacity(o->userData, id, r, 400) == 0) {
            continue;
        }
        /* Native walks eight +0x3A links; a zero link reads record 0. */
        for (int32_t n = 0; n < 8; ++n) {
            const BuildingTypeRecord *p;
            part = Record(c->buildings, part)->nextStorageBuildingId;
            p = Record(c->buildings, part);
            if (p->subtype == 0) {
                score -= 8;
            }
            if (part != 0 && p->subtype == ImportResource(c) && p->storageLinkAmount < 400) {
                score -= 4;
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->userData, b->x, b->y, x, y, region,
            b->distanceFromEntry);
        if (score < best) {
            best = score;
            bestId = id;
        }
    }
    b = Record(c->buildings, bestId);
    if (b->hasRoadAccess == 1) {
        *c->roadX = b->roadAccessX;
        *c->roadY = b->roadAccessY;
        return bestId;
    }
    return o->roadAccess(o->userData, b->x, b->y, 3) != 0 ? bestId : 0;
}

static int32_t TraderRotation(const TraderYardContext *c)
{
    return Player(c->players, *c->currentPlayer)->caravanImportResource;
}

static void AdvanceTraderRotation(const TraderYardContext *c)
{
    int32_t v = TraderRotation(c) + 1;
    if (v > 0x23) {
        v = 1;
    }
    Player(c->players, *c->currentPlayer)->caravanImportResource = v;
}

int32_t TraderYardSearch(const TraderYardContext *c,
    const TraderYardOperations *o, int32_t walker, int32_t x, int32_t y, int32_t trader,
    int32_t region)
{
    const WalkerQueryRecord *w = (const WalkerQueryRecord *)(const void *)c->walkers + walker;
    int32_t best = 10000, bestId = 0, importCount = 0;
    const BuildingTypeRecord *b;

    for (int32_t r = 1; r < 0x24; ++r) {
        c->exportable[r] = o->canExport(o->userData, *c->currentPlayer, trader, r) != 0;
        if (w->tradeLoadsHeld > 7) {
            c->exportable[r] = 0;
        }
        c->importable[r] = trader != 0
            && o->canImport(o->userData, *c->currentPlayer, trader, r) != 0;
        if (w->tradeImportLoads > 7) {
            c->importable[r] = 0;
        }
    }
    for (int32_t r = 1; r < 0x24; ++r) {
        if (c->importable[r] == 1) {
            ++importCount;
        }
    }
    for (int32_t id = 1; id < 4000; ++id) {
        const BuildingStorageRecord *slot;
        int32_t wanted = 0, score = 0x20, part = id;
        b = Record(c->buildings, id);
        if (b->state != BuildingStateInUse || (b->buildingType != StorageYard && b->buildingType != StorageYardUp) || b->hasRoadAccess == 0
                || b->distanceFromEntry <= 0 || b->numWorkers == 0) {
            continue;
        }
        slot = Storage(c->storagePolicies, b);
        if (o->yardCanImport(o->userData, walker, w->owner, id, w->tradeCityId) == 0
                && o->yardCanExport(o->userData, walker, w->owner, id, w->tradeCityId) == 0) {
            continue;
        }
        for (int32_t r = 1; r < 0x24; ++r) {
            const uint8_t policy = slot->resourceState[r];
            if (policy != 1 && policy != 3
                    && o->canImport(o->userData, *c->currentPlayer, trader, r) != 0) {
                ++wanted;
            }
        }
        for (int32_t n = 0; n < 8; ++n) {
            const BuildingTypeRecord *p;
            part = Record(c->buildings, part)->nextStorageBuildingId;
            p = Record(c->buildings, part);
            if (part != 0 && c->exportable[p->subtype] != 0) {
                score -= 4;
            }
            if (importCount != 0 && wanted != 0 && slot->emptyAll == 0) {
                for (int32_t tries = 1;;) {
                    AdvanceTraderRotation(c);
                    if (slot->resourceState[TraderRotation(c)] != StorageOrderRefuse || ++tries >= 0x24) {
                        break;
                    }
                }
                if (slot->resourceState[TraderRotation(c)] != StorageOrderRefuse) {
                    const int16_t held = p->subtype;
                    if (held == 0) {
                        score -= 0x10;
                    }
                    if (part != 0 && c->importable[held] != 0 && p->storageLinkAmount < 400
                            && held == TraderRotation(c)) {
                        score -= 8;
                    }
                }
            }
        }
        if (score >= 0x20) {
            continue;
        }
        score += o->distance(o->userData, b->x, b->y, x, y, region,
            b->distanceFromEntry);
        if (score < best) {
            best = score;
            bestId = id;
        }
    }
    b = Record(c->buildings, bestId);
    if (b->hasRoadAccess == 1) {
        *c->roadX = b->roadAccessX;
        *c->roadY = b->roadAccessY;
        return bestId;
    }
    return o->roadAccess(o->userData, b->x, b->y, 3) != 0 ? bestId : 0;
}
