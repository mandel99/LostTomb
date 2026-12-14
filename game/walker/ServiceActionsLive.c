/* Service walkers that roam around their own building. */
#include "walker/ServiceActionsLive.h"
#include "walker/WalkerMotionIds.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"

_Static_assert(offsetof(BuildingTypeRecord, walkerId) == 0x2a &&
    offsetof(BuildingTypeRecord, walkerId2) == 0x2c, "native owner slots");

typedef struct ServiceWalker {
    uint8_t type, secondOwner;
    int16_t roamLength, walkGroup, corpseGroup;
} ServiceWalker;

/* Image groups: 0x00F55BB4 + 8 * group, from the native operands. */
static const ServiceWalker services[] = {
    {5, 1, 0x180, 245, 246},   /* labor seeker, owner slot +0x2C */
    {29, 0, 0x180, 96, 97},    /* teacher */
    {30, 0, 0x180, 240, 241},  /* librarian */
    {31, 0, 0x180, 221, 222},  /* dentist */
    {32, 0, 0x180, 110, 111},  /* physician */
    {33, 0, 0x180, 219, 220},  /* apothecary */
    {34, 0, 0x180, 234, 235},  /* embalmer */
    {64, 0, 0xc0, 245, 246},   /* missionary */
    {87, 0, 0x180, 98, 99}     /* water carrier */
};

/* Native 0x005D048C, read from the pinned EXE. */
static const uint8_t corpseOffsets[64] = {
    0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};

void WalkerServiceAction(const ServiceActionContext *c)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const BuildingTypeRecord *home = &c->buildings[w->buildingId];
    const ServiceWalker *s = NULL;
    int32_t direction;

    for (size_t i = 0; i < sizeof services / sizeof services[0]; ++i) {
        if (services[i].type == w->type) s = &services[i];
    }
    if (s == NULL) return;
    w->terrainUsage = TerrainUsageRoads;
    w->useCrossCountry = 0;
    w->maxRoamLength = s->roamLength;
    if (home->state != BuildingStateInUse || (s->secondOwner ? home->walkerId2 : home->walkerId) != id)
        w->state = WalkerStateDead;
    w->animationFrame = (uint8_t)(w->animationFrame + 1u);
    if (w->animationFrame >= 12) w->animationFrame = 0;
    c->roam(c->user);
    id = *c->currentWalker;
    w = &c->walkers[id];
    direction = (int32_t)(int8_t)w->direction - *c->viewOrientation;
    if (direction < 0) direction += 8;
    *c->imageDirection = direction;
    if (w->actionState == WalkerActionDying) {
        w->imageId = c->imageGroups[s->corpseGroup][0] +
            corpseOffsets[(w->waitTicks / 2) & 63];
    } else {
        w->imageId = c->imageGroups[s->walkGroup][0] +
            (int32_t)w->animationFrame * 8 + direction;
    }
}
