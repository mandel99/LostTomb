/* End of a flood: reset the season and move walkers off flooded tiles. */
#include "simulation/FloodEnd.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"

enum { WalkerRecords = 2000, Grid = 0xe4 };

/* 0x004BE4A0: a walker standing on a flooded tile moves to the nearest free
   dry tile; its sub-tile position and grid offset follow the move. */
void FloodMoveWalkerToDryTile(FloodEndContext *c, int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    int32_t x, y, dx, dy;

    if (c->floodDepth[w->gridOffset] >= 0) {
        return;
    }
    x = w->x;
    y = w->y;
    (void)MapWaterFindFreeTile(c->water, &x, &y);
    dx = x - w->x;
    dy = y - w->y;
    if (dx == 0 && dy == 0) {
        return;
    }
    WalkerDetachFromTile(c->tileChain, walkerId);
    w->crossCountryX = (int16_t)(w->crossCountryX + dx * 16);
    w->x = (int16_t)x;
    w->crossCountryY = (int16_t)(w->crossCountryY + dy * 16);
    w->y = (int16_t)y;
    w->gridOffset += dx + dy * Grid;
    WalkerAttachToTile(c->tileChain, walkerId);
}

/* 0x004BE580 */
void FloodsEnd(FloodEndContext *c)
{
    FloodplainSettingsResetSeason(
        &c->world->settings);
    for (int32_t id = 1; id < WalkerRecords; ++id) {
        const WalkerQueryRecord *w = &c->walkers[id];
        switch (w->type) {
        case TradeShip:
            if (w->actionState == TradeShipActionDocked) {
                break;
            }
            /* fall through */
        case FishingBoat:
            if (w->actionState == FishingBoatActionUnloading) {
                break;
            }
            /* fall through */
        case Transport: case Warship: case EnemyTransport: case EnemyWarship: case EgyptianWarship: case EgyptianTransport:
            FloodMoveWalkerToDryTile(c, id);
            break;
        default:
            break;
        }
    }
}
