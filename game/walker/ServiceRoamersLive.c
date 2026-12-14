#include "walker/ServiceRoamersLive.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"

enum {    AnimationFrames = 12,
    Directions = 8, LongRoam = 384, ShortRoam = 192 };

static void RoamerWithHomeWalker(const ServiceRoamerLive *c, int16_t roamLength,
    int32_t walkGroup, int32_t secondWalker)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *b = &c->buildings[w->buildingId];
    int32_t direction;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = roamLength;
    if (b->state != BuildingStateInUse || (secondWalker ? b->walkerId2 : b->walkerId) != id)
        w->state = WalkerStateDead;
    w->animationFrame = (uint8_t)(w->animationFrame + 1);
    if (w->animationFrame >= AnimationFrames) w->animationFrame = 0;
    c->roam(c->userData);
    w = &c->walkers[*c->currentWalker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->imageDirection = direction;
    if (w->actionState == WalkerActionDying)
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + c->imageGroups[(walkGroup + 1) * 2];
    else
        w->imageId = c->imageGroups[walkGroup * 2] + w->animationFrame * 8 + direction;
}

static void ServiceRoamer(const ServiceRoamerLive *c, int16_t roamLength,
    int32_t walkGroup)
{
    RoamerWithHomeWalker(c, roamLength, walkGroup, 0);
}

/* The labor seeker is the home building's second walker (native +0x2C). */
void WalkerLaborSeekerActionLive(const ServiceRoamerLive *c)
{ RoamerWithHomeWalker(c, LongRoam, 245, 1); }
void WalkerTeacherActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, LongRoam, 96); }
void WalkerLibrarianActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, LongRoam, 240); }
void WalkerDentistActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, LongRoam, 221); }
void WalkerPhysicianActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, LongRoam, 110); }
void WalkerApothecaryActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, LongRoam, 219); }
void WalkerEmbalmerActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, LongRoam, 234); }
void WalkerMissionaryActionLive(const ServiceRoamerLive *c)
{ ServiceRoamer(c, ShortRoam, 245); }

void WalkerStaticImageActionLive(const StaticImageLive *c)
{
    c->walkers[*c->currentWalker].imageId = *c->image;
}
