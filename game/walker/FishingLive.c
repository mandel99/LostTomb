#include "walker/FishingLive.h"
#include "walker/WalkerActionIds.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
_Static_assert(sizeof(WalkerQueryRecord) == 0x184, "walker stride");
_Static_assert(sizeof(BuildingTypeRecord) == 0x108, "building stride");
_Static_assert(offsetof(BuildingTypeRecord, runtimeValueB4) == 0xb4, "boat ID");
_Static_assert(offsetof(WalkerQueryRecord, reserved06e) == 0x6e, "boat bytes");
int32_t FishingSelectDestination(const FishingContext *c, int32_t buildingId)
{
    BuildingTypeRecord *b = &c->buildings[buildingId];
    int32_t boatId = b->runtimeValueB4;
    if (!boatId) return 0;
    const WalkerQueryRecord *boat = &c->walkers[boatId];
    if (boat->actionState != TradeShipActionDocked || boat->reserved06e[1] >= 12) return 0;
    WalkerQueryRecord *w = &c->walkers[*c->currentWalker];
    int32_t result = c->selectDestination(c->userData, w->x, w->y,
        boat->reserved06e[0], b->distanceFromEntry, b->roadNetworkId);
    if (!result) return 0;
    w = &c->walkers[*c->currentWalker];
    int16_t y = (int16_t)*c->resultY;
    w->entertainmentBuildingId = (int16_t)result; /* native +0x5E, shared field */
    int16_t x = (int16_t)*c->resultX;
    w->actionState = DockerActionToExportYard;
    w->waitTicks = 0;
    w->destinationX = x;
    int32_t player = *c->currentPlayer;
    w->destinationY = y;
    w->resourceId = (uint8_t)(((const ScenarioPlayerRuntime *)(const void *)c->players + player)->tradeExportResource);
    return 1;
}
void FishingWaitAtBuilding(const FishingContext *c, int32_t walkerId, int32_t buildingId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    w->waitTicks = (int16_t)((uint16_t)w->waitTicks + 1u);
    if (w->waitTicks < 50) return;
    w->waitTicks = 0;
    w->animationFrame = 0;
    if (!buildingId) return;
    BuildingTypeRecord *b = &c->buildings[buildingId];
    int32_t savedX = *c->resultX, savedY = *c->resultY;
    b->runtimeValueB4 = (int16_t)walkerId;
    uint8_t size = b->size;
    w->actionState = TransportShipActionMoving;
    (void)MapWaterTileNextTo(c->map, b->x, b->y, size);
    int16_t sx = w->x, dx = (int16_t)*c->resultX;
    w->sourceX = sx;
    int16_t sy = w->y, dy = (int16_t)*c->resultY;
    w->sourceY = sy;
    w->destinationX = dx;
    w->destinationY = dy;
    *c->resultX = savedX;
    *c->resultY = savedY;
    WalkerDetachSlotLink(c->walkers, c->slotWalkers, walkerId);
}
