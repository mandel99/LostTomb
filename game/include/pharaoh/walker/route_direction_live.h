#ifndef PHARAOH_WALKER_ROUTE_DIRECTION_LIVE_H
#define PHARAOH_WALKER_ROUTE_DIRECTION_LIVE_H
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohWalkerRouteDirectionContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *slot_walkers; /* 0x00D04E58 */
    const uint8_t *route_bytes; /* 0x00C8AD38, 500 bytes per slot */
} PharaohWalkerRouteDirectionContext;
void pharaoh_walker_update_route_direction(const PharaohWalkerRouteDirectionContext *c,int32_t walker_id); /* 0x004B33D0 */
#endif
