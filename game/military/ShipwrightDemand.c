#include "military/ShipwrightDemand.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"

enum {

    BoatOrderForCity = 0x1000
};

static int32_t ValidWharfBoat(BuildingTypeRecord *b,
    int32_t buildingId, const WalkerQueryRecord *walkers,
    int32_t expectedType)
{
    const int32_t walkerId = b->shipwrightBoatId;
    if (walkerId <= 0) return 0;
    if (walkers[walkerId].state == WalkerStateUnused ||
        (walkers[walkerId].type != expectedType &&
         walkers[walkerId].type != WalkerNone) ||
        walkers[walkerId].buildingId != buildingId) {
        b->shipwrightBoatId = 0;
        return 0;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00460FB0. */
uint8_t ShipwrightBoatNeeded(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t *walkerType)
{
    int32_t wharves[3] = {0, 0, 0};
    int32_t boats[3] = {0, 0, 0};
    const int32_t orderForCity = BoatOrderForCity;
    int32_t orders[3] = {0, 0, 0};
    for (int32_t id = 1; id < BuildingRecordCount; ++id) {
        BuildingTypeRecord *const b = &buildings[id];
        if (b->state != BuildingStateInUse || b->numWorkers == 0) continue;
        if (b->buildingType == FishingWharf) {
            ++wharves[0];
            boats[0] += ValidWharfBoat(b, id, walkers, FishingBoat);
        } else if (b->buildingType == TransportWharf) {
            ++wharves[1];
            boats[1] += ValidWharfBoat(b, id, walkers, Transport);
        } else if (b->buildingType == WarshipWharf) {
            ++wharves[2];
            boats[2] += ValidWharfBoat(b, id, walkers, Warship);
        } else if (b->buildingType == Shipwright && b->runtimeValueB4 != 0) {
            orders[0] += b->runtimeValueB4 == (orderForCity | FishingBoat);
            orders[1] += b->runtimeValueB4 == (orderForCity | Transport);
            orders[2] += b->runtimeValueB4 == (orderForCity | Warship);
        }
    }
    if (orders[0] + boats[0] < wharves[0]) *walkerType = FishingBoat;
    else if (orders[1] + boats[1] < wharves[1]) *walkerType = Transport;
    else if (orders[2] + boats[2] < wharves[2]) *walkerType = Warship;
    else return 0;
    return 1;
}
