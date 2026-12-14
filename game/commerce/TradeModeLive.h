#pragma once
#include <stddef.h>
#include "commerce/EmpireQueries.h"
#include "scenario/PlayerRecord.h"
typedef struct TradeModeContext {
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const EmpireTradeAmounts *routeLimits; /* 0x0077646C */
} TradeModeContext;
uint32_t TradeDisableUnavailableMode(const TradeModeContext *c,int32_t resource); /* 0x005599C0 */
