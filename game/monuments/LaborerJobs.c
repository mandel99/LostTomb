#include "monuments/LaborerJobs.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(RoyalTombLaborerRecord) ==
    BuildingRecordSize &&
    offsetof(RoyalTombLaborerRecord, stage) == 0x60 &&
    offsetof(RoyalTombLaborerRecord, canTakeWorkers) == 0x64 &&
    offsetof(RoyalTombLaborerRecord, chamberKind) == 0x68 &&
    offsetof(RoyalTombLaborerRecord, remainingWork) == 0x84,
    "Native royal-tomb work query offsets");
_Static_assert(offsetof(MonumentSpotAnimation, workRemaining) == 0x0c &&
    offsetof(MonumentSpotAnimation, walkerId) == 0x12,
    "Native monument work-object offsets");
_Static_assert(offsetof(BuildingTypeRecord, state) == 0x00 &&
    offsetof(BuildingTypeRecord, gridOffset) == 0x0c &&
    offsetof(BuildingTypeRecord, buildingType) == 0x10 &&
    offsetof(BuildingTypeRecord, roadAccessX) == 0x26 &&
    offsetof(BuildingTypeRecord, roadAccessY) == 0x28,
    "Native Sphinx destination-source offsets");
_Static_assert(offsetof(WalkerQueryRecord, type) == 0x0a &&
    offsetof(WalkerQueryRecord, destinationX) == 0x24 &&
    offsetof(WalkerQueryRecord, destinationY) == 0x26 &&
    offsetof(WalkerQueryRecord, destinationGridOffset) == 0x28 &&
    offsetof(WalkerQueryRecord, routeProgress) == 0x3c,
    "Native Sphinx destination-write offsets");

/* Complete leaf C owner of native 0x00420350. Reuses the ordinary C loop from
   runtime/CarpenterJobs.c, qualified against all 69 pinned native instructions.
   The work scan does not reserve the free spot. */
int32_t SphinxFindWorkForWalker(
    const SphinxWorkEntry entries[SphinxWorkSpotCount],
    int16_t currentStage,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId)
{
    WalkerQueryRecord *walker = &walkers[walkerId];
    int32_t index;
    int32_t buildingId;

    for (index = 0; index < SphinxWorkSpotCount; ++index) {
        const SphinxWorkEntry *entry = &entries[index];
        if (entry->spot->walkerId == 0 &&
            entry->stage == (int32_t)currentStage &&
            entry->walkerType == (int32_t)walker->type &&
            entry->spot->workRemaining > 0) {
            break;
        }
    }
    if (index == SphinxWorkSpotCount) return 0;

    /* Native type-pointer interval 799AF0..89B6E8 selects IDs 1..3999. */
    for (buildingId = 1; buildingId < BuildingRecordCount;
        ++buildingId) {
        const BuildingTypeRecord *building = &buildings[buildingId];
        if (building->state == BuildingStateInUse && building->buildingType == Sphinx) {
            int16_t destinationY;
            int32_t destinationGridOffset;

            walker->destinationX = building->roadAccessX;
            destinationY = building->roadAccessY;
            destinationGridOffset = building->gridOffset;
            walker->destinationY = destinationY;
            walker->destinationGridOffset = destinationGridOffset;
            walker->routeProgress = 0;
            return buildingId;
        }
    }
    return 0;
}

/* The native jump table at 423374 selects three-row descriptors beginning at
   5BE508 + table*48. This is the existing royal-tomb chamber-kind rule, checked
   against the pinned executable's complete 30-entry jump table. */
static const int8_t royalTombChamberWorkTable[
    RoyalTombLaborerChamberKindCount] = {
     5,  0,  1,  2, 12, 13,  6, 14, 15,  7,
     8, 19, 16, 20, 21,  3,  4, -1, -1,  9,
    10, 11, 17, 18, 22, 23, 24, -1, -1,  0
};

/* Complete leaf C owner of native 0x00422A90. The ordinary C chamber dispatch
   and work predicate from MonumentManagerRoyalTombLogical.c replace the live
   IL wrapper. All 25 native branches have the same three-row search. */
int32_t RoyalTombPartFindSpot(
    const RoyalTombLaborerRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const MonumentWorkEntry entries[
        RoyalTombLaborerEntryCount],
    int32_t buildingId, int32_t walkerId)
{
    const RoyalTombLaborerRecord *building = &buildings[buildingId];
    int32_t stage = building->stage;
    int32_t table;
    int32_t index;

    if (building->canTakeWorkers == 0) return 0;
    if ((uint32_t)building->chamberKind >=
        RoyalTombLaborerChamberKindCount) return 0;
    table = royalTombChamberWorkTable[building->chamberKind];
    if (table < 0) return 0;

    for (index = 0; index < RoyalTombLaborerRowsPerTable; ++index) {
        const MonumentWorkEntry *entry = &entries[
            table * RoyalTombLaborerRowsPerTable + index];
        if (entry->spot->walkerId == 0 && entry->stage == stage &&
            entry->walkerType == (int32_t)walkers[walkerId].type &&
            building->remainingWork[stage - 1] > 0) {
            return buildingId;
        }
    }
    return 0;
}
