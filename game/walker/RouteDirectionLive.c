#include "walker/RouteDirectionLive.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainQueries.h"
void WalkerUpdateRouteDirection(const WalkerRouteDirectionContext *c,int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    const int16_t slot = w->slotLinkId;
    if (slot <= 0) {
        const uint8_t d = (uint8_t)MapGeneralDirection(w->x,w->y,w->destinationX,w->destinationY);
        w->direction = d;
        if (d != 8) w->direction = WalkerDirectionLost;
        return;
    }
    const int16_t progress = w->routeProgress;
    if (progress >= w->routeLength) {
        WalkerDetachSlotLink(c->walkers,c->slotWalkers,walkerId);
        w->direction = WalkerDirectionArrived;
        return;
    }
    w->direction = c->routeBytes[(int32_t)slot * 500 + progress];
}
