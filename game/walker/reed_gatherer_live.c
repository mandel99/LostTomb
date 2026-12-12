#include "pharaoh/walker/reed_gatherer_live.h"
#include "pharaoh/walker/walker_motion_ids.h"

enum { Corpse = 4, Fighting = 5, Ghost = 6, Resting = 7, LookingForReeds = 8, GoingToReeds = 9,
    Gathering = 10, ReturningHome = 11, GatherTicks = 300, RestTicks = 100, SearchDelay = 10, ReedsFull = 0xff,
    WalkerStateAlive = 1, WalkerStateDead = 2, MapWidth = 228 };

void pharaoh_walker_reed_gatherer_action_live(const PharaohReedGathererLive *c)
{
    int32_t id = *c->current_walker, speed, home, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    w->terrain_usage = 3;
    w->is_ghost = 0;
    speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    home = w->building_id;
    if (home && c->buildings[home].state != WalkerStateAlive) {
        w->state = WalkerStateDead;
        return;
    }
    switch (w->action_state) {
    case Corpse:
        c->corpse_tick(c->user_data, id);
        break;
    case Fighting:
        c->melee(c->user_data, id);
        break;
    case Ghost:
        w->is_ghost = 1;
        break;
    case Resting:
        w->image_id = *c->walk_image + *c->image_direction;
        w->animation_frame = 0;
        if (++w->wait_ticks > RestTicks) {
            w->wait_ticks = 0;
            if (!c->keep_resting(c->user_data, id))
                c->walkers[*c->current_walker].action_state = LookingForReeds;
        }
        break;
    case LookingForReeds:
        if (++w->wait_ticks > SearchDelay) {
            if (*c->gathering_blocked ||
                !c->find_reeds(c->user_data, w->x, w->y, 0xff, 0x40000)) {
                id = *c->current_walker;
                c->walkers[id].state = WalkerStateDead;
                c->detach_tile(c->user_data, id);
                return;
            }
            w = &c->walkers[*c->current_walker];
            w->action_state = GoingToReeds;
            w->destination_x = (int16_t)*c->result_x;
            w->destination_y = (int16_t)*c->result_y;
        }
        w->animation_frame = 0;
        break;
    case GoingToReeds:
        c->move_ticks(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (w->direction == WalkerDirectionArrived) {
            int32_t g = w->grid_offset, other;
            if (c->reed_growth[g] >= ReedsFull &&
                ((other = c->walker_grid[g]) == 0 || c->walkers[other].action_state != Gathering)) {
                w->action_state = Gathering;
                w->wait_ticks = 0;
                w->direction = w->previous_direction;
            } else {
                w->action_state = LookingForReeds;
                w->wait_ticks = 0;
            }
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->remove_route(c->user_data, *c->current_walker);
            w = &c->walkers[*c->current_walker];
            w->direction = w->previous_direction;
        }
        break;
    case Gathering:
        if (++w->wait_ticks > GatherTicks) {
            int32_t g = *c->grid_base + w->x + w->y * MapWidth;
            home = w->building_id;
            c->reed_growth[g] = 0;
            c->update_reed_image(c->user_data, g);
            w = &c->walkers[*c->current_walker];
            w->action_state = ReturningHome;
            w->destination_x = c->buildings[home].road_access_x;
            w->destination_y = c->buildings[home].road_access_y;
        }
        break;
    case ReturningHome:
        c->move_ticks(c->user_data, id, speed);
        w = &c->walkers[*c->current_walker];
        if (w->direction == WalkerDirectionArrived) {
            w->state = WalkerStateDead;
            c->buildings[w->building_id].storage_link_amount += 50;
        } else if (w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionReroute) {
            c->remove_route(c->user_data, *c->current_walker);
            w = &c->walkers[*c->current_walker];
            w->direction = w->previous_direction;
        }
        break;
    default:
        w->action_state = LookingForReeds;
        break;
    }
    w = &c->walkers[*c->current_walker];
    if (++w->animation_frame >= (w->action_state == Gathering ? 15 : 12)) w->animation_frame = 0;
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) { direction += 8; *c->image_direction = direction; }
    switch (w->action_state) {
    case Gathering: w->image_id = *c->work_image + w->animation_frame * 8 + direction; break;
    case LookingForReeds: w->image_id = *c->walk_image + direction; break;
    case ReturningHome: w->image_id = *c->carry_image + w->animation_frame * 8 + direction; break;
    case Corpse: w->image_id = *c->death_image + (w->wait_ticks >= 8 ? 7 : w->wait_ticks); break;
    case Fighting: w->image_id = *c->walk_image + direction; break;
    default: w->image_id = *c->walk_image + w->animation_frame * 8 + direction; break;
    }
}
