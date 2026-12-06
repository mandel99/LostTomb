#ifndef PHARAOH_COMMERCE_SHIP_SELL_FROM_YARD_H
#define PHARAOH_COMMERCE_SHIP_SELL_FROM_YARD_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohShipSellOperations {
    void *user_data;
    int32_t (*stock)(void *, int32_t yard, int32_t resource);                     /* 0x0045D510 */
    void (*withdraw)(void *, uint32_t player, int32_t yard, int32_t resource, int32_t amount); /* 0x0045B570 */
    void (*record_bought)(void *, int32_t walker, int32_t resource);             /* 0x00444BD0 */
} PharaohShipSellOperations;

typedef struct PharaohShipSellContext {
    const PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    const PharaohEmpireCityRecord *cities;    /* 0x0077DE00, route_id BYTE +4 */
    int32_t *route_traded;                    /* 0x0077592C, [route * 36 + resource] */
    const int32_t *export_limits;             /* 0x00775810 */
    const int32_t *trade_prices;              /* 0x005D2C48, {buy, sell} rows */
    uint8_t *players;                         /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;           /* 0x00EAAC28 */
} PharaohShipSellContext;

/* Complete typed C translation of Pharaoh.exe 0x00445E50: a trade ship takes
   up to 4 loads of `resource` from a storage yard (type 0x48) for export while
   it holds fewer than 12 loads (walker BYTE +0x6F), within the trade quota or
   export limit; each load is paid at the sell price (150 % with the player
   bonus +0x45CC). EAX 1 when anything was sold. */
int32_t pharaoh_ship_sell_from_yard(const PharaohShipSellContext *c,
    const PharaohShipSellOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker);

#endif
