#pragma once

#include "population/AgeCounts.h"
#include "walker/Create.h"
#include <stddef.h>

/* Actual shared city bank EA1870, not a detached population snapshot. */
typedef struct DisplacedPopulationCity {
    uint8_t reserved0000[0x24];
    int32_t population;
    uint8_t reserved0028[0x25c4-0x28];
    int16_t peopleAtAge[100];
    uint8_t reserved268c[0x26f8-0x268c];
    int32_t displacedPopulation;
    uint8_t reserved26fc[0x469c-0x26fc];
    int32_t highestPopulation;
    uint8_t reserved46a0[0x49d8-0x46a0];
} DisplacedPopulationCity;

_Static_assert(sizeof(DisplacedPopulationCity)==0x49d8 &&
    offsetof(DisplacedPopulationCity,population)==0x24 &&
    offsetof(DisplacedPopulationCity,peopleAtAge)==0x25c4 &&
    offsetof(DisplacedPopulationCity,displacedPopulation)==0x26f8 &&
    offsetof(DisplacedPopulationCity,highestPopulation)==0x469c,
    "native population city fields");

typedef struct DisplacedPopulationContext {
    WalkerCreateContext *walkerCreate;
    DisplacedPopulationCity *cities; /* 0x00EA1870 */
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
