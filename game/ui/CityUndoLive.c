#include "ui/CityUndoLive.h"
#include "building/BuildingTypeIds.h"
#include "commerce/GranaryRepair.h"
#include "monuments/TileRemoval.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "military/FormationIds.h"
#include "building/BuildMenuIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(CityUndoFormation) == 0x90 &&
    offsetof(CityUndoFormation, legionId) == 2 &&
    offsetof(CityUndoFormation, buildingId) == 6 &&
    offsetof(CityUndoFormation, isLegion) == 0x42,
    "native undo formation fields");

static int32_t SignedBits(uint32_t bits)
{
    return bits <= INT32_MAX ? (int32_t)bits :
        (int32_t)((int64_t)bits - INT64_C(0x100000000));
}

static int32_t Add(int32_t a, int32_t b)
{ return SignedBits((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return SignedBits((uint32_t)a - (uint32_t)b); }

static int32_t StorageResourceLimit(
    const BuildingStorageRecord *storages, uint8_t slot,
    int32_t resource)
{
    const BuildingStorageRecord *storage = &storages[slot];
    return storage->resourceState[resource] != 0 ?
        storage->getAmount[resource] : storage->acceptAmount[resource];
}

uint8_t CityUndoStorageLimitExceeded(
    const BuildingTypeRecord *buildings,
    const BuildingStorageRecord *storages,
    int32_t building, int32_t amount, int32_t resource)
{
    const int32_t limit = StorageResourceLimit(storages,
        buildings[building].storageId, resource);
    const int32_t quantity = StorageyardResourceAmount(
        buildings, building, resource);
    return (uint8_t)(limit < SignedBits((uint32_t)quantity + (uint32_t)amount));
}

int32_t CityUndoStorageDeliver(const CityUndoStorageContext *c,
    uint32_t player, int32_t building, int32_t resource, int32_t amount)
{
    const int32_t root = BuildingFollowLink(c->buildings, building);
    const uint8_t slot = c->buildings[root].storageId;
    uint32_t overflow = 0, delivered = 0;
    if (c->buildings[root].numWorkers <= 0 ||
        c->buildings[root].ruinTimer != 0) return 0;
    if (CityUndoStorageLimitExceeded(c->buildings, c->storages,
        root, 0, resource)) return 0;
    const int32_t limit = StorageResourceLimit(c->storages, slot, resource);
    if (CityUndoStorageLimitExceeded(c->buildings, c->storages,
        root, amount, resource)) {
        overflow = (uint32_t)StorageyardResourceAmount(
            c->buildings, root, resource) + (uint32_t)amount - (uint32_t)limit;
    }
    const int32_t remaining = SignedBits((uint32_t)amount - overflow);
    if (remaining <= 0) return remaining;
    do {
        int32_t node = BuildingFollowLink(c->buildings, building);
        int32_t chosen = 0, best = -1;
        for (int32_t index = 0; index < 8; ++index) {
            node = c->buildings[node].nextStorageBuildingId;
            if (node <= 0) return 0;
            const BuildingTypeRecord *room = &c->buildings[node];
            if (room->subtype != 0 && room->subtype != resource) continue;
            const int32_t stock = room->storageLinkAmount;
            if (stock < 400 && stock > best) { best = stock; chosen = node; }
        }
        if (chosen == 0) return 0;
        building = chosen;
        BuildingTypeRecord *room = &c->buildings[chosen];
        const uint32_t counter = player * UINT32_C(0x1276) + (uint32_t)resource;
        c->stock->withdrawn[counter] -= 1u;
        c->stock->stored[counter] += 1u;
        room->subtype = (int16_t)resource;
        room->storageLinkAmount = (int16_t)(uint16_t)
            ((uint16_t)room->storageLinkAmount + 1u);
        const uint32_t image = resource < 31 ?
            *c->stock->pileImageFirst + (uint32_t)resource * 4u - 4u :
            *c->stock->extendedPileImageFirst + (uint32_t)resource * 4u - 124u;
        c->stock->tileImages[room->gridOffset] = image +
            (uint32_t)StorageImageLevel(room->storageLinkAmount);
        ++delivered;
    } while (SignedBits(delivered) < remaining);
    return remaining;
}

/* The granary add 0x0045E220 on the actual records, without the monthly
   food tally. */
static int32_t GranaryAddActual(const CityUndoStorageContext *c,
    int32_t building, int32_t resource, int32_t amount)
{
    return GranaryAddResource(c->buildings, c->storages, building,
        resource, 0, amount, NULL);
}

int32_t CityUndoStoreAnywhere(const CityUndoStorageContext *c,
    int32_t resource, int32_t requested, uint8_t countOnly)
{
    int32_t stored = 0, remaining = requested;
    for (int32_t building = 1; building <= *c->highestBuildingId; ++building) {
        BuildingTypeRecord *b = &c->buildings[building];
        if (b->state != BuildingStateInUse || b->hasRoadAccess == 0 ||
            b->distanceFromEntry <= 0 || b->numWorkers <= 0) continue;
        if (b->buildingType != StorageYard &&
            !((b->buildingType == Granary || b->buildingType == GranaryUp) &&
                resource > 0 && resource < 9)) continue;
        const BuildingStorageRecord *storage = &c->storages[b->storageId];
        const uint8_t policy = storage->resourceState[resource];
        if (policy != 0 && policy != 2) continue;
        const int32_t limit = policy == 0 ? storage->acceptAmount[resource] :
            storage->getAmount[resource];
        int32_t available;
        if (b->buildingType == StorageYard) {
            available = 0;
            int32_t room = b->nextStorageBuildingId;
            while (room != 0) {
                const BuildingTypeRecord *part = &c->buildings[room];
                if (part->subtype == 0) available = Add(available, 400);
                else if (part->subtype == resource) {
                    available = Add(available, Sub(400, part->storageLinkAmount));
                    remaining = requested;
                }
                room = part->nextStorageBuildingId;
            }
            if (limit <= available) available = limit;
            if (remaining <= available) available = remaining;
            if (countOnly == 0)
                (void)CityUndoStorageDeliver(c, *c->currentPlayer,
                    building, resource, available);
        } else if ((b->buildingType == Granary || b->buildingType == GranaryUp) &&
            resource > 0 && resource < 9) {
            available = Sub(limit, b->granaryResourceStored[resource]);
            if (b->granaryResourceStored[0] <= available)
                available = b->granaryResourceStored[0];
            if (available <= 0) continue;
            if (remaining <= available) available = remaining;
            if (countOnly == 0)
                (void)GranaryAddActual(c, building, resource, available);
        } else continue;
        remaining = Sub(remaining, available);
        stored = Add(stored, available);
        requested = remaining;
        if (remaining < 1) return stored;
    }
    return stored;
}

static uint8_t StorageKind(int16_t kind)
{
    return (uint8_t)(kind == Granary || kind == StorageYard || kind == Bazaar ||
        kind == GranaryUp || kind == StorageYardUp || kind == BazaarUp);
}

void CityUndoStorageResetLinks(
    const CityUndoMaintenanceContext *c)
{
    ConstructionSupportContext *support = c->support;
    BuildingTypeRecord *buildings = support->surface->buildings;
    for (int32_t slot = 1; slot < 200; ++slot)
        support->storages[slot].buildingId = 0;
    const int32_t initialBound = *c->highestBuildingId;
    for (int32_t id = 1; id <= initialBound; ++id) {
        const BuildingTypeRecord *b = &buildings[id];
        if (b->state != BuildingStateUnused && StorageKind(b->buildingType) && b->storageId != 0)
            support->storages[b->storageId].inUse = 1;
    }
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        BuildingTypeRecord *b = &buildings[id];
        if (b->state == BuildingStateUnused || !StorageKind(b->buildingType)) continue;
        const uint8_t slot = b->storageId;
        if (slot == 0)
            b->storageId = (uint8_t)ConstructionStorageAllocate(support, id);
        else if (support->storages[slot].buildingId == 0)
            support->storages[slot].buildingId = (int16_t)id;
        else b->storageId = (uint8_t)ConstructionStorageAllocate(support, id);
    }
    *support->highestStorage = 0;
    for (int32_t slot = 1; slot < 200; ++slot)
        if (support->storages[slot].inUse != 0) *support->highestStorage = slot;
}

void CityUndoFerryResetLinks(const CityUndoMaintenanceContext *c)
{
    ConstructionSupportContext *support = c->support;
    BuildingTypeRecord *buildings = support->surface->buildings;
    for (int32_t slot = 1; slot < 50; ++slot)
        support->ferryQueues[slot].buildingId = 0;
    const int32_t initialBound = *c->highestBuildingId;
    for (int32_t id = 1; id <= initialBound; ++id) {
        const BuildingTypeRecord *b = &buildings[id];
        if (b->state != BuildingStateUnused && b->buildingType == FerryLanding && b->ferryQueueId != 0)
            support->ferryQueues[b->ferryQueueId].queue.state = 1;
    }
    if (initialBound > 0) {
        for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
            BuildingTypeRecord *b = &buildings[id];
            if (b->state == BuildingStateUnused || b->buildingType != FerryLanding) continue;
            const uint8_t slot = b->ferryQueueId;
            if (slot == 0) b->ferryQueueId = (uint8_t)
                ConstructionFerryQueueAllocate(support, (uint32_t)id);
            else if (support->ferryQueues[slot].buildingId == 0)
                support->ferryQueues[slot].buildingId = id;
            else b->ferryQueueId = (uint8_t)
                ConstructionFerryQueueAllocate(support, (uint32_t)id);
        }
    }
}

