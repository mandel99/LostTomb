#ifndef PHARAOH_COMMERCE_BUYER_DISPATCH_H
#define PHARAOH_COMMERCE_BUYER_DISPATCH_H
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohBuyerDispatchContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *slot_walkers; /* 0x00D04E58, via 0x00495D30 -> 0x004B3250 */
    const int32_t *current_walker; /* 0x00D056F8 */
    void *user_data;
    uint32_t (*load_food)(void *, int32_t walker, int32_t bazaar, int32_t source,
        int32_t category, int32_t amount, int32_t slot); /* 0x00496C70 */
    uint32_t (*load_goods)(void *, int32_t walker, int32_t bazaar, int32_t source,
        int32_t category, int32_t amount, int32_t slot); /* 0x00496DE0 */
} PharaohBuyerDispatchContext;
uint32_t pharaoh_buyer_dispatch_food(const PharaohBuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot); /* 0x00495CF0 */
uint32_t pharaoh_buyer_dispatch_goods(const PharaohBuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot); /* 0x00496010 */
void pharaoh_buyer_finish_shopping(const PharaohBuyerDispatchContext *c, int32_t walker); /* 0x00495DE0 */
#endif
