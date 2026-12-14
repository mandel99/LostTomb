#pragma once
#include "walker/RecordQueries.h"
typedef struct WalkerRouteDirectionContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *slotWalkers; /* 0x00D04E58 */
    const uint8_t *routeBytes; /* 0x00C8AD38, 500 bytes per slot */
} WalkerRouteDirectionContext;
void WalkerUpdateRouteDirection(const WalkerRouteDirectionContext *c,int32_t walkerId); /* 0x004B33D0 */
