#pragma once

#include "building/TypeQueries.h"
#include "monuments/MonumentWorkSpots.h"
#include "monuments/SphinxWork.h"

#include <stdint.h>
#include "building/BuildingRecord.h"

enum {
    RoyalTombLaborerTableCount = 25,
    RoyalTombLaborerRowsPerTable = 3,
    RoyalTombLaborerEntryCount = 75,
    RoyalTombLaborerChamberKindCount = 30
};


/* Native 0x00420350 ignores its first two scalar arguments. currentStage is the
   signed WORD selected from the current player's record. Entries retain the
   native 22-row order; buildings and walkers retain their native ID indexing. */
int32_t SphinxFindWorkForWalker(
    const SphinxWorkEntry entries[SphinxWorkSpotCount],
    int16_t currentStage,
    const BuildingRecord buildings[BuildingRecordCount],
    WalkerRecord walkers[WalkerRecordCount],
    int32_t walkerId);

/* Native 0x00422A90 reads the complete 75-entry table, grouped in 25 tables of 3.
   Its descriptor stages must retain the pinned domain 1..3. No spot is claimed
   and no destination is changed; the full result is buildingId or zero. */
int32_t RoyalTombPartFindSpot(
    const BuildingRecord buildings[BuildingRecordCount],
    const WalkerRecord walkers[WalkerRecordCount],
    const MonumentWorkEntry entries[
        RoyalTombLaborerEntryCount],
    int32_t buildingId, int32_t walkerId);
