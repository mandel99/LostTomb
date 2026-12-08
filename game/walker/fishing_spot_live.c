#include "pharaoh/walker/fishing_spot_live.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,fishing_rest_ticks)==0x92 && offsetof(PharaohWalkerQueryRecord,is_boat)==0x76,
    "fishing spot walker fields");

enum { FishingSpotFrames = 24, FishingSpotBaseRest = 25 };

void pharaoh_walker_fishing_spot_action_live(const PharaohFishingSpotLive *c)
{
    PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    w->is_ghost = 0;
    w->is_boat = 1;
    w->cart_image_id = 0;
    if (w->animation_frame >= FishingSpotFrames) {
        w->animation_frame = FishingSpotFrames;
        ++w->wait_ticks;
        if (w->wait_ticks >= w->fishing_rest_ticks + FishingSpotBaseRest) {
            w->wait_ticks = 0;
            w->animation_frame = 0;
        }
    } else {
        ++w->animation_frame;
        pharaoh_random_generator_advance(&c->random);
        w->fishing_rest_ticks = (uint8_t)((int32_t)pharaoh_crt_random_next(c->crt_random) % 100);
    }
    w->image_id = *c->spot_image + w->animation_frame;
}
