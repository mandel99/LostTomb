#include "walker/TargetFromWalker.h"
/* 0x004BCD60 */
int32_t WalkerFindNearestEnemyWarshipFromWalker(const WalkerTargetSearchContext *c,
    int32_t walkerId, int32_t maxDistance)
{
    const WalkerRecord *w = &c->walkers[walkerId];
    return WalkerFindNearestEnemyWarshipInRange(c, w->x, w->y, maxDistance);
}
