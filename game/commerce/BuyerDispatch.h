#pragma once
#include "walker/RecordQueries.h"
typedef struct BuyerDispatchContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *slotWalkers; /* 0x00D04E58, via 0x00495D30 -> 0x004B3250 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    void *userData;
    uint32_t (*loadFood)(void *, int32_t walker, int32_t bazaar, int32_t source,
        int32_t category, int32_t amount, int32_t slot); /* 0x00496C70 */
    uint32_t (*loadGoods)(void *, int32_t walker, int32_t bazaar, int32_t source,
        int32_t category, int32_t amount, int32_t slot); /* 0x00496DE0 */
} BuyerDispatchContext;
uint32_t BuyerDispatchFood(const BuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot); /* 0x00495CF0 */
uint32_t BuyerDispatchGoods(const BuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot); /* 0x00496010 */
void BuyerFinishShopping(const BuyerDispatchContext *c, int32_t walker); /* 0x00495DE0 */
