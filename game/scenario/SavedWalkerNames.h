#pragma once

#include "walker/RecordQueries.h"

/* Native 004D32F0: repairs all 1999 records, including inactive ones.
 * This does not allocate new names or increment the saved name counters. */
void SavedWalkerNamesRepair(WalkerQueryRecord walkers[2000],
    const BuildingTypeRecord *buildings,
    const FormationTotalsRecord *formations,
    WalkerNameCounters *counters);
