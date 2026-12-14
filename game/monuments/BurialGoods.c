/* Burial provisions dialog (window 0x4C) of the monuments overseer. */
#include "monuments/BurialGoods.h"
#include "commerce/ResourceIds.h"

#include <string.h>

#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "monuments/ProvisionKinds.h"
#include "ui/MonumentTokens.h"
#include "ui/WindowIds.h"

static const ScenarioPlayerRuntime *Crec(const uint8_t *player)
{
    return (const ScenarioPlayerRuntime *)(const void *)player;
}

static ScenarioPlayerRuntime *Rec(uint8_t *player)
{
    return (ScenarioPlayerRuntime *)(void *)player;
}

static int32_t StoredLoads(const uint8_t *player, int32_t resource)
{
    return (int32_t)Crec(player)->resourcesStored[resource] / 100;
}

/* Complete C translation of Pharaoh.exe 0x0040CD30. */
int32_t MonumentsOverseerBurialGoodsResourceAt(const int32_t *required, int32_t n)
{
    int32_t count = 0;
    if (MonumentCountProvisionKinds(required, 0) == 0) return 0;
    for (int32_t resource = Grain; resource < BurialGoodsKindCount; ++resource) {
        if (required[resource] > 0) ++count;
        if (count == n) return resource;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0040AE00. */
void MonumentsOverseerBurialGoodsShow(uint8_t *currentWindow, uint8_t *redrawRequested)
{
    *currentWindow = WindowBurialProvisions;
    *redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040CD70. Goods counted one by one
   (resources 10, 24, 25, 26, 28, 30, 35 and 36) need one stored unit, the others
   a full load of 100. */
void MonumentsOverseerBurialGoodsOpen(const MonumentsOverseerBurialGoodsContext *c)
{
    const int32_t resource =
        MonumentsOverseerBurialGoodsResourceAt(c->required, c->buttonParameter + 1);
    if (resource == ResourceNone) return;
    const int32_t delivered = c->delivered[resource];
    const int32_t remaining = c->required[resource] - delivered;
    int32_t unit = 100;
    switch (resource) {
    case Weapons: case PlainStone: case Limestone: case Granite: case Chariots: case Sandstone: case Marble: case Deben:
        unit = 1;
        break;
    default:
        break;
    }
    if (remaining <= 0) {
        c->popupOpen(c->userData, BurialGoodsPopupAllDelivered, 0);
        return;
    }
    if ((int32_t)Crec(c->player)->resourcesStored[resource] < unit) {
        c->popupOpen(c->userData, BurialGoodsPopupNotEnough, 1);
        return;
    }
    Rec(c->player)->burialGoodsResource = resource;
    Rec(c->player)->burialGoodsDelivered = delivered;
    Rec(c->player)->burialGoodsAmount = 0;
    MonumentsOverseerBurialGoodsShow(c->currentWindow, c->redrawRequested);
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B380. */
void MonumentsOverseerBurialGoodsBack(const MonumentsOverseerBurialGoodsContext *c)
{
    *c->currentWindow = WindowAdvisors;
    *c->redrawRequested = 1;
    c->delivered[Crec(c->player)->burialGoodsResource] =
        Crec(c->player)->burialGoodsDelivered;
}

/* Complete C translation of Pharaoh.exe 0x0040B1F0. A tomb part (subtype != 0)
   only redraws; the tomb itself is marked complete (stage 1) at 100 percent. */
void MonumentsOverseerBurialGoodsConsumeGoods(const MonumentsOverseerBurialGoodsSendContext *c)
{
    uint8_t *const player = c->dialog.player;
    const int32_t resource = Crec(player)->burialGoodsResource;
    const int32_t amount = Crec(player)->burialGoodsAmount;
    c->dialog.delivered[resource] += amount;
    (void)c->withdraw(c->userData, c->playerId, resource, amount * 100);
    if (c->resourcesComplete(c->userData) != 0) {
        for (int32_t id = 1; id <= *c->buildingCount; ++id) {
            BuildingTypeRecord *const b = &c->buildings[id];
            int32_t (*progress)(void *, int32_t, int32_t *) = NULL;
            switch (b->buildingType) {
            case MonumentTokenSmallRoyalTomb: progress = c->smallTombProgress; break;
            case MonumentTokenMediumRoyalTomb: progress = c->mediumTombProgress; break;
            case MonumentTokenLargeRoyalTomb: progress = c->largeTombProgress; break;
            case MonumentTokenGrandRoyalTomb: progress = c->grandTombProgress; break;
            default: continue;
            }
            if (b->subtype != 0) {
                c->tombUpdateMap(c->userData, id);
            } else if (progress(c->userData, id, NULL) == 100) {
                b->monumentStage = 1;
                c->tombUpdateMap(c->userData, id);
            }
        }
        c->mapRefresh(c->userData);
    }
    *c->dialog.currentWindow = WindowAdvisors;
    *c->dialog.redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B3B0. */
void MonumentsOverseerBurialGoodsSelectAll(const MonumentsOverseerBurialGoodsContext *c)
{
    const int32_t resource = Crec(c->player)->burialGoodsResource;
    const int32_t remaining = c->required[resource] - c->delivered[resource];
    const int32_t loads = StoredLoads(c->player, resource);
    Rec(c->player)->burialGoodsAmount = remaining < loads ? remaining : loads;
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B420. */
void MonumentsOverseerBurialGoodsIncrease(const MonumentsOverseerBurialGoodsContext *c)
{
    const int32_t resource = Crec(c->player)->burialGoodsResource;
    const int32_t amount = Crec(c->player)->burialGoodsAmount + 1;
    const int32_t remaining = c->required[resource] - c->delivered[resource];
    const int32_t loads = StoredLoads(c->player, resource);
    const int32_t limit = loads < remaining ? loads : remaining;
    Rec(c->player)->burialGoodsAmount = amount < limit ? amount : limit;
    *c->redrawRequested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B4B0. */
void MonumentsOverseerBurialGoodsDecrease(const MonumentsOverseerBurialGoodsContext *c)
{
    if (*c->leftPressed != 0) {
        const int32_t amount = Crec(c->player)->burialGoodsAmount;
        if (amount > 0) Rec(c->player)->burialGoodsAmount = amount - 1;
    }
    *c->redrawRequested = 1;
}
