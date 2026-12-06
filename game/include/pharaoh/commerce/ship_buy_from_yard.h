#ifndef PHARAOH_COMMERCE_SHIP_BUY_FROM_YARD_H
#define PHARAOH_COMMERCE_SHIP_BUY_FROM_YARD_H

#include <stdint.h>

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/commerce/yard_import_capacity.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohShipBuyOperations {
    void *user_data;
    int32_t (*ra_adjust)(void *, int32_t limit);                                   /* 0x004C5240 */
    void (*deliver)(void *, uint32_t player, int32_t yard, int32_t resource, int32_t amount); /* 0x0045B2A0 */
    void (*record_sold)(void *, int32_t walker, int32_t resource);                 /* 0x00444B80 */
} PharaohShipBuyOperations;

typedef struct PharaohShipBuyContext {
    const PharaohYardImportContext *import;   /* 0x004454D0 */
    PharaohWalkerQueryRecord *walkers;
    const PharaohEmpireCityRecord *cities;    /* 0x0077DE00, route_id BYTE +4 */
    const int32_t *route_limits;              /* 0x0077646C, [route * 36 + resource] */
    int32_t *route_traded;                    /* 0x0077592C, same layout */
    const int32_t *buy_prices;                /* 0x005D2C48, 8-byte rows */
    uint8_t *players;                         /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;           /* 0x00EAAC28 */
} PharaohShipBuyContext;

/* Complete typed C translation of Pharaoh.exe 0x00445980: a trade ship
   (`walker`) at a storage yard imports `resource` from `city` up to the
   route's remaining limit (at most 4 loads, the walker's WORD +0x74 tracks
   the loads still allowed); each load is paid from the treasury.
   EAX 1 when anything was bought, else 0. */
int32_t pharaoh_ship_buy_into_yard(const PharaohShipBuyContext *c,
    const PharaohShipBuyOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker);

#endif
