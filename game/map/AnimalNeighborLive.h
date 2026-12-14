#pragma once
#include "map/AnimalRouting.h"
typedef struct AnimalNeighborLive {
    const AnimalRoutingContext *routing;
    void (*divideFault)(void);
} AnimalNeighborLive;
/* Direct native caller 004EB43E tests AL only. */
uint8_t MapAnimalNeighborLive(const AnimalNeighborLive *,int32_t,int32_t,int32_t,int32_t,int32_t *,int32_t *); /* 0x004EABF0 */
