#pragma once

#include "building/TypeQueries.h"
#include "monuments/MonumentWorkSpots.h"
#include "monuments/SphinxWork.h"

#include <stdint.h>

enum {
    RoyalTombLaborerTableCount = 25,
    RoyalTombLaborerRowsPerTable = 3,
    RoyalTombLaborerEntryCount = 75,
    RoyalTombLaborerChamberKindCount = 30
};

/* Native royal-tomb building overlay. The availability field is a DWORD,
   including when its low byte is zero. The four work counters begin at 0x84;
   the pinned work descriptors select stages 1, 2, 3 only. */
typedef struct RoyalTombLaborerRecord {
    uint8_t reserved000[0x60];
    int32_t stage;
    int32_t canTakeWorkers;
    int32_t chamberKind;
    uint8_t reserved06c[0x84 - 0x6c];
    int32_t remainingWork[4];
    uint8_t reserved094[BuildingRecordSize - 0x94];
} RoyalTombLaborerRecord;

/* Native 0x00420350 ignores its first two scalar arguments. currentStage is the
   signed WORD selected from the current player's record. Entries retain the
   native 22-row order; buildings and walkers retain their native ID indexing. */
int32_t SphinxFindWorkForWalker(
    const SphinxWorkEntry entries[SphinxWorkSpotCount],
    int16_t currentStage,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId);

/* Native 0x00422A90 reads the complete 75-entry table, grouped in 25 tables of 3.
   Its descriptor stages must retain the pinned domain 1..3. No spot is claimed
   and no destination is changed; the full result is buildingId or zero. */
int32_t RoyalTombPartFindSpot(
    const RoyalTombLaborerRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const MonumentWorkEntry entries[
        RoyalTombLaborerEntryCount],
    int32_t buildingId, int32_t walkerId);
