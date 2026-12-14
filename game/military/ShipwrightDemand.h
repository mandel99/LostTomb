#pragma once

#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

#include <stdint.h>

/* Pharaoh.exe 0x00460FB0 over the native building pool (0x007999D8) and
 * walker pool (0x00BCD5F8). Clears a wharf's stale boat id in place. The
 * native result is AL only. */
uint8_t ShipwrightBoatNeeded(
    BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t *walkerType);
