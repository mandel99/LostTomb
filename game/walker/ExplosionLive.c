#include "walker/ExplosionLive.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord,useCrossCountry)==0x0c &&
    offsetof(WalkerQueryRecord,state)==0x0e &&
    offsetof(WalkerQueryRecord,progressOnTile)==0x39 &&
    offsetof(WalkerQueryRecord,crossCountrySetup.reserved059)==0x59 &&
    offsetof(WalkerQueryRecord,transportOrder15c)==0x15c,
    "explosion walker fields");

enum {
    LargeCloudGroup = 0x24d, LargeCloudFrames = 20,
    SmallCloudGroup = 0x246, SmallCloudFrames = 15, SmallCloudTicks = 3,
    };

/* Complete C translation of Pharaoh.exe 0x0048C200. */
void WalkerExplosionActionLive(const ExplosionLive *c)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    int32_t group, frames, ticks;
    w->useCrossCountry = 1;
    if (w->transportOrder15c != 0) {
        group = LargeCloudGroup;
        frames = LargeCloudFrames;
        ticks = (id & 1) + 1;
    } else {
        group = SmallCloudGroup;
        frames = SmallCloudFrames;
        ticks = SmallCloudTicks;
    }
    w->progressOnTile = (int8_t)(w->progressOnTile + 1);
    if (w->progressOnTile >= ticks * frames) w->state = WalkerStateDead;
    (void)c->moveCrossCountry(c->userData, id, w->crossCountrySetup.reserved059);
    id = *c->currentWalker;
    w = &c->walkers[id];
    w->imageId = w->progressOnTile / ticks + c->imageGroups[group * 2];
}
