#include "pharaoh/walker/criminal_live.h"
#include "pharaoh/core/native_field_view.h"
#include "pharaoh/core/percentage_adjust.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohBuildingTypeRecord,money_value)==0xb8 && offsetof(PharaohBuildingTypeRecord,road_access_x)==0x26 &&
    offsetof(PharaohWalkerQueryRecord,criminal_target_id)==0x5e, "thief fields");

enum { Corpse = 4, Fighting = 5, Lurking = 8, GoingToTarget = 9, UnseenTheft = 10,
    ThiefFrames = 12, LurkTicks = 40, UnseenTheftTicks = 10, UnseenTheftAmount = 100,
    Arrived = 8, Blocked = 9, Lost = 10, WalkerStateDead = 2, BuildingInUse = 1,
    P_STRIDE = 0x49d8, P_TREASURY = 0x0c, P_STOLEN_TOTAL = 0x2c84, P_THEFTS_4418 = 0x4418, P_SAVINGS = 0x4450,
    P_ROBBERIES = 0x448c, P_CRIME = 0x4760, P_STOLEN_YEAR = 0x4764, P_SAVINGS_LOST = 0x4784,
    SavingsTheftWarning = 0x67, PalaceTheftWarning = 0xc5, TreasuryTheftWarning = 0xc6,
    StorehouseTheftWarning = 0x66, UnseenTheftWarning = 0xcb };

static const int32_t ThiefStealPercent[5] = { 3, 6, 9, 12, 15 };

static void add_player(uint8_t *p, size_t offset, int32_t delta)
{
    pharaoh_nv_set_i32(p, offset, pharaoh_nv_i32(p, offset) + delta);
}

static void count_robbery(const PharaohThiefLive *c, uint8_t *p, int32_t amount)
{
    *c->money_popup = 1;
    pharaoh_nv_set_i16(p, P_ROBBERIES, (int16_t)(pharaoh_nv_i16(p, P_ROBBERIES) + 1));
    add_player(p, P_CRIME, 1);
    add_player(p, P_STOLEN_TOTAL, amount);
    add_player(p, P_STOLEN_YEAR, amount);
}

/* Native kills the thief after any arrival; only a theft with a non-zero amount counts. */
static void thief_rob(const PharaohThiefLive *c, int32_t building_id)
{
    const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    int32_t percent = ThiefStealPercent[*c->difficulty], amount;
    uint8_t *p;
    if (building_id == 0 || b->state != BuildingInUse) return;
    if (pharaoh_building_is_mansion(c->buildings, building_id)) {
        p = c->players + (size_t)*c->current_player * P_STRIDE;
        amount = pharaoh_adjust_by_percentage(pharaoh_nv_i32(p, P_SAVINGS), percent);
        if (amount == 0) return;
        add_player(p, P_CRIME, 1);
        add_player(p, P_SAVINGS, -amount);
        add_player(p, P_SAVINGS_LOST, amount);
        c->post_warning(c->user_data, SavingsTheftWarning, 0, 0);
    } else {
        if (!pharaoh_building_stores_treasury_funds(c->buildings, building_id)) return;
        amount = pharaoh_adjust_by_percentage((int32_t)b->money_value, percent);
        if (amount == 0) return;
        c->refresh_money_values(c->user_data);
        p = c->players + (size_t)*c->current_player * P_STRIDE;
        count_robbery(c, p, amount);
        add_player(p, P_TREASURY, -amount);
        switch (b->building_type) {
        case 0x54: case 0x55: case 0x56: case 0x57:
            c->post_warning(c->user_data, PalaceTheftWarning, 0, 0); break;
        case 0xb8: c->post_warning(c->user_data, TreasuryTheftWarning, 0, 0); break;
        case 0xbb: case 0xbc: case 0xbd:
            c->post_warning(c->user_data, StorehouseTheftWarning, 0, 0); break;
        default: break;
        }
    }
    add_player(c->players + (size_t)*c->current_player * P_STRIDE, P_THEFTS_4418, 1);
}

void pharaoh_walker_thief_action_live(const PharaohThiefLive *c)
{
    int32_t id = *c->current_walker, speed, target, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohBuildingTypeRecord *b;
    uint8_t *p;
    w->terrain_usage = 1;
    w->cart_image_id = 0;
    speed = c->walker_type_stats[w->type * 14 + 7];
    if (++w->animation_frame >= ThiefFrames) w->animation_frame = 0;
    switch (w->action_state) {
    case Corpse: c->corpse_tick(c->user_data, id); break;
    case Fighting: c->melee(c->user_data, id); break;
    case Lurking:
        if (++w->wait_ticks <= LurkTicks) break;
        target = c->find_target(c->user_data, id);
        w = &c->walkers[*c->current_walker];
        if (target == 0) { w->state = WalkerStateDead; break; }
        b = &c->buildings[target];
        w->action_state = GoingToTarget;
        w->destination_x = b->road_access_x;
        w->destination_y = b->road_access_y;
        w->criminal_target_id = (int16_t)target;
        w->wait_ticks = 0;
        break;
    case GoingToTarget:
        c->move_ticks(c->user_data, id, speed * 2);
        w = &c->walkers[*c->current_walker];
        if (w->direction == Arrived) {
            thief_rob(c, w->criminal_target_id);
            w = &c->walkers[*c->current_walker];
            w->state = WalkerStateDead;
        } else if (w->direction == Blocked || w->direction == Lost) {
            w->state = WalkerStateDead;
        }
        break;
    case UnseenTheft:
        if (++w->wait_ticks <= UnseenTheftTicks) break;
        p = c->players + (size_t)*c->current_player * P_STRIDE;
        count_robbery(c, p, UnseenTheftAmount);
        c->post_warning(c->user_data, UnseenTheftWarning, 0, 0);
        w = &c->walkers[*c->current_walker];
        w->state = WalkerStateDead;
        break;
    default:
        w->action_state = Lurking;
        pharaoh_random_generator_advance(&c->random);
        w->wait_ticks = (int16_t)(c->random.values->random_1_15_bit % 10u);
        break;
    }
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    if (direction < 0) direction += 8;
    if (w->action_state == Corpse)
        w->image_id = *c->death_image + c->corpse_offsets[w->wait_ticks / 2];
    else
        w->image_id = *c->walk_image + w->animation_frame * 8 + direction;
}
