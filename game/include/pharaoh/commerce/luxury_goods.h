#ifndef PHARAOH_COMMERCE_LUXURY_GOODS_H
#define PHARAOH_COMMERCE_LUXURY_GOODS_H

#include <stddef.h>
#include <stdint.h>

enum {
    PHARAOH_LUXURY_KIND_COUNT = 16,
    PHARAOH_LUXURY_RESOURCE_FIRST = 38,
    PHARAOH_LUXURY_CITY_LIMIT = 61
};

typedef struct PharaohLuxuryTradeCity {
    uint8_t in_use;
    uint8_t reserved_001[2];
    uint8_t culture_id;
    uint8_t reserved_004;
    uint8_t trading;
    uint8_t reserved_006[55];
    uint8_t sells_luxury_goods;
    uint8_t reserved_03e[44];
} PharaohLuxuryTradeCity;

typedef struct PharaohLuxuryGoodsContext {
    const PharaohLuxuryTradeCity *cities;  /* 0x0077DE00, cities 1..60 */
    /* The trade mode is the current player's WORD +0x284C. */
    const uint8_t *players;                /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;        /* 0x00EAAC28 */
    const int32_t (*cultures)[2];          /* 0x005D2A38, luxury resource second */
    uint8_t (*city_has_trade_limit)(void *user_data, int32_t city_id,
        int32_t resource);                 /* 0x00447790 */
    void *user_data;
} PharaohLuxuryGoodsContext;

/* The empire culture rows of 0x005D2A38. */
extern const int32_t pharaoh_empire_culture_table[66][2];

/* Complete typed C translation of native 0x00559FC0. Counts accumulate. */
int32_t pharaoh_empire_count_luxury_goods_kinds(
    const PharaohLuxuryGoodsContext *context,
    int32_t counts[PHARAOH_LUXURY_KIND_COUNT]);

#endif
