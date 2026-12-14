#include "platform/WindowsShipTargets.h"
#include "walker/TargetFromWalker.h"

int32_t WindowsShipNearestEnemy(const WalkerRecord *walkers,
    const ProjectilePathContext *path, int32_t *nearestDistance, int32_t *distanceX,
    int32_t *distanceY, int32_t *resultX, int32_t *resultY, int32_t walker,
    int32_t maxDistance)
{
    const WalkerTargetSearchContext c = {.walkers = walkers, .path = path,
        .nearestDistance = nearestDistance, .distanceX = distanceX,
        .distanceY = distanceY, .resultX = resultX, .resultY = resultY};
    return WalkerFindNearestEnemyWarshipFromWalker(&c, walker, maxDistance); /* 0x004BCD60 */
}
