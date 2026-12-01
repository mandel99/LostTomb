#ifndef PHARAOH_TRADE_MODE_LIVE_H
#define PHARAOH_TRADE_MODE_LIVE_H
#include <stddef.h>
#include "pharaoh/commerce/empire_queries.h"
typedef struct PharaohTradeModePlayer {
    uint8_t reserved[0x2826];
    int16_t trade_mode[36];
    uint8_t reserved2[0x4984-0x2826-72];
    int16_t ra_bonus,ra_penalty,ra_minor_penalty;
    uint8_t tail[0x49d8-0x498a];
} PharaohTradeModePlayer;
_Static_assert(offsetof(PharaohTradeModePlayer,trade_mode)==0x2826,"trade mode offset");
_Static_assert(offsetof(PharaohTradeModePlayer,ra_bonus)==0x4984,"Ra offset");
_Static_assert(sizeof(PharaohTradeModePlayer)==0x49d8,"player stride");
typedef struct PharaohTradeModeContext {
    PharaohTradeModePlayer *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const PharaohEmpireTradeAmounts *route_limits; /* 0x0077646C */
} PharaohTradeModeContext;
uint32_t pharaoh_trade_disable_unavailable_mode(const PharaohTradeModeContext *c,int32_t resource); /* 0x005599C0 */
#endif
