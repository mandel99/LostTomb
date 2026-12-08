#include "pharaoh/walker/standard_bearer_live.h"
#include <stddef.h>
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord,x)==0x14 &&
    offsetof(PharaohWalkerQueryRecord,cross_country_x)==0x4A &&
    offsetof(PharaohWalkerQueryRecord,formation_id_60)==0x60 &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180, "standard bearer walker fields");
_Static_assert(sizeof(PharaohNativeLegionRecord)==0x90 &&
    offsetof(PharaohNativeLegionRecord,deployment_blocked)==0x03 &&
    offsetof(PharaohNativeLegionRecord,strength_class)==0x04 &&
    offsetof(PharaohNativeLegionRecord,morale)==0x2C &&
    offsetof(PharaohNativeLegionRecord,order_x)==0x32 &&
    offsetof(PharaohNativeLegionRecord,home_x)==0x36 &&
    offsetof(PharaohNativeLegionRecord,layout_active_05a)==0x5A, "standard bearer formation fields");

enum { FlagFrames = 16, MapRowStride = 228, TileSubdivision = 15, TileCentre = 7,
    FollowedWalkerOffset = 0x84, KindInfantry = 12, KindArchers = 13 };

static void place_at_tile(const PharaohStandardBearerLive *c, PharaohWalkerQueryRecord *w,
    int16_t x, int16_t y)
{
    w->x = x;
    w->y = y;
    w->grid_offset = *c->grid_start + w->x + w->y * MapRowStride;
    w->cross_country_x = (int16_t)(w->x * TileSubdivision + TileCentre);
    w->cross_country_y = (int16_t)(w->y * TileSubdivision + TileCentre);
}

void pharaoh_walker_standard_bearer_action_live(const PharaohStandardBearerLive *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohNativeLegionRecord *f = &c->formations[w->formation_id_60];
    int32_t followed;
    int16_t pole;
    w->terrain_usage = 0;
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= FlagFrames) w->animation_frame = 0;
    c->detach_tile(c->user_data, id);
    id = *c->current_walker;
    w = &c->walkers[id];
    memcpy(&followed, (const uint8_t *)f + FollowedWalkerOffset, sizeof followed);
    if (f->deployment_blocked != 0) {
        place_at_tile(c, w, f->home_x, f->home_y);
    } else if (followed != 0) {
        /* Carried by the walker the formation follows: copy its position. */
        const PharaohWalkerQueryRecord *l = &c->walkers[followed];
        w->x = l->x;
        w->y = l->y;
        w->grid_offset = *c->grid_start + w->x + w->y * MapRowStride;
        w->cross_country_x = l->cross_country_x;
        w->cross_country_y = l->cross_country_y;
        w->progress_on_tile = l->progress_on_tile;
        w->direction = l->direction;
    } else {
        place_at_tile(c, w, f->order_x, f->order_y);
    }
    c->attach_tile(c->user_data, id);
    w = &c->walkers[*c->current_walker];
    w->image_id = *c->flag_image - f->morale / 5 + 20;
    if (f->strength_class == KindInfantry) pole = 0;
    else if (f->strength_class == KindArchers) pole = 18;
    else pole = 9;
    if (f->layout_active_05a == 0)
        w->cart_image_id = *c->pole_image + pole + (w->animation_frame >> 1);
    else
        w->cart_image_id = *c->pole_image + pole + 8;
}
