#include "walker/TargetFromWalker.h"
/* 0x004BCD60 */
int32_t WalkerFindNearestType5dFromWalker(const WalkerTargetSearchContext *c,
    int32_t walkerId, int32_t maxDistance)
{
    const WalkerQueryRecord *w = &c->walkers[walkerId];
    return WalkerFindNearestType5dInRange(c, w->x, w->y, maxDistance);
}
