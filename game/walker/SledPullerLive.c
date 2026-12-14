#include "walker/SledPullerLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,leadingWalkerId)==0x68 && offsetof(WalkerQueryRecord,resourceId)==0x0b,
    "sled puller fields");

enum { LeaderSled = 0x55, LeaderOverseer = 0x60, SledWaiting = 6, SledUnloading = 0x1d,
    };

static int32_t SledLeaderKeepsPuller(const WalkerQueryRecord *leader)
{
    if (leader->type == LeaderSled) {
        switch (leader->actionState) {
        case LaborerActionHaulingToPyramid: case LaborerActionWaitingForTeam:
        case LaborerActionWaitingForMason: case LaborerActionOnPyramidRamp:
        case LaborerActionTravellingOnPyramid: case LaborerActionHaulingToSunTemple:
        case LaborerActionHaulingToCaesareum: case LaborerActionHaulingToLighthouse:
        case LaborerActionHaulingToLibrary: case LaborerActionHaulingToMausoleum:
        case LaborerActionResting: case WalkerActionWaitingForFerry: case WalkerActionOnFerry:
            return 1;
        default:
            return 0;
        }
    }
    return leader->type == LeaderOverseer && leader->actionState == SledActionFollowing;
}

void WalkerSledPullerActionLive(const SledPullerLive *c)
{
    int32_t position = 0, sled, id, direction;
    WalkerQueryRecord *w, *s;
    sled = c->sledOfPuller(c->userData, *c->currentWalker, &position);
    id = *c->currentWalker;
    w = &c->walkers[id];
    if (w->actionState == SledActionFollowing) {
        int32_t leader;
        w->isGhost = 0;
        w->useCrossCountry = 0;
        leader = w->leadingWalkerId;
        if (SledLeaderKeepsPuller(&c->walkers[leader])) {
            s = &c->walkers[sled];
            if (s->actionState != SledWaiting) {
                int32_t gap = 7;
                if (s->actionState == SledUnloading) {
                    gap = position * 7 - s->waitTicks;
                    if (gap < 1) gap = 1;
                    else if (gap > 7) gap = 7;
                }
                c->followClosely(c->userData, id, leader, 1, gap);
                id = *c->currentWalker;
            }
            goto image;
        }
    }
    w->state = WalkerStateDead;
image:
    if (c->walkers[sled].actionState == SledWaiting) c->walkers[id].isGhost = 1;
    w = &c->walkers[id];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += 8;
    w->imageId = (w->resourceId ? *c->pullImage : *c->walkImage) + w->animationFrame * 8 + direction;
}
