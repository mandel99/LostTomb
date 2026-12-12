#include "pharaoh/walker/market_buyer_live.h"
#include "pharaoh/walker/walker_action_ids.h"

enum { WalkerDead = 2, BuildingInUse = 1, RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    BuyerGroup = 55, BuyerCorpseGroup = 56, /* 0x00F55D6C/0x00F55D74 */ BuyerRoamLength = 800, FerryWaitLimit = 100 };

static PharaohWalkerQueryRecord *buyer(const PharaohMarketBuyerLive *c)
{
    return &c->walkers[*c->current_walker];
}

static void go_home(const PharaohMarketBuyerLive *c, PharaohWalkerQueryRecord *w, int32_t id)
{
    w->action_state = MarketBuyerActionReturnHome;
    w->destination_x = w->source_x;
    w->destination_y = w->source_y;
    c->detach_slot(c->user_data, id);
}

void pharaoh_walker_market_buyer_action_live(const PharaohMarketBuyerLive *c) /* 0x00496140 */
{
    int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = buyer(c);
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;
    const int32_t bazaar_id = w->building_id;
    const PharaohBuildingTypeRecord *bazaar = &c->buildings[bazaar_id];
    int32_t dir;

    w->terrain_usage = 1;
    w->use_cross_country = 0;
    w->max_roam_length = BuyerRoamLength;
    if (bazaar->state != BuildingInUse) w->state = WalkerDead;
    /* A bazaar keeps two buyer slots: +0x2C and +0xB6. */
    if (bazaar->walker_id2 != id && bazaar->shipwright_boat_id != id) w->state = WalkerDead;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    switch (w->action_state) {
    case WalkerActionDying:
        c->corpse_tick(c->user_data, id);
        break;
    case WalkerActionFighting:
        c->melee(c->user_data, id);
        break;
    case WalkerActionOnFerry:
        w->image_id = 0;
        break;
    case WalkerActionWaitingForFerry:
        w->animation_frame = 0;
        if (++w->wait_ticks > FerryWaitLimit) {
            w->wait_ticks = 0;
            if (!c->queued_for_ferry(c->user_data, id)) buyer(c)->action_state = MarketBuyerActionReturnHome;
        }
        break;
    case MarketBuyerActionToSource:
        c->move(c->user_data, id, speed);
        id = *c->current_walker;
        w = buyer(c);
        if (w->direction == RouteReached)
            c->shop(c->user_data, id, bazaar_id, w->entertainment_building_id);
        else if (w->direction > RouteReached && w->direction <= RouteLost)
            go_home(c, w, id);
        break;
    case MarketBuyerActionReturnHome:
        c->move(c->user_data, id, speed);
        id = *c->current_walker;
        w = buyer(c);
        if (w->direction == RouteReached || w->direction == RouteLost) w->state = WalkerDead;
        else if (w->direction == RouteFinished) c->detach_slot(c->user_data, id);
        break;
    default:
        go_home(c, w, id);
        break;
    }
    id = *c->current_walker;
    w = buyer(c);
    dir = (int8_t)w->direction - *c->orientation;
    *c->image_direction = dir;
    if (dir < 0) *c->image_direction = dir += 8;
    if (w->action_state == WalkerActionDying)
        w->image_id = c->image_groups[BuyerCorpseGroup][0] + c->corpse_offsets[w->wait_ticks / 2];
    else
        w->image_id = c->image_groups[BuyerGroup][0] + w->animation_frame * 8 + dir;
}
