#pragma once

#include "map/RoutingSearch.h"

typedef struct AccessRepairMap {
    RoutingSearchState *routing;
    uint32_t *terrain;              /* 0x00AF598C */
    uint8_t *edges;                 /* 0x00B67D1C */
    uint8_t *footprints;            /* 0x00B285CC */
} AccessRepairMap;

/* Native00517A40/00517C20. Routing arrays include the native border cells. */
uint8_t MapRoutingCitizenAccess(RoutingSearchState *state,
    int32_t x, int32_t y, int32_t targetX, int32_t targetY);
uint32_t MapRoutingClearFirstBlocker(AccessRepairMap *map,
    int32_t x, int32_t y, int32_t targetX, int32_t targetY);
