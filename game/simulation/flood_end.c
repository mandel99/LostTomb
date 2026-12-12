/* End of a flood: reset the season and move walkers off flooded tiles. */
#include "pharaoh/simulation/flood_end.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"

enum { WALKER_RECORDS = 2000, GRID = 0xe4 };

/* 0x004BE4A0: a walker standing on a flooded tile moves to the nearest free
   dry tile; its sub-tile position and grid offset follow the move. */
void pharaoh_flood_move_walker_to_dry_tile(PharaohFloodEndContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    int32_t x, y, dx, dy;

    if (c->flood_depth[w->grid_offset] >= 0) {
        return;
    }
    x = w->x;
    y = w->y;
    (void)pharaoh_map_water_find_free_tile(c->water, &x, &y);
    dx = x - w->x;
    dy = y - w->y;
    if (dx == 0 && dy == 0) {
        return;
    }
    pharaoh_walker_detach_from_tile(c->tile_chain, walker_id);
    w->cross_country_x = (int16_t)(w->cross_country_x + dx * 16);
    w->x = (int16_t)x;
    w->cross_country_y = (int16_t)(w->cross_country_y + dy * 16);
    w->y = (int16_t)y;
    w->grid_offset += dx + dy * GRID;
    pharaoh_walker_attach_to_tile(c->tile_chain, walker_id);
}

/* 0x004BE580 */
void pharaoh_floods_end(PharaohFloodEndContext *c)
{
    pharaoh_floodplain_settings_reset_season(
        &c->world->settings);
    for (int32_t id = 1; id < WALKER_RECORDS; ++id) {
        const PharaohWalkerQueryRecord *w = &c->walkers[id];
        switch (w->type) {
        case WalkerTypeTradeShip:
            if (w->action_state == TradeShipActionDocked) {
                break;
            }
            /* fall through */
        case WalkerTypeFishingBoat:
            if (w->action_state == FishingBoatActionUnloading) {
                break;
            }
            /* fall through */
        case WalkerTypeTransport: case WalkerTypeWarship: case WalkerTypeEnemyTransport: case WalkerTypeEnemyWarship: case WalkerTypeEgyptianWarship: case WalkerTypeEgyptianTransport:
            pharaoh_flood_move_walker_to_dry_tile(c, id);
            break;
        default:
            break;
        }
    }
}