void CityUndoRepairResetLinks(const CityUndoMaintenanceContext *c)
{
    BuildingAllocationContext *allocation = c->allocation;
    BuildingTypeRecord *buildings = allocation->surface->buildings;
    for (int32_t slot = 0; slot < 10; ++slot)
        allocation->repairQueue[slot].buildingId = 0;
    const int32_t initialBound = *c->highestBuildingId;
    for (int32_t id = 1; id <= initialBound; ++id) {
        const BuildingTypeRecord *b = &buildings[id];
        if (b->state != BuildingStateUnused && b->buildingType == Shipwright && b->repairQueueId != 0)
            allocation->repairQueue[b->repairQueueId - 1].active = 1;
    }
    for (int32_t id = 1; id <= *c->highestBuildingId; ++id) {
        const BuildingTypeRecord *b = &buildings[id];
        if (b->state == BuildingStateUnused || b->buildingType != Shipwright) continue;
        const uint8_t slot = b->repairQueueId;
        if (slot == 0)
            BuildingRepairQueueAdd(buildings, id, allocation->repairQueue,
                allocation->outputDebug, allocation->debugUserData);
        else if (allocation->repairQueue[slot - 1].buildingId == 0)
            allocation->repairQueue[slot - 1].buildingId = id;
        else BuildingRepairQueueAdd(buildings, id, allocation->repairQueue,
            allocation->outputDebug, allocation->debugUserData);
    }
}

