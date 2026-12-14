#include "walker/EntertainerDestination.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord) == 0x108, "building stride");
_Static_assert(offsetof(BuildingTypeRecord, numWorkers) == 0x40, "workers offset");
_Static_assert(offsetof(WalkerQueryRecord, entertainmentBuildingId) == 0x5e, "target offset");

static int IsEligible(const BuildingTypeRecord *b, int16_t first,
    int16_t second, int16_t third)
{
    return b->state == BuildingStateInUse && b->numWorkers > 0 && b->buildingType != BuildingNone &&
        (b->buildingType == first || b->buildingType == second || b->buildingType == third);
}
static int32_t VenueTile(const EntertainerDestinationContext *c,
    const BuildingTypeRecord *b)
{
    return (int32_t)((uint32_t)*c->gridOrigin + (uint32_t)b->roadAccessX +
        (uint32_t)b->roadAccessY * 228u);
}
/* The show-day bytes follow the bazaar supplies (+0xA7..+0xA9). */
static uint8_t ShowDays(const BuildingTypeRecord *b, uint8_t type,
    int firstPass)
{
    if (type == Juggler || (firstPass && (type == SenetPlayer || type == Zookeeper))) return b->jugglerShowDays;
    if (type == Musician) return b->musicianShowDays;
    if (type == Dancer) return b->dancerShowDays;
    return 0;
}
/* 0x00467450 */
int32_t EntertainerDetermineDestination(const EntertainerDestinationContext *c,
    int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    int16_t first = BuildingNone, second = BuildingNone, third = BuildingNone;
    int32_t id, count, chosen, best = 1000, bestId = 0, distance, tile;
    const BuildingTypeRecord *b;
    *c->smallListCount = 0;
    /* Dispatch mapping from Ghidra + legacy; the jump table bytes are not in the pack. */
    switch (w->type) {
    case Juggler: first = Booth; /* fall through */
    case Musician: second = Bandstand; /* fall through */
    case Dancer: third = Pavilion; break;
    case SenetPlayer: first = SenetHouse; break;
    case Zookeeper: first = Zoo; break;
    default: return 0;
    }
    *c->candidateCount = 0;
    for (id = 1; id <= *c->highestBuildingId; ++id) {
        b = &c->buildings[id];
        if (!IsEligible(b, first, second, third)) continue;
        if (BuildingFollowLink(c->buildings, id) != id) continue;
        if (ShowDays(b, w->type, 1) != 0) continue;
        tile = VenueTile(c, b);
        count = *c->candidateCount;
        c->candidateBuildings[count] = id;
        c->candidateTiles[count] = tile;
        *c->candidateCount = count + 1;
    }
    count = *c->candidateCount;
    if (count != 0) {
        if (count < 1) return 0;
        chosen = c->addRouteToClosest(c->userData, walkerId, c->candidateTiles, count);
        /* Native EAX reads 0x00972530 + 4*chosen: building, not tile. */
        return chosen > 0 ? c->candidateBuildings[chosen - 1] : 0;
    }
    MapRoutingEntertainerDistances(c->routing, w->x, w->y);
    for (id = 1; id <= *c->highestBuildingId; ++id) {
        b = &c->buildings[id];
        if (!IsEligible(b, first, second, third)) continue;
        if (BuildingFollowLink(c->buildings, id) != id) continue;
        distance = c->routing->distance[VenueTile(c, b)];
        distance = (int32_t)((uint32_t)distance + ShowDays(b, w->type, 0));
        /* Native does not exclude distance zero, and ties keep the first ID. */
        if (distance < best) { best = distance; bestId = id; }
    }
    if (best >= 1000) return 0;
    w->entertainmentBuildingId = (int16_t)bestId;
    b = &c->buildings[bestId];
    w->destinationX = b->roadAccessX;
    w->destinationY = b->roadAccessY;
    return bestId;
}
