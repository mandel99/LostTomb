#include "walker/TargetSearchLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include <string.h>
#include <stddef.h>
#include "walker/WalkerStateIds.h"
#include "walker/RecordQueries.h"
_Static_assert(offsetof(WalkerRecord, type) == 0xa, "type");
_Static_assert(offsetof(WalkerRecord, state) == 0xe, "state");
_Static_assert(offsetof(WalkerRecord, actionState) == 0x38, "action");
_Static_assert(offsetof(WalkerRecord, hunterPreyId) == 0x5e, "target");
_Static_assert(sizeof(WalkerRecord) == 0x184, "walker stride");
/* 0x004EC990 */
void WalkerSearchTarget(const WalkerTargetSearchContext *c, int32_t id)
{
    WalkerRecord *w = &c->walkers[id];
    int32_t foundX, foundY = id, target;
    uint32_t distance;
    int32_t index;
    if ((uint8_t)WalkerTypeIsDangerousAnimal(w->type) == 0 ||
        w->state == WalkerStateUnused || w->actionState == AnimalActionKilled || w->actionState == WalkerActionDying) return;
    index = *c->scenarioIndex + (int32_t)(*c->scenarioMode & 0xffu) * 2;
    memcpy(&distance, c->rangeTable + index * AnimalTerrainRowBytes, sizeof(distance));
    target = MapSpiralCallbackSearch(c->search, w->x, w->y,
        &foundX, &foundY, (int32_t)(distance << 1), (uint32_t)id, c->targetPredicate);
    if (target != 0) {
        w->destinationX = c->walkers[target].x;
        w->destinationY = c->walkers[target].y;
        w->hunterPreyId = (int16_t)target;
    } else c->fallback(id);
}