void CityUndoRestoreHouses(BuildingAllocationContext *allocation,
    MapBuildingTilesContext *tiles)
{
    for (int32_t id = 1; id < BuildingRecordCount; ++id) {
        const BuildingTypeRecord *b = &allocation->surface->buildings[id];
        if (b->state != BuildingStateUnused && b->buildingType >= HouseCrudeHut && b->buildingType <= HousePalatialEstate &&
            b->housePopulation == 0)
            HouseChangeToVacantLots(allocation, tiles, id);
    }
}

void CityUndoPlaceFarm(const FarmTileDrawContext *c,
    int32_t building, uint8_t extra)
{
    const int32_t y = c->surface->buildings[building].y;
    const int32_t x = c->surface->buildings[building].x;
    MapDrawFarm(c, building, x, y, extra);
}

void CityUndoMausoleumImages(MausoleumImageContext *c,
    int32_t building)
{
    const BuildingTypeRecord *b = &c->surface->buildings[building];
    if (b->buildingType != Mausoleum) return;
    const int32_t root = Sub(building, b->subtype);
    for (int32_t part = 0; part < 116; ++part)
        MausoleumUpdateMap(c, Add(root, part));
}

void CityUndoVenueRemove(const CityUndoLiveContext *c,
    int32_t building, int32_t kind)
{
    MapSurfaceContext *surface = c->load->surface;
    MapBuildingTilesContext *tiles = c->load->buildingTiles;
    if (surface->buildings[building].buildingType == FestivalSquare)
        c->load->cities[*c->load->currentPlayer].festivalSquarePlaced = 0;
    uint32_t size;
    switch (kind) {
        case Bandstand: size = 3; break;
        case Booth: size = 2; break;
        case Pavilion: size = 4; break;
        case FestivalSquare: size = 5; break;
        default: size = 0; break;
    }
    uint32_t cell = surface->buildings[building].venueGridOffset;
    const int32_t delta = SignedBits(cell - surface->map->origin);
    const int32_t startX = delta % 228, startY = delta / 228;
    for (uint32_t row = 0; row < size; ++row) {
        int32_t x = startX;
        const int32_t y = Add(startY, (int32_t)row);
        for (uint32_t column = 0; column < size; ++column) {
            uint8_t marker = surface->propertyFlags[cell];
            tiles->sprites[cell] = 0;
            surface->canalWater[cell] = 0;
            surface->propertyFlags[cell] = (uint8_t)(marker & 0xe0u);
            marker = surface->edgeFlags[cell];
            surface->buildingIds[cell] = 0;
            tiles->wallValues[cell] = 0;
            surface->edgeFlags[cell] = (uint8_t)((marker & 0xc0u) | 0x40u);
            const uint32_t flags = surface->map->terrain[cell] & UINT32_C(0x03052ec4);
            surface->imageIds[cell] = 0;
            surface->map->terrain[cell] = flags;
            tiles->rubbleTypes[cell] = (uint8_t)kind;
            if ((flags & 64u) != 0) MapSetRoadTile(c->roads, x, y, 1);
            else if (*c->pavedRefreshPending != 0)
                MapSetRubbleImage(surface, x, y);
            x = Add(x, 1);
            ++cell;
        }
        cell += 228u - size;
    }
    const int32_t endX = Add(startX, (int32_t)size);
    const int32_t endY = Add(startY, (int32_t)size);
    *c->pavedRefreshPending = 0;
    MapRefreshEmptyRegion(surface, startX, startY, endX, endY, 0, 0);
    MapRefreshEmptyRegion(surface, Sub(startX, 5), Sub(startY, 5),
        Add(endX, 5), Add(endY, 5), 1, 0);
    MapRefreshMeadow(surface, startX, startY, endX, endY);
    MapRefreshFloodplain(surface, startX, startY, endX, endY);
    MapRefreshWater(surface, startX, startY, endX, endY, 0);
    MapRefreshMarshland(surface, startX, startY, endX, endY);
    MapRefreshRubble(surface, startX, startY, endX, endY);
    MapRefreshPavedRegion(surface, startX, startY, endX, endY, 1);
    MapRoutingUpdateCitizenRect(c->commit->routing,
        startX, startY, endX, endY, 1);
}

