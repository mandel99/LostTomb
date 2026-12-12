#include "pharaoh/walker/target_search_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <string.h>
#include <stddef.h>
#include "pharaoh/walker/walker_state_ids.h"
_Static_assert(offsetof(PharaohWalkerQueryRecord, type) == 0xa, "type");
_Static_assert(offsetof(PharaohWalkerQueryRecord, state) == 0xe, "state");
_Static_assert(offsetof(PharaohWalkerQueryRecord, action_state) == 0x38, "action");
_Static_assert(offsetof(PharaohWalkerQueryRecord, hunter_prey_id) == 0x5e, "target");
_Static_assert(sizeof(PharaohWalkerQueryRecord) == 0x184, "walker stride");
/* 0x004EC990 */
void pharaoh_walker_search_target(const PharaohWalkerTargetSearchContext *c, int32_t id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t found_x, found_y = id, target;
    uint32_t distance;
    int32_t index;
    if ((uint8_t)WalkerTypeIsDangerousAnimal(w->type) == 0 ||
        w->state == WalkerStateUnused || w->action_state == AnimalActionKilled || w->action_state == WalkerActionDying) return;
    index = *c->scenario_index + (int32_t)(*c->scenario_mode & 0xffu) * 2;
    memcpy(&distance, c->range_table + index * 0x30, sizeof(distance));
    target = pharaoh_map_spiral_callback_search(c->search, w->x, w->y,
        &found_x, &found_y, (int32_t)(distance << 1), (uint32_t)id, c->target_predicate);
    if (target != 0) {
        w->destination_x = c->walkers[target].x;
        w->destination_y = c->walkers[target].y;
        w->hunter_prey_id = (int16_t)target;
    } else c->fallback(id);
}
