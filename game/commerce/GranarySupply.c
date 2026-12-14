#include "commerce/GranarySupply.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/TradeIds.h"

_Static_assert(sizeof(BuildingTypeRecord) == 0x108 &&
    offsetof(BuildingTypeRecord, hasRoadAccess) == 0x44 &&
    offsetof(BuildingTypeRecord, granaryResourceStored) == 0x56 &&
    offsetof(BuildingTypeRecord, storageId) == 0xc1 &&
    sizeof(GranarySupplyCandidates) == 200 &&
    offsetof(BuildingStorageRecord, resourceState) == 0x0a &&
    offsetof(BuildingStorageRecord, acceptAmount) == 0x34 &&
    offsetof(BuildingStorageRecord, getAmount) == 0x7c &&
    offsetof(GranaryDispatchBuilding, buildingType) == 0x10,
    "native granary record fields");

/* Complete prior Granary.c algorithm, native0045E040; no native callees. */
void GranarySupplyCalculate(const GranarySupplyContext *c)
{
    memset(c->candidates, 0, sizeof(*c->candidates));
    memset(c->resourceTotals, 0, 36 * sizeof(*c->resourceTotals));
    *c->candidateCount = 0;
    uint32_t output = 0;
    for (int32_t id = 1; id <= *c->highestBuilding; ++id) {
        const BuildingTypeRecord *b = &c->buildings[id];
        if (b->state != BuildingStateInUse || (b->buildingType != Granary && b->buildingType != GranaryUp) ||
            b->hasRoadAccess == 0 || b->distanceFromEntry <= 0) continue;
        const BuildingStorageRecord *s = &c->storages[b->storageId];
        uint32_t total = 0;
        for (int32_t resource = Grain; resource < 9; ++resource) {
            if (s->resourceState[resource] == StorageOrderGet) continue;
            const uint32_t amount = (uint32_t)(int32_t)b->granaryResourceStored[resource];
            total += amount;
            c->resourceTotals[resource] += amount;
        }
        if ((int32_t)total > 100) {
            c->candidates->buildingIds[output] = (uint16_t)id;
            /* Possible native bug: slot98 keeps being overwritten but never
             * contributes to candidateCount. Original behavior retained. */
            if (output < 98) { ++*c->candidateCount; ++output; }
        }
    }
}