void CityUndoGatehouseRemove(const CityUndoLiveContext *c,
    int32_t building)
{
    BuildingTypeRecord *b = &c->load->surface->buildings[building];
    const int32_t x = b->x, y = b->y;
    for (int32_t index = 0; index < 4; ++index) {
        const GatehouseImagePart *part = &c->commit->gatehouseParts[index];
        const uint8_t angle = b->industryOrientation;
        int32_t partX = x, partY = y;
        if (angle == 0) { partX = Add(x, part->dx); partY = Add(y, part->dy); }
        else if (angle == 1) { partX = Add(x, part->dy); partY = Add(y, part->dx); }
        *c->load->buildingTiles->rows = (uint32_t)part->size;
        *c->load->buildingTiles->columns = (uint32_t)part->size;
        MapClearBuildingTiles(c->load->buildingTiles, building,
            partX, partY);
    }
}

/* Exact immutable5DF970 table, indexed by the retained full direction.
   Odd rows remain present even though the Native producer uses0/2/4/6. */
static const int32_t templePartOffsets[8][2] = {
    {3, 0}, {3, 0}, {0, -3}, {3, 0},
    {-3, 0}, {3, 0}, {0, 3}, {3, 0}
};

static uint32_t TempleGroup(const CityUndoLiveContext *c,
    int32_t direction, int32_t part)
{
    const int32_t view = *c->load->surface->orientation;
    const uint32_t index = ((uint32_t)(direction / 2) * 4u +
        (uint32_t)(view / 2)) * 3u + (uint32_t)part;
    return (uint32_t)c->load->templeImages->tables->templeGroups[index];
}

void CityUndoTempleComplexCreate(const CityUndoLiveContext *c,
    int32_t building, int32_t x, int32_t y, uint32_t owner, int32_t kind,
    uint32_t initialize)
{
    MapSurfaceContext *surface = c->load->surface;
    BuildingTypeRecord *buildings = surface->buildings;
    BuildingTypeRecord *b = &buildings[building];
    if (b->prevPartBuildingId != 0) return;
    int32_t direction;
    if (initialize != 0) {
        const uint32_t player = *c->load->currentPlayer;
        b->templeUpgrade = 0;
        c->support->monuments->players[player].templeComplexPlaced = 1;
        *c->playerExtras[player].templeComplexUpgrades = 2;
        c->load->cities[player].templeComplexBuildingId = building;
        direction = SignedBits(*c->load->allocation->rotation * 2u -
            (uint32_t)*surface->orientation);
        if (direction < 0) direction = Add(direction, 8);
        b->industryOrientation = (uint8_t)direction;
    } else direction = b->industryOrientation;
    int32_t current = building;
    for (int32_t part = 0; part < 3; ++part) {
        uint32_t group;
        if (part == 0) {
            group = TempleGroup(c, direction, 0);
            if (initialize != 0) b->prevPartBuildingId = 0;
        } else {
            const int32_t previous = part == 1 ? building :
                buildings[building].nextPartBuildingId;
            if (initialize != 0) {
                const int32_t px = SignedBits((uint32_t)x +
                    (uint32_t)templePartOffsets[direction][0] * (uint32_t)part);
                const int32_t py = SignedBits((uint32_t)y +
                    (uint32_t)templePartOffsets[direction][1] * (uint32_t)part);
                current = BuildingAllocate(c->load->allocation, owner,
                    (uint32_t)kind, px, py, 0, 0);
                b = &buildings[current];
                b->industryOrientation = (uint8_t)direction;
                (void)MapBuildingUndoCapture(c->capture, current);
                b->prevPartBuildingId = (int16_t)previous;
                buildings[previous].nextPartBuildingId = (int16_t)current;
                b->nextPartBuildingId = 0;
            }
            group = part == 1 ? 570u : TempleGroup(c, direction, part);
        }
        if (initialize != 0) {
            if (direction == WalkerDirectionTop || direction == WalkerDirectionBottom) b->subtype = (int16_t)part;
            else if (direction == WalkerDirectionRight || direction == WalkerDirectionLeft)
                b->subtype = (int16_t)(part + 3);
        }
        const int32_t view = *surface->orientation;
        const uint32_t lateral = direction == WalkerDirectionRight || direction == WalkerDirectionLeft;
        const uint32_t bias = ((view == 0 || view == 4) ? lateral : !lateral) ? 3u : 0u;
        const uint32_t image = surface->groups[group].firstImage + bias;
        const int32_t px = SignedBits((uint32_t)x +
            (uint32_t)templePartOffsets[direction][0] * (uint32_t)part);
        const int32_t py = SignedBits((uint32_t)y +
            (uint32_t)templePartOffsets[direction][1] * (uint32_t)part);
        /* initialize0 deliberately retains the root ID for all three
           rectangles. Native does not advance the linked part here. */
        MapPlaceSurfaceSquare(surface, (uint16_t)current, px, py,
            3, 3, image, 8);
    }
    TempleComplexUpdateDecoration(c->load->templeImages,
        BuildingFollowLink(buildings, current));
    const uint32_t god = BuildingGroupIndex(buildings, current);
    *c->playerExtras[*c->load->currentPlayer].templeGodBonus = god == 4 ? 10u : 0u;
}

