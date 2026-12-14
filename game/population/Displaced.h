#pragma once

#include "population/AgeCounts.h"
#include "walker/Create.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"



typedef struct DisplacedPopulationContext {
    WalkerCreateContext *walkerCreate;
    CityRecord *cities; /* 0x00EA1870 */
    const uint32_t *randomPool; /* 0x00D3B1C8 */
    const int32_t *randomPoolIndex; /* 0x00D3B1C4 */
    const int32_t *mapOrigin;
} DisplacedPopulationContext;

/* Whole00459020. The actor's people field narrows to BYTE; the census uses
 * the original full people/player arguments. Native also writes actor0 when
 * allocation fails. All providers and buffers must belong to the live scene. */
void CitySpawnDisplacedPopulation(
    const DisplacedPopulationContext *,int32_t player,
    int32_t x,int32_t y,int32_t people);
