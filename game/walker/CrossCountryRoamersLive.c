#include "walker/CrossCountryRoamersLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/TerrainUsageIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "core/OriginalBugFixes.h"

typedef struct RoamerKind {
    int16_t maxRoam;
    int32_t walkGroup;
    int returnToRoadAccess; /* the architect heads for the stored road tile */
    int resetWait;            /* the architect also clears the wait on an unknown action */
} RoamerKind;

static WalkerRecord *Current(const CrossCountryRoamerLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* Cross country to (x, y) from the walker's own cross-country position. */
static void HeadFor(const CrossCountryRoamerLive *c, int16_t x, int16_t y)
{
    WalkerRecord *w = Current(c);
    w->actionState = CrossCountryRoamerActionCrossing;
    w->destinationX = x;
    w->destinationY = y;
    c->crossCountrySetup(c->userData, *c->currentWalker, w->crossCountryX,
        w->crossCountryY, w->destinationX * 15, y * 15, 0);
    Current(c)->roamLength = 0;
}

static void CrossCountryRoamer(const CrossCountryRoamerLive *c, const RoamerKind *k)
{
    WalkerRecord *w = Current(c);
    const int32_t speed = c->walkerTypes[w->type].speed;
    const int32_t homeId = w->buildingId;
    const BuildingRecord *home = &c->buildings[homeId];
    int32_t direction;

    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = k->maxRoam;
    if (home->state != BuildingStateInUse || home->walkerId != *c->currentWalker) w->state = WalkerStateDead;
    if (++w->animationFrame >= 12) w->animationFrame = 0;

    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, *c->currentWalker);
        break;
    case CrossCountryRoamerActionAtHome:
        w->isGhost = 1;
        w->animationFrame = 0;
        if (--w->waitTicks > 0) break;
        if (c->roadWithin(c->userData, home->x, home->y, home->size, 2) == 0) {
            Current(c)->state = WalkerStateDead;
        } else if (k->returnToRoadAccess && !OriginalBugFixes) {
            /* Fix of an original game bug: the home road search now finds the
               road access, so the architect heads for the tile it found. */
            HeadFor(c, home->roadAccessX, home->roadAccessY);
        } else {
            HeadFor(c, (int16_t)*c->resultX, (int16_t)*c->resultY);
        }
        break;
    case CrossCountryRoamerActionCrossing:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (c->crossCountryAdvance(c->userData, *c->currentWalker, 1) != 1) break;
        w = Current(c);
        if (c->buildingGrid[w->gridOffset] == homeId) {
            w->state = WalkerStateDead;
        } else {
            w->actionState = CrossCountryRoamerActionRoaming;
            c->patrolTarget(c->userData, *c->currentWalker);
            Current(c)->roamLength = 0;
        }
        break;
    case CrossCountryRoamerActionRoaming:
        w->isGhost = 0;
        if (++w->roamLength >= w->maxRoamLength) {
            if (c->roadWithin(c->userData, home->x, home->y, home->size, 2) == 0) {
                Current(c)->state = WalkerStateDead;
            } else {
                w = Current(c);
                w->actionState = CrossCountryRoamerActionReturning;
                w->destinationX = (int16_t)*c->resultX;
                w->destinationY = (int16_t)*c->resultY;
            }
        }
        c->roamTicks(c->userData, *c->currentWalker, 1);
        break;
    case CrossCountryRoamerActionReturning:
        /* Fix of an original game bug: a walker returning home stayed hidden
           after its crossing; it shows unless it climbs a bridge. */
        if (OriginalBugFixes && w->heightAdjustedTicks == 0) w->isGhost = 0;
        c->moveTicks(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->state = WalkerStateDead;
        else if (w->direction == WalkerDirectionArrived) HeadFor(c, home->x, home->y);
        break;
    default:
        w->actionState = CrossCountryRoamerActionAtHome;
        if (k->resetWait) w->waitTicks = 0;
        break;
    }

    w = Current(c);
    direction = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    if (w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + c->imageGroups[k->walkGroup + 1][0];
    else
        w->imageId = c->imageGroups[k->walkGroup][0] + w->animationFrame * 8 + direction;
}

void WalkerTaxCollectorActionLive(const CrossCountryRoamerLive *c)
{
    static const RoamerKind taxCollector = {0x200, 80, 0, 0}; /* 0x00F55E34 */
    CrossCountryRoamer(c, &taxCollector);
}

void WalkerArchitectActionLive(const CrossCountryRoamerLive *c)
{
    static const RoamerKind architect = {0x280, 43, 1, 1}; /* 0x00F55D0C */
    CrossCountryRoamer(c, &architect);
}
