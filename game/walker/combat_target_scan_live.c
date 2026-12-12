#include "pharaoh/walker/combat_target_scan_live.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

_Static_assert(sizeof(PharaohWalkerQueryRecord) == 0x184, "walker stride");
_Static_assert(offsetof(PharaohWalkerQueryRecord, transport_state_130) == 0x130, "priority flag");
_Static_assert(offsetof(PharaohWalkerQueryRecord, action_state) == 0x38, "action");
_Static_assert(offsetof(PharaohWalkerTypeProperties, missile_range) == 0x18, "range");
_Static_assert(sizeof(PharaohWalkerTypeProperties) == 0x38, "property stride");

/* x86 subtraction wraps, including extreme signed coordinate differences. */
static int32_t wrapped_sub(int32_t a, int32_t b)
{
    uint32_t bits = (uint32_t)a - (uint32_t)b;
    if (bits <= INT32_MAX) return (int32_t)bits;
    return -1 - (int32_t)(UINT32_MAX - bits);
}
static int32_t axis_distance(int32_t a, int32_t b)
{
    return a >= b ? wrapped_sub(a,b) : wrapped_sub(b,a);
}

/* 0x004BCF70 */
int32_t pharaoh_walker_combat_target_at(const PharaohCombatTargetScanContext *c,
    int32_t x, int32_t y, int32_t initial_distance)
{
    int32_t best = 0, best_priority = 0;
    *c->best_distance = initial_distance;
    for (int32_t id = 1; id < PHARAOH_WALKER_RECORD_COUNT; ++id) {
        const PharaohWalkerQueryRecord *w = &c->walkers[id];
        int32_t priority, tx, ty, dx, dy, distance;
        uint8_t type;
        if (w->state != WalkerStateAlive || pharaoh_walker_group_status_nonnegative(c->walkers,c->formations,id) != 0 || w->action_state == WalkerActionDying) continue;
        type = w->type;
        /* Native jump table at 0x004BD1F4 / 0x004BD208. */
        switch (type) {
        case 0x0b: case 0x0c: case 0x0d: priority = 17; break;
        case 0x14: case 0x19: priority = 5; break;
        case 0x4d: priority = w->transport_state_130 != 0 ? 25 : 10; break;
        case 0x4e: priority = 15; break;
        default: continue;
        }
        tx = w->x;
        ty = w->y;
        dx = axis_distance(x,tx);
        *c->distance_x = dx;
        dy = axis_distance(y,ty);
        *c->distance_y = dy;
        distance = dx >= dy ? dx : dy;
        if (type >= 0x0b && type <= 0x0d &&
            distance > c->properties[c->walkers[*c->current_walker_id].type].missile_range) continue;
        if (wrapped_sub(priority,distance) > wrapped_sub(best_priority,*c->best_distance) &&
            pharaoh_walker_projectile_path_clear(c->projectile,x,y,tx,ty) != 0) {
            *c->best_distance = distance;
            best = id;
            best_priority = priority;
        }
    }
    if (best != 0) {
        int32_t tx = c->walkers[best].x;
        int32_t ty = c->walkers[best].y;
        *c->result_y = ty;
        *c->result_x = tx;
    }
    return best;
}

/* 0x004BCF40: wrapper retains the full return value in EAX. */
int32_t pharaoh_walker_combat_target_from_walker(const PharaohCombatTargetScanContext *c,
    int32_t walker_id, int32_t initial_distance)
{
    int32_t y = c->walkers[walker_id].y;
    int32_t x = c->walkers[walker_id].x;
    return pharaoh_walker_combat_target_at(c,x,y,initial_distance);
}
