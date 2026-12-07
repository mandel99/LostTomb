#ifndef PHARAOH_COMMERCE_BUYER_LOAD_H
#define PHARAOH_COMMERCE_BUYER_LOAD_H
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/commerce/storage_withdraw.h"
#include "pharaoh/population/house_economy.h"
#include "pharaoh/walker/create.h"
typedef struct PharaohBuyerPlayerStockpile {
    uint8_t reserved_0000[0x2a88];
    int32_t stockpiled[36];
    uint8_t reserved_2b18[0x49d8-0x2b18];
} PharaohBuyerPlayerStockpile;
_Static_assert(sizeof(PharaohBuyerPlayerStockpile)==0x49d8 &&
    offsetof(PharaohBuyerPlayerStockpile,stockpiled)==0x2a88,"native player layout");
typedef struct PharaohBuyerLoadContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    /* The same building pool. */
    const PharaohBazaarStockRecord *bazaars; /* 0x007999D8 */
    const PharaohBuyerPlayerStockpile *players; /* 0x00EA1870 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    PharaohWalkerCreateContext *create;
    PharaohStorageWithdrawContext *storage; /* 0x0045B570 with the current player */
    /* The same building pool. */
    volatile PharaohHouseEconomyRecord *granaries; /* 0x007999D8 */
    volatile PharaohGranaryResourceBank *granary_banks; /* 0x00EA60AC */
} PharaohBuyerLoadContext;
uint32_t pharaoh_buyer_spawn_goods_carriers(const PharaohBuyerLoadContext *,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor);
uint32_t pharaoh_buyer_spawn_food_carriers(const PharaohBuyerLoadContext *,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor);
uint32_t pharaoh_buyer_load_food(const PharaohBuyerLoadContext *,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot);
uint32_t pharaoh_buyer_load_goods(const PharaohBuyerLoadContext *,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot);
/* Callback adapters for batch01 PharaohBuyerDispatchContext. */
uint32_t pharaoh_buyer_load_food_callback(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
uint32_t pharaoh_buyer_load_goods_callback(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
#endif
