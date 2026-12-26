#include "walker/EntertainerLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerStateIds.h"
#include "core/OriginalBugFixes.h"

enum {  CartGroup = 116 /* 0x00F55F54 */ };

static WalkerRecord *Current(const EntertainerLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* Native jump table 0x004913A4: walk and death image groups by walker type. */
static void ImageGroups(uint8_t type, int32_t *walk, int32_t *death)
{
    switch (type) {
    case Juggler: *walk = 0xa9; *death = 0xaa; break;
    case Musician: *walk = 0xe6; *death = 0xe7; break;
    case Dancer: *walk = 0xa7; *death = 0xa8; break;
    case Zookeeper: *walk = 0x2a7; *death = 0x2a8; break;
    default: *walk = 0xab; *death = 0xac; break;
    }
}

static void SetDead(const EntertainerLive *c)
{
    Current(c)->state = WalkerStateDead;
}

/* Cross country to the road tile the last road search found. */
static void LeaveHome(const EntertainerLive *c)
{
    WalkerRecord *w = Current(c);
    const int16_t y = (int16_t)*c->resultY;
    w->actionState = EntertainerActionCrossing;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = y;
    c->crossCountrySetup(c->userData, *c->currentWalker, w->crossCountryX,
        w->crossCountryY, w->destinationX * 15, y * 15, 0);
    Current(c)->roamLength = 0;
}

static void GoToVenue(const EntertainerLive *c)
{
    WalkerRecord *w;
    const int32_t venue = c->findVenue(c->userData, *c->currentWalker);
    if (venue == 0) {
        SetDead(c);
        return;
    }
    if (c->roadWithin(c->userData, c->buildings[venue].x, c->buildings[venue].y,
            c->buildings[venue].size, 2) == 0) {
        SetDead(c);
        return;
    }
    w = Current(c);
    w->entertainmentBuildingId = (int16_t)venue;
    w->actionState = EntertainerActionGoingToVenue;
    w->destinationX = (int16_t)*c->resultX;
    w->destinationY = (int16_t)*c->resultY;
    w->roamLength = 0;
}

void WalkerEntertainerActionLive(const EntertainerLive *c)
{
    WalkerRecord *w = Current(c);
    const int32_t speed = c->walkerTypes[w->type].speed;
    const BuildingRecord *home = &c->buildings[w->buildingId];
    int32_t direction, walk, death;

    w->cartImageId = c->imageGroups[CartGroup][0];
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = 0x200;
    if (++w->animationFrame >= 12) w->animationFrame = 0;

    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->userData, *c->currentWalker);
        w = Current(c);
        if (++w->animationFrame >= 32) w->animationFrame = 0;
        break;
    case WalkerActionDying:
        c->corpseTick(c->userData, *c->currentWalker);
        break;
    case EntertainerActionAtHome:
        w->isGhost = 1;
        w->animationFrame = 0;
        w->attackTimer = 0;
        if (--w->waitTicks > 0) break;
        if (OriginalBugFixes && c->homeRoad != NULL) {
            /* Fix of an original game bug: leave by the road access of the home,
               not by the first road within two tiles of it. */
            if (c->homeRoad(c->userData, home->x, home->y, home->size, 2) == 0)
                SetDead(c);
            else
                LeaveHome(c);
        } else if (c->roadWithin(c->userData, home->roadAccessX, home->roadAccessY, home->size,
                2) == 0)
            SetDead(c);
        else
            LeaveHome(c);
        break;
    case EntertainerActionCrossing:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (c->crossCountryAdvance(c->userData, *c->currentWalker, 1) == 1) GoToVenue(c);
        Current(c)->isGhost = 1;
        break;
    case EntertainerActionGoingToVenue:
        w->isGhost = 0;
        if (++w->roamLength >= 0xc80) w->state = WalkerStateDead;
        c->moveTicks(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionArrived) {
            c->updateShowDays(c->userData, *c->currentWalker);
            SetDead(c);
        } else if (w->direction == WalkerDirectionReroute) {
            c->removeRoute(c->userData, *c->currentWalker);
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        }
        break;
    case EntertainerActionRoaming:
        w->isGhost = 0;
        if (++w->roamLength >= w->maxRoamLength) {
            /* Fix of an original game bug: return to the road access of the home. */
            if ((OriginalBugFixes && c->homeRoad != NULL ?
                    c->homeRoad(c->userData, home->x, home->y, home->size, 2) :
                    c->roadWithin(c->userData, home->x, home->y, home->size, 2)) == 0) {
                SetDead(c);
            } else {
                w = Current(c);
                w->actionState = EntertainerActionReturning;
                w->destinationX = (int16_t)*c->resultX;
                w->destinationY = (int16_t)*c->resultY;
            }
        }
        c->roamTicks(c->userData, *c->currentWalker, 1);
        break;
    case EntertainerActionReturning:
        c->moveTicks(c->userData, *c->currentWalker, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost || w->direction == WalkerDirectionArrived) w->state = WalkerStateDead;
        break;
    case EntertainerActionWaitingForFerry:
        w->isGhost = 1;
        if (++w->waitTicks > 100) {
            w->waitTicks = 0;
            if (!c->queuedForFerry(c->userData, *c->currentWalker))
                Current(c)->actionState = EntertainerActionAtHome;
        }
        break;
    case EntertainerActionStanding:
        w->animationFrame = 0;
        break;
    default:
        w->actionState = EntertainerActionAtHome;
        break;
    }

    w = Current(c);
    direction = (int8_t)w->direction < 8 ? (int8_t)w->direction : (int8_t)w->previousDirection;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) {
        direction += 8;
        *c->imageDirection = direction;
    }
    ImageGroups(w->type, &walk, &death);
    if (w->actionState == WalkerActionDying)
        w->imageId = c->imageGroups[death][0] + (w->waitTicks >= 8 ? 7 : w->waitTicks);
    else
        w->imageId = c->imageGroups[walk][0] + w->animationFrame * 8 + direction;
}
