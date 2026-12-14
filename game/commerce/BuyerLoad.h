#pragma once
#include "commerce/StorageQueries.h"
#include "commerce/StorageWithdraw.h"
#include "population/HouseEconomy.h"
#include "walker/Create.h"
typedef struct BuyerPlayerStockpile {
    uint8_t reserved0000[0x2a88];
    int32_t stockpiled[36];
    uint8_t reserved2b18[0x49d8-0x2b18];
} BuyerPlayerStockpile;
_Static_assert(sizeof(BuyerPlayerStockpile)==0x49d8 &&
    offsetof(BuyerPlayerStockpile,stockpiled)==0x2a88,"native player layout");
typedef struct BuyerLoadContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    /* The same building pool. */
    const BazaarStockRecord *bazaars; /* 0x007999D8 */
    const BuyerPlayerStockpile *players; /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    WalkerCreateContext *create;
    StorageWithdrawContext *storage; /* 0x0045B570 with the current player */
    /* The same building pool. */
    volatile HouseEconomyRecord *granaries; /* 0x007999D8 */
    volatile GranaryResourceBank *granaryBanks; /* 0x00EA60AC */
} BuyerLoadContext;
uint32_t BuyerSpawnGoodsCarriers(const BuyerLoadContext *,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor);
uint32_t BuyerSpawnFoodCarriers(const BuyerLoadContext *,int32_t resource,int32_t loads,int32_t walker,int32_t bazaar,int32_t source,int32_t predecessor);
uint32_t BuyerLoadFood(const BuyerLoadContext *,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot);
uint32_t BuyerLoadGoods(const BuyerLoadContext *,int32_t walker,int32_t bazaar,int32_t source,int32_t category,int32_t committed,int32_t slot);
/* Callback adapters for batch01 BuyerDispatchContext. */
uint32_t BuyerLoadFoodCallback(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
uint32_t BuyerLoadGoodsCallback(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
