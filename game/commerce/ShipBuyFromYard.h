#pragma once

#include <stdint.h>

#include "commerce/EmpireQueries.h"
#include "commerce/YardImportCapacity.h"
#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct ShipBuyOperations {
    void *userData;
    int32_t (*raAdjust)(void *, int32_t limit);                                   /* 0x004C5240 */
    void (*deliver)(void *, uint32_t player, int32_t yard, int32_t resource, int32_t amount); /* 0x0045B2A0 */
    void (*recordSold)(void *, int32_t walker, int32_t resource);                 /* 0x00444B80 */
} ShipBuyOperations;

typedef struct ShipBuyContext {
    const YardImportContext *import;   /* 0x004454D0 */
    WalkerQueryRecord *walkers;
    const EmpireCityRecord *cities;    /* 0x0077DE00, routeId BYTE +4 */
    const int32_t *routeLimits;              /* 0x0077646C, [route * 36 + resource] */
    int32_t *routeTraded;                    /* 0x0077592C, same layout */
    const int32_t *buyPrices;                /* 0x005D2C48, 8-byte rows */
    CityRecord *players;                         /* 0x00EA1870 */
    const uint32_t *currentPlayer;           /* 0x00EAAC28 */
} ShipBuyContext;

/* Complete typed C translation of Pharaoh.exe 0x00445980: a trade ship
   (`walker`) at a storage yard imports `resource` from `city` up to the
   route's remaining limit (at most 4 loads, the walker's WORD +0x74 tracks
   the loads still allowed); each load is paid from the treasury.
   EAX 1 when anything was bought, else 0. */
int32_t ShipBuyIntoYard(const ShipBuyContext *c,
    const ShipBuyOperations *o, int32_t yard, int32_t resource, int32_t city,
    int32_t walker);