static void TempleCreateProvider(void *user, int32_t building,
    int32_t x, int32_t y, uint32_t owner, int32_t kind, uint32_t initialize)
{
    CityUndoTempleComplexCreate(user, building, x, y,
        owner, kind, initialize);
}

static void RestoreTempleToMap(const CityUndoLiveContext *c,
    int32_t building, int32_t kind, int32_t x, int32_t y, int32_t size)
{
    /* The selected65..69 branch of canonical470990 loads its real sprite
       library and invokes only templeComplexCreate. This local context
       view keeps all actual pools/providers and supplies that concrete C
       child without changing shared operation ownership or userData. */
    ConstructionLoadOperations operations = *c->load->operations;
    ConstructionLoadContext load = *c->load;
    operations.userData = (void *)c;
    operations.templeComplexCreate = TempleCreateProvider;
    load.operations = &operations;
    BuildingConstructionAddToMap(&load, *load.currentPlayer,
        kind, building, x, y, size, 0, 0);
}

void CityUndoRestoreBuilding(const CityUndoLiveContext *c,
    int32_t building)
{
    if (building <= 0) return;
    BuildingTypeRecord *buildings = c->load->surface->buildings;
    BuildingTypeRecord *b = &buildings[building];
    int32_t size;
    /* Native property base5D06DC, stride20: its first DWORD is the size.
       imageGroup is a distinct field eight bytes farther into the row. */
    memcpy(&size, c->load->properties[b->buildingType].native00, sizeof(size));
    if ((uint8_t)BuildingIsFarm(buildings, building) != 0)
        CityUndoPlaceFarm(c->farms, building, 0);
    else if (b->buildingType >= TempleComplexOsiris && b->buildingType <= TempleComplexBast)
        RestoreTempleToMap(c, building, b->buildingType, b->x, b->y, size);
    else if (b->buildingType == GatehouseUp)
        BuildingConstructionAddToMap(c->load, *c->load->currentPlayer,
            b->buildingType, building, b->x, b->y, size, 0, 0);
    else MapPlaceSurfaceSquare(c->load->surface, (uint16_t)building,
        b->x, b->y, size, size, 0, 0);
    if (b->buildingType == FishingWharf || b->buildingType == TransportWharf || b->buildingType == WarshipWharf)
        b->boatWalkerId = 0;
    if (b->houseSize != 0) b->housePopulation = 0;
    if (StorageKind(b->buildingType)) {
        const uint8_t slot = b->storageId;
        if (slot == 0 || c->support->storages[slot].inUse != 0)
            b->storageId = (uint8_t)ConstructionStorageAllocate(c->support,
                building);
        else {
            c->support->storages[slot].inUse = 1;
            if (*c->support->highestStorage <= slot) *c->support->highestStorage = slot;
        }
    }
    if (b->buildingType == FerryLanding) {
        const uint8_t slot = b->ferryQueueId;
        if (slot == 0 || c->support->ferryQueues[slot].queue.state != 0)
            b->ferryQueueId = (uint8_t)ConstructionFerryQueueAllocate(
                c->support, (uint32_t)building);
        else c->support->ferryQueues[slot].queue.state = 1;
    }
    if (b->buildingType == Shipwright) {
        const uint8_t slot = b->repairQueueId;
        BuildingAllocationContext *allocation = c->load->allocation;
        if (slot == 0 || allocation->repairQueue[slot - 1].active != 0)
            BuildingRepairQueueAdd(buildings, building,
                allocation->repairQueue, allocation->outputDebug,
                allocation->debugUserData);
        else {
            /* Native4859BF sets EBX=1 before485AAA stores BL. The reused
               legacy RestoreRepairSlot comment incorrectly claimed zero. */
            allocation->repairQueue[slot - 1].active = 1;
        }
    }
    const uint32_t player = *c->load->currentPlayer;
    CityRecord *city = &c->load->cities[player];
    const CityUndoPlayerExtras *extras = &c->playerExtras[player];
    switch (b->buildingType) {
        case FestivalSquare:
            b->state = BuildingStateInUse;
            *extras->festivalX = b->x;
            *extras->festivalY = b->y;
            city->festivalSquarePlaced = 1;
            return;
        case VillagePalaceUp: case TownPalaceUp: case CityPalace:
            city->palaceGridOffset = b->gridOffset;
            b->state = BuildingStateInUse;
            city->palaceX = b->x;
            city->palaceY = b->y;
            city->palacePlaced = 1;
            return;
        case PersonalMansion: case FamilyMansion: case DynastyMansion:
            b->state = BuildingStateInUse;
            city->mansionPlaced = 1;
            return;
        case Recruiter:
            city->recruiterGridOffset = b->gridOffset;
            b->state = BuildingStateInUse;
            city->recruiterX = b->x;
            city->recruiterY = b->y;
            *extras->recruiterPlaced = 1;
            return;
        case MilitaryAcademy:
            b->state = BuildingStateInUse;
            city->militaryAcademyPlaced = 1;
            return;
        case DistributionCenter:
            city->distributionCenterGridOffset = b->gridOffset;
            b->state = BuildingStateInUse;
            city->distributionCenterX = b->x;
            city->distributionCenterY = b->y;
            city->distributionCenterPlaced = 1;
            return;
        case FerryLanding:
            if (b->linkedFerryBuildingId > 0)
                buildings[b->linkedFerryBuildingId].linkedFerryBuildingId = building;
            b->state = BuildingStateInUse;
            return;
        case Sphinx:
            city->sphinxStage = (int16_t)*extras->sphinxStageBeforeDelete;
            (void)ConstructionMonumentRegister(c->support, building);
            b->state = BuildingStateInUse;
            return;
        case WarshipWharf:
            b->state = BuildingStateInUse;
            *c->load->warshipWharfCount += 1u;
            return;
        case Pyramid: case SunTemple: case Mausoleum: case SmallObelisk: case LargeObelisk:
            (void)ConstructionMonumentRegister(c->support, building);
            b->state = BuildingStateInUse;
            return;
        default: break;
    }
    if (b->buildingType >= TempleComplexOsiris && b->buildingType <= TempleComplexBast) {
        c->support->monuments->players[player].templeComplexPlaced = 1;
        *extras->templeComplexUpgrades = 2;
        city->templeComplexBuildingId = building;
    }
    b->state = BuildingStateInUse;
}

