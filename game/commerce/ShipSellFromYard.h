#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"
#include "commerce/EmpireQueries.h"
#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct ShipSellOperations {
    void *userData;
    int32_t (*stock)(void *, int32_t yard, int32_t resource);                     /* 0x0045D510 */
    void (*withdraw)(void *, uint32_t player, int32_t yard, int32_t resource, int32_t amount); /* 0x0045B570 */
    void (*recordBought)(void *, int32_t walker, int32_t resource);             /* 0x00444BD0 */
} ShipSellOperations;

typedef struct ShipSellContext {
    const BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    const EmpireCityRecord *cities;    /* 0x0077DE00, routeId BYTE +4 */
    int32_t *routeTraded;                    /* 0x0077592C, [route * 36 + resource] */
    const int32_t *exportLimits;             /* 0x00775810 */
    const int32_t *tradePrices;              /* 0x005D2C48, {buy, sell} rows */
    CityRecord *players;                         /* 0x00EA1870 */
    const uint32_t *currentPlayer;           /* 0x00EAAC28 */
} ShipSellContext;

/* Complete typed C translation of Pharaoh.exe 0x00445E50: a trade ship takes
   up to 4 loads of `resource` from a storage yard (type 0x48) for export while
   it holds fewer than 12 loads (walker BYTE +0x6F), within the trade quota or
   export limit; each load is paid at the sell price (150 % with the player
   bonus +0x45CC). EAX 1 when anything was sold. */
int32_t ShipSellFromYard(const ShipSellContext *c,
    const ShipSellOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker);
