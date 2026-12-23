/* Trade ships and caravans leaving empire cities. */
#include "commerce/TraderSpawn.h"

#include "commerce/EmpireQueries.h"
#include "walker/WalkerActionIds.h"
#include "scenario/PlayerRecord.h"
#include "walker/RecordQueries.h"

#include <stddef.h>
#include "walker/WalkerTypeIds.h"
#include "ui/MessageIds.h"
#include "commerce/ResourceIds.h"

enum {
    DockWarningDelay = 384,      /* ticks between no-dock warnings */
    TradeFeeHigh = 26,           /* weight 3 from here */
    TradeFeeMedium = 16,         /* weight 2 from here */
    ShipImportBalanceStart = 12
};

static CityRecord *Player(const TraderSpawnContext *c)
{
    return c->players + *c->currentPlayer;
}

static void Cooldown(int16_t *timer)
{
    *timer = (int16_t)(*timer < 1 ? 0 : *timer - 1);
}

static WalkerRecord *Walker(const TraderSpawnContext *c, int32_t id)
{
    return c->walkers + id;
}

void TraderSpawnUpdate(const TraderSpawnContext *c,
    const TraderSpawnOperations *o)
{
    CityRecord *p = Player(c);
    uint32_t counts[16] = {0};

    p->seaTradeCities = 0;
    p->landTradeCities = 0;
    p->luxuryKindsAvailable = 0;
    counts[0] = *c->populationMarker > 0;
    p->luxuryKindsAvailable += o->countLuxuryKinds(o->userData, counts);
    Cooldown(&p->seaTraderCooldown);
    Cooldown(&p->landTraderCooldown);
    for (int32_t city = 1; city <= 60; ++city) {
        EmpireCityRecord *e = &c->cities[city];
        const int ship = e->isSeaTrade == 1;
        int32_t candidates = 0, weight = 0, slot, actor;

        if (e->inUse == 0 || e->isOpen == 0) {
            continue;
        }
        if (ship) {
            if (*c->dockCount < 1) {
                if (*c->dockWarningTimer < 1) {
                    *c->eventPopup = 1;
                    o->post(o->userData, MessageNoWorkingDock);
                    *c->dockWarningTimer = DockWarningDelay;
                } else {
                    --*c->dockWarningTimer;
                }
                continue;
            }
            if (*c->riverEntryX == -1 && *c->riverEntryY == -1) {
                continue;
            }
            ++Player(c)->seaTradeCities;
        } else {
            ++Player(c)->landTradeCities;
        }
        for (int32_t r = 1; r < ResourceStorableEnd; ++r) {
            if ((e->buys[r] != 0 && o->hasTradeLimit(o->userData, city, r) != 0)
                    || (e->sells[r] != 0 && o->hasTradeLimit(o->userData, city, r) != 0)) {
                const int32_t fee = c->tradeFees[(size_t)e->routeId * ResourceStorableEnd + (size_t)r];
                ++candidates;
                weight += fee >= TradeFeeHigh ? 3 : fee >= TradeFeeMedium ? 2 : fee > 0 ? 1 : 0;
            }
        }
        if (candidates > 1) {
            weight = weight % candidates == 0 ? weight / candidates : weight / candidates + 1;
        }
        if (weight <= 0 || e->traderBlocked != 0) {
            continue;
        }
        for (slot = 0; slot < weight && slot < 3; ++slot) {
            if (e->traderWalkers[slot] == 0) {
                break;
            }
        }
        if (slot >= weight || slot >= 3) {
            continue;
        }
        if (e->traderEntryDelay >= 1) {
            --e->traderEntryDelay;
            continue;
        }
        e->traderEntryDelay = ship ? 30 : 4;
        p = Player(c);
        if (ship) {
            WalkerRecord *w;
            if (*c->dockCount < 1 || (*c->riverEntryX == -1 && *c->riverEntryY == -1)
                    || p->seaTraderCooldown != 0 || p->raNoTradeMonths >= 1) {
                continue;
            }
            actor = o->createWalker(o->userData, (uint8_t)*c->currentPlayer, TradeShip,
                *c->riverEntryX, *c->riverEntryY, WalkerDirectionTop);
            w = Walker(c, actor);
            w->shipImportBalance = ShipImportBalanceStart;
            w->tradeLoadsHeld = 0;
            w->tradeCityId = (uint8_t)city;
            w->actionState = TradeShipActionWaiting;
            w->waitTicks = 10;
            e->traderWalkers[slot] = (int16_t)actor;
            w->carrierStockIndex = 0;
            return;
        }
        if (p->landTraderCooldown != 0 || p->raNoTradeMonths >= 1) {
            continue;
        }
        {
            const int32_t x = p->kingdomEntryX, y = p->kingdomEntryY;
            const int32_t first = o->createWalker(o->userData, (uint8_t)*c->currentPlayer, TradeCaravan, x, y, WalkerDirectionTop);
            int32_t follower, last;
            e->traderWalkers[slot] = (int16_t)first;
            Walker(c, first)->tradeCityId = (uint8_t)city;
            Walker(c, first)->actionState = TradeCaravanActionWaiting;
            Walker(c, first)->waitTicks = 10;
            follower = o->createWalker(o->userData, (uint8_t)*c->currentPlayer, CaravanDonkey,
                Player(c)->kingdomEntryX, Player(c)->kingdomEntryY, WalkerDirectionTop);
            Walker(c, follower)->actionState = TradeCaravanActionWaiting; /* the donkeys do not switch on it */
            Walker(c, follower)->leadingWalkerId = (int16_t)first;
            last = o->createWalker(o->userData, (uint8_t)*c->currentPlayer, CaravanDonkey,
                Player(c)->kingdomEntryX, Player(c)->kingdomEntryY, WalkerDirectionTop);
            Walker(c, last)->actionState = TradeCaravanActionWaiting;
            Walker(c, last)->leadingWalkerId = (int16_t)follower;
            return;
        }
    }
}