typedef struct UndoMonumentTileAdapter {
    const CityUndoLiveContext *live;
    MonumentTileContext *method;
    int32_t building;
    int32_t rows, columns;
} UndoMonumentTileAdapter;

/* Concrete adapters to the existing47C480 and477A40 implementations.
   The normalized method sees one selected record; its relative identity is
   translated back to the actual Native building for every child call. */
static void MonumentRemoveTile(void *user, int32_t relativeBuilding,
    int32_t x, int32_t y)
{
    UndoMonumentTileAdapter *a = user;
    MapBuildingTilesContext *tiles = a->live->load->buildingTiles;
    (void)relativeBuilding;
    *tiles->rows = (uint32_t)a->rows;
    *tiles->columns = (uint32_t)a->columns;
    MapClearBuildingTiles(tiles, a->building, x, y);
    a->rows = SignedBits(*tiles->rows);
    a->columns = SignedBits(*tiles->columns);
}

static void MonumentSetTerrain(void *user, int32_t x, int32_t y,
    uint32_t terrain)
{
    UndoMonumentTileAdapter *a = user;
    EditorTerrainSetRockKind(a->live->terrainKind, x, y, terrain);
}

static void MonumentRemoveActual(const CityUndoLiveContext *c,
    int32_t building, enum RotatedMonument kind)
{
    const BuildingTypeRecord *b = &c->load->surface->buildings[building];
    const MonumentImagePart *part =
        &c->load->monumentImages[kind]->parts[b->subtype];
    const MonumentPartDesc selectedPart = { part->size, part->kind };
    MonumentStageBuilding selectedBuilding = {0};
    MapBuildingTilesContext *tiles = c->load->buildingTiles;
    selectedBuilding.x = b->x;
    selectedBuilding.y = b->y;
    selectedBuilding.subtype = 0;
    MonumentTileContext method = {0};
    method.buildings = &selectedBuilding;
    UndoMonumentTileAdapter adapter = {c, &method, building,
        SignedBits(*tiles->rows), SignedBits(*tiles->columns)};
    /* The removal size cells pass through the adapter to 47C480; the
       lighthouse leaves them as the caller had them. */
    method.tileRows = &adapter.rows;
    method.tileColumns = &adapter.columns;
    method.removeTile = MonumentRemoveTile;
    method.setTerrain = MonumentSetTerrain;
    method.userData = &adapter;
    switch (kind) {
        case RotatedLibrary:
            LibraryRemoveTiles(&method, &selectedPart, 0); break;
        case RotatedCaesareum:
            CaesareumRemoveTiles(&method, &selectedPart, 0); break;
        case RotatedLighthouse:
            LighthouseRemoveTiles(&method, &selectedPart, 0); break;
        case RotatedAbuSimbel:
            AbuSimbelRemoveTiles(&method, &selectedPart, 0); break;
        default: break;
    }
}

