#include "commerce/ResourceIds.h"
#include "building/BuildingTypeProperties.h"
#include "building/TypeQueries.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "commerce/StorageQueries.h"

#include "walker/RecordQueries.h"
#include "walker/WalkerMotionIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "core/OriginalBugFixes.h"


/* Native0x00485F70; completed C owner reused with explicit state. */
void CityRebuildBuildingTilesAndWalkerChains(
    const BuildingRecord buildings[BuildingRecordCount],
    WalkerRecord walkers[WalkerRecordCount],
    const BuildingTypeProperties *buildingProperties, const int32_t *currentPlayer,
    int32_t *constructionSize,
    BuildingConstructionAddToMapContext addToMap, void *userData)
{
    int32_t buildingId;
    int32_t walkerId;

    for (buildingId = 1; buildingId < BuildingRecordCount;
         ++buildingId) {
        const BuildingRecord *const building =
            &buildings[buildingId];
        /* Fix of an original game bug: the original also put a Rubble
         * record back on the map, although the collapse had cleared its
         * tiles. Its later delete left those tiles with a building id but
         * no building, and the next load drew them black. A Rubble burning
         * ruin still runs: its load clears its tile. */
        if (building->state != BuildingStateUnused &&
            !(OriginalBugFixes && building->state == BuildingStateRubble &&
              building->buildingType != BurningRuin)) {
            const int32_t type = building->buildingType;
            *constructionSize = buildingProperties[type].size;
            addToMap(userData, *currentPlayer, type, buildingId,
                building->x, building->y, *constructionSize, 0, 0);
        }
    }
    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        if (walkers[walkerId].state != WalkerStateUnused) {
            int32_t previous = walkerId;
            int32_t next = walkers[walkerId].nextWalkerIdOnSameTile;
            while (next != 0) {
                if (next == walkerId) {
                    walkers[previous].nextWalkerIdOnSameTile = 0;
                    break;
                }
                previous = next;
                next = walkers[next].nextWalkerIdOnSameTile;
            }
        }
    }
}

/* Native0x0045AA30; completed C owner reused with explicit state. */
void BuildingUpdateHighestIds(
    const BuildingRecord buildings[BuildingRecordCount],
    const BuildingStorageRecord storages[200],
    int32_t *highestId, int32_t *highestIdEver,
    int32_t *highestStorage)
{
    int32_t id;
    *highestId = 0;
    for (id = 1; id < BuildingRecordCount; ++id) {
        if (buildings[id].state != BuildingStateUnused) *highestId = id;
    }
    if (*highestIdEver < *highestId) *highestIdEver = *highestId;
    *highestStorage = 0;
    for (id = 1; id < 200; ++id) {
        if (storages[id].inUse != 0u) *highestStorage = id;
    }
}

static int32_t BuildingDestinationKindCounted(int32_t kind)
{
    if (kind >= Brewery && kind <= Potter) return 1;
    switch (kind) {
        case SenetHouse: case Mortuary: case ScribalSchool: case Library: case Shipwright: case Jeweler:
        case CarpentersGuild: case BricklayersGuild: case VillagePalaceUp: case TownPalaceUp: case CityPalace: case CattleRanch:
        case PapyrusMaker: case Brickworks: case ChariotMaker: case Zoo: case ArtisansGuild: case LampMaker:
        case PaintMaker:
            return 1;
        default:
            return 0;
    }
}

