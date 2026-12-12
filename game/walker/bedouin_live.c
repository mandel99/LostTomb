#include "pharaoh/walker/bedouin_live.h"
#include "pharaoh/map/terrain_flags.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohNativeLegionRecord)==0x90 && offsetof(PharaohNativeLegionRecord,herd_kind)==0x69 &&
    offsetof(PharaohWalkerQueryRecord,cross_country_setup.reserved_059)==0x59 && offsetof(PharaohWalkerQueryRecord,reserved_013)==0x13 &&
    offsetof(PharaohWalkerQueryRecord,combat_delay)==0x6a,"bedouin fields");

enum { BedouinFrames = 12, BedouinAttack = 5, BedouinCorpse = 4, WalkerStateDead = 2 };

void pharaoh_walker_bedouin_action_live(const PharaohBedouinLive *c)
{
    int32_t id = *c->current_walker, direction, frame;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    if ((c->terrain[w->grid_offset] & TerrainMaskWaterFloodplain) == TerrainMaskWaterFloodplain) {
        c->remove_walker(c->user_data, id);
        return;
    }
    if (++w->animation_frame >= BedouinFrames) w->animation_frame = 0;
    w->cart_image_id = 0;
    w->cross_country_setup.reserved_059 = 2;
    /* Native formation byte 0x69 marks a formation whose members die. */
    if (c->formations[w->formation_id_60].herd_kind) w->state = WalkerStateDead;
    c->soldier_tick(c->user_data);
    id = *c->current_walker;
    w = &c->walkers[id];
    if (w->action_state == BedouinAttack) direction = (int8_t)w->reserved_013;
    else if ((int8_t)w->direction >= 8) direction = (int8_t)w->previous_direction;
    else direction = (int8_t)w->direction;
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) { direction += 8; *c->image_direction = direction; }
    if (w->action_state == BedouinAttack) {
        c->play_sound(c->user_data, id, 10, 2);
        w = &c->walkers[*c->current_walker];
        frame = w->combat_delay;
        if (frame < 12) w->image_id = *c->image_direction + *c->fight_image;
        else w->image_id = *c->image_direction + ((frame - 12) / 2) * 8 + *c->fight_image;
    } else if (w->action_state == BedouinCorpse) {
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    } else if (w->direction == 11) {
        w->image_id = *c->fight_image + (w->animation_frame >> 1) * 8 + direction;
    } else {
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
    }
}
