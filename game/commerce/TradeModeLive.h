#pragma once
#include <stddef.h>
#include "commerce/EmpireQueries.h"
typedef struct TradeModePlayer {
    uint8_t reserved[0x2826];
    int16_t tradeMode[36];
    uint8_t reserved2[0x4984-0x2826-72];
    int16_t raBonus,raPenalty,raMinorPenalty;
    uint8_t tail[0x49d8-0x498a];
} TradeModePlayer;
_Static_assert(offsetof(TradeModePlayer,tradeMode)==0x2826,"trade mode offset");
_Static_assert(offsetof(TradeModePlayer,raBonus)==0x4984,"Ra offset");
_Static_assert(sizeof(TradeModePlayer)==0x49d8,"player stride");
typedef struct TradeModeContext {
    TradeModePlayer *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const EmpireTradeAmounts *routeLimits; /* 0x0077646C */
} TradeModeContext;
uint32_t TradeDisableUnavailableMode(const TradeModeContext *c,int32_t resource); /* 0x005599C0 */
