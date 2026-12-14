/* Raw material deliveries to workshops and monuments. */
#include "commerce/IndustryDelivery.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"

#include "core/PercentageScale.h"
#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "commerce/TradeIds.h"
#include "commerce/WorkshopInputIds.h"


int32_t IndustryMaterialType(int32_t resource)
{
    static const int8_t types[35] = {
        -1, -1, WorkshopInputMeat, -1, -1, -1, -1, -1, WorkshopInputGameMeat, WorkshopInputStraw, WorkshopInputWeapons, WorkshopInputClay, WorkshopInputBricks, WorkshopInputPottery, WorkshopInputBarley, WorkshopInputBeer, WorkshopInputFlax, WorkshopInputLinen, WorkshopInputGems, -1,
        WorkshopInputWood, WorkshopInputGold, WorkshopInputReeds, WorkshopInputPapyrus, WorkshopInputPlainStone, WorkshopInputLimestone, -1, -1, WorkshopInputChariots, WorkshopInputCopper, WorkshopInputSandstone, WorkshopInputOil, WorkshopInputHenna, WorkshopInputPaint, WorkshopInputLamps
    };
    return (uint32_t)resource < 35u ? types[resource] : -1;
}

int32_t IndustryMaterialResource(int32_t type)
{
    static const int8_t resources[27] = {
        -1, Flax, -1, PlainStone, Wood, Clay, Limestone, Bricks, Weapons, Barley, Gems, Reeds, Papyrus, Straw, Chariots, Gold, Linen, Copper, Sandstone, -1,
        Henna, Meat, GameMeat, Oil, Pottery, Paint, Lamps
    };
    return (uint32_t)type < 27u ? resources[type] : -1;
}

int32_t IndustryCapacity(int32_t buildingType)
{
    switch (buildingType) {
    case SenetHouse: case ScribalSchool: return 300;
    case Mortuary: case Library: return 500;
    case VillagePalace: case TownPalace: case TaxCollector: case TaxCollectorUp: case Courthouse: case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        return 100000;
    default: return 200;
    }
}

int IndustryAcceptsGoods(int32_t buildingType)
{
    if (buildingType >= Brewery && buildingType <= Potter) {
        return 1;
    }
    switch (buildingType) {
    case SenetHouse: case Mortuary: case ScribalSchool: case Library: case Shipwright: case CarpentersGuild: case BricklayersGuild: case VillagePalaceUp:
    case TownPalaceUp: case CityPalace: case CattleRanch: case PapyrusMaker: case Brickworks: case ChariotMaker: case Zoo: case ArtisansGuild:
    case LampMaker: case PaintMaker:
        return 1;
    default:
        return 0;
    }
}

