#include "walker/SledLive.h"
#include "walker/WalkerActionIds.h"
#include "commerce/ResourceIds.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,monumentFromPosition)==0x4c && offsetof(WalkerQueryRecord,monumentToPosition)==0x50 &&
    offsetof(WalkerQueryRecord,monumentAction120)==0x120 && offsetof(WalkerQueryRecord,resourceId)==0x0b,"sled fields");

enum { LeaderSled = 0x55, LeaderOverseer = 0x60, SledWaiting = 6, SledUnloading = 0x1d,
    };

static int32_t SledLeaderKeepsSled(const WalkerQueryRecord *leader)
{
    if (leader->type == LeaderSled) {
        switch (leader->actionState) {
        case LaborerActionHaulingToPyramid: case LaborerActionWaitingForTeam:
        case LaborerActionWaitingForMason: case LaborerActionOnPyramidRamp:
        case LaborerActionTravellingOnPyramid: case LaborerActionHaulingToSunTemple:
        case LaborerActionHaulingToCaesareum: case LaborerActionHaulingToLighthouse:
        case LaborerActionHaulingToLibrary: case LaborerActionHaulingToMausoleum:
        case LaborerActionResting: case LaborerActionHaulingToTomb:
        case WalkerActionWaitingForFerry: case WalkerActionOnFerry:
            return 1;
        default:
            return 0;
        }
    }
    return leader->type == LeaderOverseer && leader->actionState == SledActionFollowing;
}

static int32_t SledImageGroup(const WalkerQueryRecord *w)
{
    int32_t moving = w->monumentAction120 != 0 && w->monumentFromPosition < w->monumentToPosition;
    switch (w->resourceId) {
    case PlainStone: return moving ? 0xd5 : 0xce;
    case Limestone: return moving ? 0xd6 : 0xcf;
    case Granite: return moving ? 0xd7 : 0xd0;
    case Copper: return moving ? 0xda : 0x2ae;
    case Sandstone: return moving ? 0xd9 : 0xd2;
    case Lamps: return moving ? 0xda : 0x2ba;
    case Marble: return moving ? 0xd8 : 0xd1;
    default: return moving ? 0xda : 0xd3;
    }
}

void WalkerSledActionLive(const SledLive *c)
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
        if (SledLeaderKeepsSled(&c->walkers[leader])) {
            s = &c->walkers[sled];
            if (s->actionState != SledWaiting) {
                int32_t gap = 12;
                if (s->actionState == SledUnloading) {
                    gap = position * 7 - s->waitTicks + 5;
                    if (gap < 1) gap = 1;
                    else if (gap > 12) gap = 12;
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
    w->imageId = c->imageGroups[SledImageGroup(w) * 2] + direction;
}