static void RoyalTombClearActual(const CityUndoLiveContext *c,
    int32_t building, enum RotatedMonument kind)
{
    MapSurfaceContext *surface = c->load->surface;
    const BuildingTypeRecord *b = &surface->buildings[building];
    const MonumentImageContext *image = c->load->monumentImages[kind];
    const MonumentImagePart *part = &image->parts[b->subtype];
    const int32_t size = part->size, x = b->x, y = b->y;
    const int32_t selectedLast = b->subtype == *image->lastPart ? 0 : 1;
    const RoyalTombPartDesc oneCell = {{0, 0}, 1};
    const int32_t projectedGridStart = 0;
    MonumentStageBuilding selectedBuilding = {0};
    /*546660 has no children. Its normalized canonical owner uses a widened
      property cell and omits the Native origin. A one-cell projection lets
      that same algorithm run with the actual origin and BYTE/WORD stores;
      only the selected part/last-part equality is relocated to0/1. */
    for (int32_t dx = 0; dx < size; ++dx) {
        for (int32_t dy = 0; dy < size; ++dy) {
            const uint32_t tile = surface->map->origin +
                (uint32_t)Add(x, dx) + (uint32_t)Add(y, dy) * 228u;
            int16_t buildingId = 0, sprite = 0;
            uint32_t terrain = 0;
            uint8_t bitfields = surface->propertyFlags[tile];
            uint8_t canals = 0, damage = 0, edge = surface->edgeFlags[tile];
            MonumentTileContext method = {0};
            method.buildings = &selectedBuilding;
            method.mapGridStart = &projectedGridStart;
            method.buildingIds = &buildingId;
            method.terrain = &terrain;
            method.bitfields = &bitfields;
            method.canals = &canals;
            method.buildingDamage = &damage;
            method.edge = &edge;
            method.sprite = &sprite;
            switch (kind) {
                case RotatedSmallTomb:
                    method.smallTombDescs = &oneCell;
                    method.smallLastPart = selectedLast;
                    SmallRoyalTombClearTiles(&method, 0); break;
                case RotatedMediumTomb:
                    method.mediumTombDescs = &oneCell;
                    method.mediumLastPart = selectedLast;
                    MediumRoyalTombClearTiles(&method, 0); break;
                case RotatedLargeTomb:
                    method.largeTombDescs = &oneCell;
                    method.largeLastPart = selectedLast;
                    LargeRoyalTombClearTiles(&method, 0); break;
                case RotatedGrandTomb:
                    method.grandTombDescs = &oneCell;
                    method.grandLastPart = selectedLast;
                    GrandRoyalTombClearTiles(&method, 0); break;
                default: break;
            }
            /* Store order and widths from pinned546660, including the
               intermediate terrain clear and distinct WORD sprite grid. */
            surface->buildingIds[tile] = buildingId;
            surface->map->terrain[tile] = 0;
            surface->propertyFlags[tile] = bitfields;
            surface->canalWater[tile] = canals;
            c->load->buildingTiles->wallValues[tile] = sprite;
            surface->edgeFlags[tile] = edge;
            c->load->buildingTiles->sprites[tile] = damage;
            surface->map->terrain[tile] = terrain;
        }
    }
}

static void UndoFort(const CityUndoLiveContext *c, int32_t building)
{
    const BuildingTypeRecord *b = &c->load->surface->buildings[building];
    for (int32_t id = 1; id < 50; ++id) {
        const CityUndoFormation *formation = &c->formations[id];
        if (formation->state == FormationStateUnused || formation->isLegion != 1 ||
            formation->buildingId != building) continue;
        int32_t kind;
        switch (b->subtype) {
            case Charioteer: kind = 2; break;
            case Infantry: kind = 0; break;
            case Archer: kind = 1; break;
            default: return;
        }
        const ConstructionSavedLegion *finished = &c->finishedLegions[kind];
        if (formation->legionId == finished->legionId.bytes.low)
            memcpy(&c->startedLegions[kind], finished, sizeof(*finished));
        return;
    }
}

static void RemoveCreatedTiles(const CityUndoLiveContext *c,
    int32_t building)
{
    BuildingTypeRecord *buildings = c->load->surface->buildings;
    const BuildingTypeRecord *b = &buildings[building];
    /* Native4854C0..485621 reloads the type after each actual child. */
    if (b->buildingType == Pyramid && b->subtype == 0)
        PyramidClearComplexTemple(c->pyramid, building);
    if (b->buildingType == FerryLanding) {
        if (b->linkedFerryBuildingId > 0)
            buildings[b->linkedFerryBuildingId].linkedFerryBuildingId = -1;
        FerryQueuesRelease(c->ferry, building);
    }
    if (b->buildingType == Booth) CityUndoVenueRemove(c, building, Booth);
    if (b->buildingType == Bandstand) CityUndoVenueRemove(c, building, Bandstand);
    if (b->buildingType == Pavilion) CityUndoVenueRemove(c, building, Pavilion);
    if (b->buildingType == Gatehouse) CityUndoGatehouseRemove(c, building);
    if (b->buildingType == GatehouseUp) CityUndoGatehouseRemove(c, building);
    if (b->buildingType == AlexandriaLibrary)
        MonumentRemoveActual(c, building, RotatedLibrary);
    if (b->buildingType == AbuSimbel)
        MonumentRemoveActual(c, building, RotatedAbuSimbel);
    if (b->buildingType == Caesareum)
        MonumentRemoveActual(c, building, RotatedCaesareum);
    if (b->buildingType == Lighthouse)
        MonumentRemoveActual(c, building, RotatedLighthouse);
    if (b->buildingType == SmallRoyalTomb)
        RoyalTombClearActual(c, building, RotatedSmallTomb);
    if (b->buildingType == MediumRoyalTomb)
        RoyalTombClearActual(c, building, RotatedMediumTomb);
    if (b->buildingType == LargeRoyalTomb)
        RoyalTombClearActual(c, building, RotatedLargeTomb);
    if (b->buildingType == GrandRoyalTomb)
        RoyalTombClearActual(c, building, RotatedGrandTomb);
    if (b->buildingType == Fort) UndoFort(c, building);
}