static const ScenarioPlayerRuntime *DeliveryPlayer(const IndustryDeliveryContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

static BuildingTypeRecord *DeliveryBuilding(const IndustryDeliveryContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

static int32_t PlayerStop(const IndustryDeliveryContext *c, int32_t resource)
{
    return DeliveryPlayer(c)->resourceStockpiled[resource];
}

int32_t IndustryDeliveryDestination(const IndustryDeliveryContext *c,
    const IndustryDeliveryOperations *o, uint32_t walker, int32_t resource,
    uint32_t network)
{
    int32_t bestStock = 10000, bestPending = 10000, index, selected, type;
    BuildingTypeRecord *b;

    if (PlayerStop(c, resource) != 0) {
        return 0;
    }
    type = IndustryMaterialType(resource);
    if (type < BuildingNone) {
        return 0;
    }
    *c->candidateCount = 0;
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        int32_t kind, stock, pending, limit;
        b = DeliveryBuilding(c, id);
        if (b->state != BuildingStateInUse || o->resourceBlocked(o->userData, id) != 0) {
            continue;
        }
        kind = b->buildingType;
        if (!IndustryAcceptsGoods(kind) || b->hasRoadAccess == 0 || b->distanceFromEntry <= 0
                || (b->subtype != type && b->secondaryResourceModel != type) || b->roadNetworkId != network) {
            continue;
        }
        if ((kind == VillagePalaceUp || kind == TownPalaceUp || kind == CityPalace) && b->numWorkers == 0) {
            continue;
        }
        if (b->secondaryResourceModel != 0 && b->secondaryResourceModel == type) {
            stock = b->secondaryInputStock;
            pending = b->destinationPayloadTotal;
        } else {
            stock = b->storageLinkAmount;
            pending = b->destinationWalkerCount;
        }
        limit = IndustryCapacity(kind);
        if (stock + 100 > limit || (pending > 0 && limit - pending * 100 - stock <= 0)) {
            continue;
        }
        if (pending > bestPending || stock > bestStock) {
            continue;
        }
        if (stock < bestStock) {
            *c->candidateCount = 0;
            bestStock = stock;
            bestPending = pending;
        }
        c->candidateBuildings[*c->candidateCount] = id;
        c->candidateTiles[*c->candidateCount] = *c->mapGridStart + b->roadAccessX + b->roadAccessY * 0xe4;
        ++*c->candidateCount;
    }
    index = o->nearest(o->userData, walker, c->candidateTiles, *c->candidateCount);
    selected = index != 0 ? c->candidateBuildings[index - 1] : 0;
    b = DeliveryBuilding(c, selected);
    *c->roadX = b->roadAccessX;
    *c->roadY = b->roadAccessY;
    if (selected != 0) {
        if (b->buildingType == Brickworks && resource == IndustryMaterialResource(b->secondaryResourceModel)) {
            ++b->destinationPayloadTotal;
        } else {
            ++b->destinationWalkerCount;
        }
    }
    return selected;
}

int32_t IndustryMonumentDestination(const IndustryDeliveryContext *c,
    const IndustryDeliveryOperations *o, uint32_t unusedWalker, uint32_t unused,
    int32_t resource, uint32_t network)
{
    int32_t selected, stock, pending, type;
    BuildingTypeRecord *b;

    (void)unusedWalker;
    (void)unused;
    selected = (int32_t)DeliveryPlayer(c)->monumentSiteBuildingId;
    b = DeliveryBuilding(c, selected);
    type = IndustryMaterialType(resource);
    if (resource != Weapons && resource != Chariots) {
        return 0;
    }
    if (PlayerStop(c, resource) != 0 || *c->workshopCount <= 0) {
        return 0;
    }
    if (b->subtype == type) {
        stock = b->storageLinkAmount;
        if (stock >= IndustryCapacity(b->buildingType)) {
            return 0;
        }
        pending = b->destinationWalkerCount;
        if (pending > 0 && IndustryCapacity(b->buildingType) - pending * 100 - stock <= 0) {
            return 0;
        }
    }
    if (b->secondaryResourceModel == type) {
        stock = b->secondaryInputStock;
        if (stock >= IndustryCapacity(b->buildingType)) {
            return 0;
        }
        pending = b->destinationPayloadTotal;
        if (pending > 0 && IndustryCapacity(b->buildingType) - pending * 100 - stock <= 0) {
            return 0;
        }
    }
    if (*c->monumentSites <= 0
            || o->roadAccess(o->userData, b->x, b->y, b->size) == 0
            || b->roadNetworkId != network) {
        return 0;
    }
    if (b->subtype == type) {
        ++b->destinationWalkerCount;
    }
    if (b->secondaryResourceModel == type) {
        ++b->destinationPayloadTotal;
    }
    return selected;
}

static const BuildingTypeRecord *YardBld(const YardDispatchContext *c, int32_t id)
{
    return (const BuildingTypeRecord *)(const void *)c->buildings + id;
}

static const ScenarioPlayerRuntime *YardPlayer(const YardDispatchContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

/* The yard's storage record; storagePolicies views its resource states. */
static const BuildingStorageRecord *YardStorage(const YardDispatchContext *c,
    const BuildingTypeRecord *yard)
{
    return (const BuildingStorageRecord *)(const void *)(c->storagePolicies
        - offsetof(BuildingStorageRecord, resourceState)) + yard->storageId;
}

static int32_t YardStop(const YardDispatchContext *c, int32_t resource)
{
    return YardPlayer(c)->resourceStockpiled[resource];
}

/* First of the yard's eight +0x3A parts holding `resource` without a stop. */
static int PartHolds(const YardDispatchContext *c, int32_t yard, int32_t resource)
{
    int32_t part = yard;
    for (int32_t i = 0; i < 8; ++i) {
        const BuildingTypeRecord *p;
        part = YardBld(c, part)->nextStorageBuildingId;
        p = YardBld(c, part);
        if (part > 0 && p->storageLinkAmount > 0 && YardStop(c, p->subtype) == 0
                && p->subtype == resource) {
            return 1;
        }
    }
    return 0;
}

int32_t StorageYardDispatch(const YardDispatchContext *c,
    const YardDispatchOperations *o, int32_t yard, int32_t gather)
{
    const BuildingTypeRecord *y = YardBld(c, yard);
    const BuildingStorageRecord *storage = YardStorage(c, y);
    const uint8_t network = c->roadNetworks[y->roadAccessY * 0xe4 + *c->mapGridStart + y->roadAccessX];
    int32_t part;

    if (ScaleValueToPercent(y->numWorkers,
            c->modelWorkers[(size_t)y->buildingType * 10u]).value < 0x32) {
        return -1;
    }
    if (gather != 0) {
        for (int32_t r = 1; r < 0x24; ++r) {
            int16_t limit;
            if (storage->resourceState[r] != StorageOrderGet || YardStop(c, r) != 0) {
                continue;
            }
            limit = storage->getAmount[r];
            if (o->storageAmount(o->userData, yard, r) <= limit) {
                *c->gatherResource = r;
                return 0;
            }
        }
    }
    if (*c->workshopCount > 0 && *c->monumentSites != 0) {
        int32_t site;
        const BuildingTypeRecord *m;
        site = (int32_t)YardPlayer(c)->monumentSiteBuildingId;
        m = YardBld(c, site);
        if (y->roadNetworkId == m->roadNetworkId) {
            const int16_t first = m->storageLinkAmount, second = m->secondaryInputStock;
            const int32_t cap = IndustryCapacity(m->buildingType);
            if (second < first) {
                if (second + m->destinationPayloadTotal * 100 < cap && PartHolds(c, yard, Chariots)) {
                    return 0x1c;
                }
                if (first + m->destinationWalkerCount * 100 < cap && PartHolds(c, yard, Weapons)) {
                    return 10;
                }
            } else {
                if (first + m->destinationWalkerCount * 100 < cap && PartHolds(c, yard, Weapons)) {
                    return 10;
                }
                if (second + m->destinationPayloadTotal * 100 < cap && PartHolds(c, yard, Chariots)) {
                    return 0x1c;
                }
            }
        }
    }
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        const BuildingTypeRecord *b = YardBld(c, id);
        const int16_t kind = b->buildingType;
        const int32_t cap = IndustryCapacity(kind);
        if (b->state == BuildingStateUnused || b->numWorkers == 0 || !IndustryAcceptsGoods(kind)
                || o->resourceBlocked(o->userData, id) != 0) {
            continue;
        }
        part = yard;
        for (int32_t i = 0; i < 8; ++i) {
            const BuildingTypeRecord *p;
            int32_t resource, type, demand;
            part = YardBld(c, part)->nextStorageBuildingId;
            p = YardBld(c, part);
            if (part <= 0 || p->storageLinkAmount <= 0 || b->roadNetworkId != network) {
                continue;
            }
            resource = p->subtype;
            if (YardStop(c, resource) != 0) {
                continue;
            }
            type = IndustryMaterialType(resource);
            if (type < BuildingNone) {
                continue;
            }
            demand = YardPlayer(c)->workshopSpace[type];
            if (demand <= 0) {
                continue;
            }
            if (b->subtype == type) {
                if (b->storageLinkAmount < cap && b->storageLinkAmount + 100 <= cap) {
                    return resource;
                }
            } else if (b->secondaryResourceModel != 0 && b->secondaryResourceModel == type) {
                if (b->secondaryInputStock < cap && b->secondaryInputStock + 100 <= cap) {
                    return resource;
                }
            }
        }
    }
    part = yard;
    for (int32_t i = 0;; ++i) {
        const BuildingTypeRecord *p;
        part = YardBld(c, part)->nextStorageBuildingId;
        p = YardBld(c, part);
        if (part >= 1 && p->storageLinkAmount >= 1 && storage->resourceState[p->subtype] == StorageOrderEmpty) {
            return p->subtype;
        }
        if (i >= 7) {
            return -1;
        }
    }
}
