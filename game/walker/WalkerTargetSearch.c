/* Nearest targetable walker within a missile range. */
#include "walker/WalkerTargetSearch.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerTypeIds.h"

enum { WalkerRecords = 2000,  Action4 = 4, };

static int32_t Difference(int32_t a, int32_t b)
{
    return a > b ? a - b : a < b ? b - a : 0;
}

int32_t WalkerFindNearestEnemyWarshipInRange(const WalkerTargetSearchContext *c,
    int32_t x, int32_t y, int32_t maxDistance)
{
    int32_t best = 0;

    *c->nearestDistance = maxDistance;
    for (int32_t id = 1; id < WalkerRecords; ++id) {
        const WalkerRecord *w = &c->walkers[id];
        int32_t dx, dy, distance;

        if (w->state != WalkerStateAlive || w->actionState == Action4 || w->type != EnemyWarship) {
            continue;
        }
        dx = Difference(x, w->x);
        *c->distanceX = dx;
        dy = Difference(y, w->y);
        *c->distanceY = dy;
        distance = dx < dy ? dy : dx;
        if (distance < *c->nearestDistance &&
                WalkerProjectilePathClear(c->path, x, y, w->x, w->y) != 0) {
            *c->nearestDistance = distance;
            best = id;
        }
    }
    if (best == 0) {
        return 0;
    }
    *c->resultY = c->walkers[best].y;
    *c->resultX = c->walkers[best].x;
    return best;
}
