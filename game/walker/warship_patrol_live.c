#include "pharaoh/walker/warship_patrol_live.h"
#include "pharaoh/walker/walker_motion_ids.h"

_Static_assert(offsetof(PharaohWalkerQueryRecord, reserved_06a) == 0x6a, "missile animation and tick offsets");
_Static_assert(offsetof(PharaohWalkerQueryRecord, saved_source_x) == 0x14c, "patrol coordinates");
_Static_assert(offsetof(PharaohWalkerQueryRecord, transport_order_15c) == 0x15c, "secondary action");
_Static_assert(sizeof(PharaohWalkerTypeProperties) == 0x38, "property stride");
_Static_assert(offsetof(PharaohWalkerTypeProperties, missile_range) == 0x18, "missile range");
_Static_assert(offsetof(PharaohWalkerTypeProperties, missile_delay) == 0x1c, "missile delay");

static int32_t distance(const PharaohWarshipPatrolLive *c,
    int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int32_t dx = (int32_t)x1 - x2, dy = (int32_t)y1 - y2;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    *c->distance_dx = dx;
    *c->distance_dy = dy;
    return dx >= dy ? dx : dy;
}

static void fire_and_advance(const PharaohWarshipPatrolLive *c, int32_t id,
    PharaohWalkerQueryRecord *w, const PharaohWalkerQueryRecord *target)
{
    if (w->reserved_06a[0] == 0) return;
    if (w->reserved_06a[0] == 1) {
        (void)pharaoh_walker_projectile_create(c->projectiles, id,
            w->x, w->y, target->x, target->y, 0x3c);
    }
    /* Native reloads the animation byte after projectile creation. */
    w->reserved_06a[0] = (uint8_t)(w->reserved_06a[0] + 1u);
    if (w->reserved_06a[0] > 100) w->reserved_06a[0] = 0;
}

static int32_t find_enemy(const PharaohWarshipPatrolLive *c, int32_t id, int32_t range)
{
    return pharaoh_warship_find_enemy(c->walkers, c->properties, id, range,
        c->enemy_x, c->enemy_y, c->enemy_best_distance, c->distance_dx,
        c->distance_dy);
}

static void resume_patrol(const PharaohWarshipPatrolLive *c, int32_t id,
    PharaohWalkerQueryRecord *w)
{
    w->transport_order_15c = 0x16;
    w->destination_x = w->saved_source_x;
    w->destination_y = w->saved_source_y;
    pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
}

void pharaoh_warship_patrol_live(const PharaohWarshipPatrolLive *c,
    int32_t id, int32_t *moving)
{
    PharaohWalkerQueryRecord *w = c->walkers + id;
    int32_t target_id;
    const PharaohWalkerQueryRecord *target;
    switch (w->transport_order_15c) {
    case 9: {
        target_id = w->target_walker_id;
        if (w->action_state != WarshipActionHunting) w->transport_order_15c = 0x16;
        target = c->walkers + target_id;
        int32_t d = distance(c, w->x, w->y, target->x, target->y);
        uint8_t shoot = 0;
        if (d < c->properties[w->type].missile_range) {
            w->reserved_06a[1] = (uint8_t)(w->reserved_06a[1] + 1u);
            if ((int32_t)w->reserved_06a[1] > c->properties[w->type].missile_delay) {
                w->reserved_06a[1] = 0;
                shoot = (uint8_t)(target_id != 0);
            }
        }
        /* Unlike mode 0x15, mode 9 resets the animation unless firing now. */
        w->reserved_06a[0] = shoot;
        fire_and_advance(c, id, w, target);
        c->move_to_attack(c->user_data, id, moving);
        if (w->direction == WalkerDirectionArrived) {
            w->transport_order_15c = 0x10;
            pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
        }
        return;
    }
    case 0x10:
        if (w->action_state != WarshipActionHunting) w->transport_order_15c = 0x16;
        target_id = find_enemy(c, id, 228);
        if (target_id != 0) {
            target = c->walkers + target_id;
            w->transport_order_15c = 9;
            w->direction = w->previous_direction;
            w->destination_x = target->x;
            w->destination_y = target->y;
            w->target_walker_id = (int16_t)target_id;
            pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
            return;
        }
        break;
    case 0x15:
        if (w->action_state != WarshipActionPatrolling) w->transport_order_15c = 0x10;
        if (distance(c, w->x, w->y, w->saved_source_x, w->saved_source_y) < 10) {
            target_id = w->target_walker_id;
            target = c->walkers + target_id;
            if (distance(c, w->x, w->y, target->x, target->y) <
                c->properties[w->type].missile_range) {
                w->reserved_06a[1] = (uint8_t)(w->reserved_06a[1] + 1u);
                if ((int32_t)w->reserved_06a[1] > c->properties[w->type].missile_delay) {
                    w->reserved_06a[1] = 0;
                    w->reserved_06a[0] = (uint8_t)(target_id != 0);
                }
                fire_and_advance(c, id, w, target);
                c->move_to_attack(c->user_data, id, moving);
                if (w->direction != WalkerDirectionArrived) return;
            }
        }
        resume_patrol(c, id, w);
        return;
    case 0x16:
        target_id = find_enemy(c, id,
            (int32_t)((uint32_t)c->properties[w->type].missile_range + 10u));
        if (w->action_state != WarshipActionPatrolling) w->transport_order_15c = 0x10;
        if (target_id != 0) {
            target = c->walkers + target_id;
            if (distance(c, w->saved_source_x, w->saved_source_y, target->x, target->y) < 10) {
                w->transport_order_15c = 0x15;
                w->target_walker_id = (int16_t)target_id;
                w->direction = w->previous_direction;
                w->destination_x = target->x;
                w->destination_y = target->y;
                pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, id);
                return;
            }
        }
        break;
    default:
        return;
    }
    c->move_ship(c->user_data, id, 0);
    if (w->direction == WalkerDirectionArrived) *moving = 0;
}
