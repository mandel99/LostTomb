#pragma once

#include <stddef.h>
#include <stdint.h>
#include "scenario/PlayerRecord.h"

enum {
    LuxuryKindCount = 16,
    LuxuryResourceFirst = 38,
    LuxuryCityLimit = 61
};

typedef struct LuxuryTradeCity {
    uint8_t inUse;
    uint8_t reserved[2];
    uint8_t cultureId;
    uint8_t reserved2;
    uint8_t trading;
    uint8_t reserved3[55];
    uint8_t sellsLuxuryGoods;
    uint8_t reserved4[44];
} LuxuryTradeCity;

typedef struct LuxuryGoodsContext {
    const LuxuryTradeCity *cities;  /* 0x0077DE00, cities 1..60 */
    /* The trade mode is the current player's WORD +0x284C. */
    const CityRecord *players;                /* 0x00EA1870 */
    const uint32_t *currentPlayer;        /* 0x00EAAC28 */
    const int32_t (*cultures)[2];          /* 0x005D2A38, luxury resource second */
    uint8_t (*cityHasTradeLimit)(void *userData, int32_t cityId,
        int32_t resource);                 /* 0x00447790 */
    void *userData;
} LuxuryGoodsContext;

/* The empire culture rows of 0x005D2A38. */
extern const int32_t empireCultureTable[66][2];

/* Complete typed C translation of native 0x00559FC0. Counts accumulate. */
int32_t EmpireCountLuxuryGoodsKinds(
    const LuxuryGoodsContext *context,
    int32_t counts[LuxuryKindCount]);
