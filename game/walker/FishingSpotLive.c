#include "walker/FishingSpotLive.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerQueryRecord,fishingRestTicks)==0x92 && offsetof(WalkerQueryRecord,isBoat)==0x76,
    "fishing spot walker fields");

enum { FishingSpotFrames = 24, FishingSpotBaseRest = 25 };

void WalkerFishingSpotActionLive(const FishingSpotLive *c)
{
    WalkerQueryRecord *w = &c->walkers[*c->currentWalker];
    w->isGhost = 0;
    w->isBoat = 1;
    w->cartImageId = 0;
    if (w->animationFrame >= FishingSpotFrames) {
        w->animationFrame = FishingSpotFrames;
        ++w->waitTicks;
        if (w->waitTicks >= w->fishingRestTicks + FishingSpotBaseRest) {
            w->waitTicks = 0;
            w->animationFrame = 0;
        }
    } else {
        ++w->animationFrame;
        RandomGeneratorAdvance(&c->random);
        w->fishingRestTicks = (uint8_t)((int32_t)CrtRandomNext(c->crtRandom) % 100);
    }
    w->imageId = *c->spotImage + w->animationFrame;
}
