#include "pharaoh/walker/lumberjack_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,road_access_x)==0x26 && offsetof(PharaohBuildingTypeRecord,storage_link_amount)==0x3c,
    "lumberjack building fields");

enum { LumberjackFrames = 12, CutTicks = 300, RestTicks = 100, TreeFull = 0xff,
    WalkerStateAlive = 1, WalkerStateDead = 2, MapWidth = 228 };

/* Arrival direction 8 = reached, 9 = route lost, 10 = cannot move. */
static void lumberjack_arrive_at_tree(const PharaohLumberjackLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t g = w->grid_offset, other;
    w->action_state = LumberjackActionLookingForTree;
    if (c->tree_growth[g] >= TreeFull) {
        other = c->walker_grid[g];
        if (other == 0 || c->walkers[other].action_state != LumberjackActionCutting) w->action_state = LumberjackActionCutting;
    }
    w->wait_ticks = 0;
    w->direction = w->previous_direction;
}

void pharaoh_walker_lumberjack_action_live(const PharaohLumberjackLive *c)
{
    int32_t id = *c->current_walker, speed, home, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    PharaohBuildingTypeRecord *b;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    w->terrain_usage = 3;
    w->is_ghost = 0;
    home = w->building_id;
    b = &c->buildings[home];
    if (b->state != WalkerStateAlive) {
        w->state = WalkerStateDead;
        return;
    }
    if (++w->animation_frame >= LumberjackFrames) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case LumberjackActionHidden:
        w->is_ghost = 1;
        break;
    case LumberjackActionResting:
        w->animation_frame = 0;
        w->image_id = *c->walk_image + *c->image_direction;
        if (++w->wait_ticks > RestTicks) {
            w->wait_ticks = 0;
            if (!c->keep_resting(c->user_data, id))
                c->walkers[*c->current_walker].action_state = LumberjackActionLookingForTree;
        }
        break;
    case LumberjackActionLookingForTree:
        if (--w->wait_ticks <= 0) {
            if (c->find_tree(c->user_data, w->x, w->y, 0xff, 1)) {
                w = &c->walkers[*c->current_walker];
                w->action_state = LumberjackActionGoingToTree;
                w->destination_x = (int16_t)*c->result_x;
                w->destination_y = (int16_t)*c->result_y;
            } else {
                w = &c->walkers[*c->current_walker];
                w->state = WalkerStateDead;
            }
        }
        w->animation_frame = 0;
        break;
    case LumberjackActionGoingToTree:
        c->move_ticks(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (w->direction == WalkerDirectionArrived) lumberjack_arrive_at_tree(c, w);
        else if (w->direction == WalkerDirectionLost) { w->action_state = WalkerActionDying; w->wait_ticks = 0; }
        else if (w->direction == WalkerDirectionReroute) c->remove_route(c->user_data, *c->current_walker);
        break;
    case LumberjackActionCutting:
        if (++w->wait_ticks > CutTicks) {
            int32_t g = *c->grid_base + w->x + w->y * MapWidth;
            c->tree_growth[g] = 0;
            c->update_tree_image(c->user_data, g);
            w = &c->walkers[*c->current_walker];
            w->action_state = LumberjackActionReturningHome;
            w->destination_x = b->road_access_x;
            w->destination_y = b->road_access_y;
        }
        break;
    case LumberjackActionReturningHome:
        c->move_ticks(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (w->direction == WalkerDirectionArrived) {
            w->state = WalkerStateDead;
            w->direction = w->previous_direction;
            c->buildings[w->building_id].storage_link_amount += 25;
        } else if (w->direction == WalkerDirectionLost) {
            w->action_state = WalkerActionDying;
        } else if (w->direction == WalkerDirectionReroute) {
            c->remove_route(c->user_data, *c->current_walker);
        }
        break;
    default:
        w->action_state = LumberjackActionLookingForTree;
        w->wait_ticks = 10;
        break;
    }
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) { direction += 8; *c->image_direction = direction; }
    switch (w->action_state) {
    case WalkerActionDying: w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2]; break;
    case LumberjackActionCutting: w->image_id = *c->work_image + w->animation_frame * 8 + direction; break;
    case LumberjackActionLookingForTree: w->image_id = *c->walk_image + direction; break;
    case LumberjackActionReturningHome: w->image_id = *c->carry_image + w->animation_frame * 8 + direction; break;
    default: w->image_id = *c->walk_image + w->animation_frame * 8 + direction; break;
    }
}
