#include "pharaoh/walker/service_roamers_live.h"
#include "pharaoh/walker/walker_action_ids.h"

enum { TerrainUsageRoads = 1, BuildingInUse = 1, WalkerStateDead = 2, AnimationFrames = 12,
    Directions = 8, LongRoam = 384, ShortRoam = 192 };

static void roamer_with_home_walker(const PharaohServiceRoamerLive *c, int16_t roam_length,
    int32_t walk_group, int32_t second_walker)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *b = &c->buildings[w->building_id];
    int32_t direction;
    w->terrain_usage = TerrainUsageRoads;
    w->use_cross_country = 0;
    w->max_roam_length = roam_length;
    if (b->state != BuildingInUse || (second_walker ? b->walker_id2 : b->walker_id) != id)
        w->state = WalkerStateDead;
    w->animation_frame = (uint8_t)(w->animation_frame + 1);
    if (w->animation_frame >= AnimationFrames) w->animation_frame = 0;
    c->roam(c->user_data);
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += Directions;
    *c->image_direction = direction;
    if (w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + c->image_groups[(walk_group + 1) * 2];
    else
        w->image_id = c->image_groups[walk_group * 2] + w->animation_frame * 8 + direction;
}

static void service_roamer(const PharaohServiceRoamerLive *c, int16_t roam_length,
    int32_t walk_group)
{
    roamer_with_home_walker(c, roam_length, walk_group, 0);
}

/* The labor seeker is the home building's second walker (native +0x2C). */
void pharaoh_walker_labor_seeker_action_live(const PharaohServiceRoamerLive *c)
{ roamer_with_home_walker(c, LongRoam, 245, 1); }
void pharaoh_walker_teacher_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, LongRoam, 96); }
void pharaoh_walker_librarian_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, LongRoam, 240); }
void pharaoh_walker_dentist_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, LongRoam, 221); }
void pharaoh_walker_physician_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, LongRoam, 110); }
void pharaoh_walker_apothecary_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, LongRoam, 219); }
void pharaoh_walker_embalmer_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, LongRoam, 234); }
void pharaoh_walker_missionary_action_live(const PharaohServiceRoamerLive *c)
{ service_roamer(c, ShortRoam, 245); }

void pharaoh_walker_static_image_action_live(const PharaohStaticImageLive *c)
{
    c->walkers[*c->current_walker].image_id = *c->image;
}