/* Native0x004BC7A0; completed C owner reused with explicit state. */
void BuildingDestinationCountersRebuild(
    BuildingRecord buildings[BuildingRecordCount],
    const WalkerRecord walkers[WalkerRecordCount])
{
    int32_t buildingId;
    int32_t walkerId;
    for (buildingId = 1; buildingId < BuildingRecordCount;
         ++buildingId) {
        BuildingRecord *building = &buildings[buildingId];
        const int32_t kind = building->buildingType;
        if (building->state == BuildingStateInUse &&
            (BuildingDestinationKindCounted(kind) ||
             kind == Granary || kind == Recruiter)) {
            building->destinationWalkerCount = 0;
            building->destinationPayloadTotal = 0;
        }
    }
    for (walkerId = 1; walkerId < WalkerRecordCount;
         ++walkerId) {
        const WalkerRecord *walker = &walkers[walkerId];
        BuildingRecord *destination;
        int32_t kind;
        if (walker->state == WalkerStateUnused || walker->carriedAmount == 0u)
            continue;
        destination = &buildings[walker->entertainmentBuildingId];
        kind = destination->buildingType;
        if (BuildingDestinationKindCounted(kind)) {
            /* Possible native bug/dead branch: the outer native whitelist
             * excludes0x5F, although the reset pass includes it. Retained. */
            if (kind == Recruiter) {
                if (walker->resourceId == Chariots)
                    ++destination->destinationPayloadTotal;
                else if (walker->resourceId == Weapons)
                    ++destination->destinationWalkerCount;
            } else if (kind == Brickworks) {
                if (walker->resourceId == Straw)
                    ++destination->destinationPayloadTotal;
                else if (walker->resourceId == Clay)
                    ++destination->destinationWalkerCount;
            } else {
                ++destination->destinationWalkerCount;
            }
        } else if (kind == Granary) {
            ++destination->destinationWalkerCount;
            destination->destinationPayloadTotal = (int16_t)(
                (uint16_t)destination->destinationPayloadTotal +
                walker->carriedAmount);
        }
    }
}

/* Native0x004D5BC0; completed C owner reused with explicit state. */
void CityFindFestivalSquareAnchor(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t *anchorX, int32_t *anchorY)
{
    int32_t id;
    for (id = 0; id < BuildingRecordCount; ++id) {
        if (buildings[id].state == BuildingStateInUse &&
            buildings[id].buildingType == FestivalSquare) {
            *anchorX = buildings[id].x;
            *anchorY = buildings[id].y;
            return;
        }
    }
    *anchorX = -1;
    *anchorY = -1;
}


/* Native0x004BCA90; completed C owner reused with explicit state. */
void WalkerCountActiveTransportTypes(
    const WalkerRecord *walkers, int32_t *count)
{
    int32_t id;
    *count = 0;
    for (id = 1; id < WalkerRecordCount; ++id)
        if (walkers[id].state != WalkerStateUnused &&
            (walkers[id].type == EnemyWarship || walkers[id].type == EgyptianWarship)) ++*count;
}

/* Native0x004B32C0; completed C owner reused with explicit state. */
void WalkerRouteClean(
    int16_t routeWalkerIds[1000], const WalkerRecord *walkers)
{
    int32_t routeId;
    for (routeId = 1; routeId < 1000; ++routeId) {
        const int32_t walkerId = routeWalkerIds[routeId];
        if (walkerId > 0 && walkerId < WalkerRecordCount &&
            (walkers[walkerId].state != WalkerStateAlive ||
             walkers[walkerId].slotLinkId != routeId))
            routeWalkerIds[routeId] = 0;
    }
}

/* Native0x004A3560; completed C owner reused with explicit state. */
void FerryCheckPassengers(
    WalkerRecord walkers[WalkerRecordCount],
    const FerryPathRecord paths[50])
{
    for (int32_t walkerId = 1;
         walkerId < WalkerRecordCount; ++walkerId) {
        WalkerRecord *walker = &walkers[walkerId];
        if (walker->state == WalkerStateUnused || walker->actionState != WalkerActionOnFerry) continue;

        int32_t pathId;
        for (pathId = 0; pathId < 50; ++pathId) {
            const FerryPathRecord *path = &paths[pathId];
            if (path->active == 0) continue;

            int32_t childSlot;
            for (childSlot = 0; childSlot < 4; ++childSlot) {
                if (path->childWalkerIds[childSlot] == walkerId) break;
            }
            if (childSlot == 4) continue;

            int32_t ownerId;
            for (ownerId = 1; ownerId < WalkerRecordCount;
                 ++ownerId) {
                const WalkerRecord *owner = &walkers[ownerId];
                if (owner->state != 0 && owner->type == FerryBoat &&
                    owner->formationId == pathId) {
                    break;
                }
            }
            if (ownerId < WalkerRecordCount) break;
            pathId = 50;
            break;
        }
        if (pathId == 50) walker->state = WalkerStateDead;
    }
}