void CityUndoPerform(const CityUndoLiveContext *c)
{
    const CityUndoState *state = c->state;
    if (*state->ready != 1 || *state->available != 1) return;
    const uint32_t cost = *state->cost, player = *c->load->currentPlayer;
    CityRecord *city = &c->commit->cities[player];
    city->treasury = Add(city->treasury, SignedBits(cost));
    *state->available = 0;
    city->constructionCurrentYear -= cost;
    for (int32_t resource = ResourceNone; resource < 36; ++resource)
        if (state->resources[resource] != 0)
            (void)CityUndoStoreAnywhere(c->storage, resource,
                SignedBits(state->resources[resource]), 0);
    const int32_t tool = *state->savedTool;
    const CityUndoMaps *maps = c->maps;
    MapSurfaceContext *surface = c->load->surface;
    BuildingTypeRecord *buildings = surface->buildings;
    const size_t dwordBytes = CityUndoGridCells * sizeof(uint32_t);
    if (tool == ClearLand) {
        int32_t mausoleum = 0;
        for (int32_t i = 0; i < SignedBits(*state->count); ++i) {
            const int32_t building = state->buildingIds[i];
            if (building == 0) continue;
            memcpy(&buildings[building], &state->buildingBackup[i],
                sizeof(BuildingTypeRecord));
            CityUndoRestoreBuilding(c, building);
            if (buildings[building].buildingType == Mausoleum) mausoleum = building;
        }
        /* These are the existing Native undo backups, not new snapshots. */
        memcpy(maps->terrain, maps->savedTerrain, dwordBytes);
        memcpy(maps->canals, maps->savedCanals, CityUndoGridCells);
        memcpy(maps->sprites, maps->savedSprites, CityUndoGridCells);
        memcpy(maps->images, maps->savedImages, dwordBytes);
        memcpy(maps->bitfields, maps->savedBitfields, CityUndoGridCells);
        memcpy(maps->edges, maps->savedEdges, CityUndoGridCells);
        for (uint32_t i = 0; i < CityUndoGridCells; ++i)
            maps->bitfields[i] &= 0xafu;
        CityUndoRestoreHouses(c->load->allocation, c->load->buildingTiles);
        if (mausoleum != 0) CityUndoMausoleumImages(c->mausoleum, mausoleum);
    } else if (tool == IrrigationDitch || tool == Road || tool == MudWall || tool == BrickWall || tool == Wall) {
        memcpy(maps->terrain, maps->savedTerrain, dwordBytes);
        memcpy(maps->canals, maps->savedCanals, CityUndoGridCells);
        MapRestoreFreeTileImages(surface, maps->savedImages);
    } else if (tool == SmallBridge || tool == LargeBridge) {
        memcpy(maps->terrain, maps->savedTerrain, dwordBytes);
        memcpy(maps->sprites, maps->savedSprites, CityUndoGridCells);
        MapRestoreFreeTileImages(surface, maps->savedImages);
    } else if (tool == Plaza || tool == Gardens) {
        memcpy(maps->terrain, maps->savedTerrain, dwordBytes);
        memcpy(maps->canals, maps->savedCanals, CityUndoGridCells);
        memcpy(maps->bitfields, maps->savedBitfields, CityUndoGridCells);
        memcpy(maps->edges, maps->savedEdges, CityUndoGridCells);
        MapRestoreFreeTileImages(surface, maps->savedImages);
    } else if (*state->count != 0) {
        if (tool == WaterLiftTool) {
            memcpy(maps->terrain, maps->savedTerrain, dwordBytes);
            memcpy(maps->canals, maps->savedCanals, CityUndoGridCells);
            MapRestoreFreeTileImages(surface, maps->savedImages);
        }
        for (int32_t i = 0; i < SignedBits(*state->count); ++i) {
            const int32_t building = state->buildingIds[i];
            if (building == 0) continue;
            RemoveCreatedTiles(c, building);
            buildings[building].state = BuildingStateUndo;
        }
    }
    MapRoutingInitializeCitizen(c->commit->routing);
    MapRoutingInitializeNoncitizen(c->commit->routing);
    MapRoutingInitializeWalls(c->commit->routing);
    *state->count = 0;
    CityUndoStorageResetLinks(c->maintenance);
    CityUndoFerryResetLinks(c->maintenance);
    CityUndoRepairResetLinks(c->maintenance);
    MonumentRebuildPlayerSlots(c->support->monuments);
    MapRefreshAllTiles(surface);
}

void CitySidebarUndo(const CityUndoLiveContext *c)
{
    CityUndoPerform(c);
    *c->redraw = 1;
}
