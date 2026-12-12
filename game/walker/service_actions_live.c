/* Service walkers that roam around their own building. */
#include "pharaoh/walker/service_actions_live.h"
#include "pharaoh/walker/walker_motion_ids.h"

#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"

_Static_assert(offsetof(PharaohBuildingTypeRecord, walker_id) == 0x2a &&
    offsetof(PharaohBuildingTypeRecord, walker_id2) == 0x2c, "native owner slots");

typedef struct ServiceWalker {
    uint8_t type, second_owner;
    int16_t roam_length, walk_group, corpse_group;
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
static const uint8_t corpse_offsets[64] = {
    0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};

void pharaoh_walker_service_action(const PharaohServiceActionContext *c)
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *home = &c->buildings[w->building_id];
    const ServiceWalker *s = NULL;
    int32_t direction;

    for (size_t i = 0; i < sizeof services / sizeof services[0]; ++i) {
        if (services[i].type == w->type) s = &services[i];
    }
    if (s == NULL) return;
    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = s->roam_length;
    if (home->state != BuildingStateInUse || (s->second_owner ? home->walker_id2 : home->walker_id) != id)
        w->state = 2;
    w->animation_frame = (uint8_t)(w->animation_frame + 1u);
    if (w->animation_frame >= 12) w->animation_frame = 0;
    c->roam(c->user);
    id = *c->current_walker;
    w = &c->walkers[id];
    direction = (int32_t)(int8_t)w->direction - *c->view_orientation;
    if (direction < 0) direction += 8;
    *c->image_direction = direction;
    if (w->action_state == WalkerActionDying) {
        w->image_id = c->image_groups[s->corpse_group][0] +
            corpse_offsets[(w->wait_ticks / 2) & 63];
    } else {
        w->image_id = c->image_groups[s->walk_group][0] +
            (int32_t)w->animation_frame * 8 + direction;
    }
}
