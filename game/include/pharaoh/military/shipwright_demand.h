#ifndef PHARAOH_MILITARY_SHIPWRIGHT_DEMAND_H
#define PHARAOH_MILITARY_SHIPWRIGHT_DEMAND_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

#include <stdint.h>

/* Pharaoh.exe 0x00460FB0 over the native building pool (0x007999D8) and
 * walker pool (0x00BCD5F8). Clears a wharf's stale boat id in place. The
 * native result is AL only. */
uint8_t pharaoh_shipwright_boat_needed(
    PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t *walker_type);

#endif
