#pragma once

#include "walker/RecordQueries.h"
#include "military/FormationRecord.h"

/* Native 004D32F0: repairs all 1999 records, including inactive ones.
 * This does not allocate new names or increment the saved name counters. */
void SavedWalkerNamesRepair(WalkerRecord walkers[2000],
    const BuildingRecord *buildings,
    const FormationRecord *formations,
    WalkerNameCounters *counters);
