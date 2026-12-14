#include "commerce/BuyerDispatch.h"
#include <string.h>
#include "walker/WalkerStateIds.h"
_Static_assert(offsetof(WalkerQueryRecord, carriedGoods) == 0x9c, "native categories");
_Static_assert(offsetof(WalkerQueryRecord, buyerAmounts) == 0xbc, "native amounts");

/* 0x00495CF0 */
uint32_t BuyerDispatchFood(const BuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot)
{
    const WalkerQueryRecord *w = &c->walkers[walker];
    int32_t amount = w->buyerAmounts[slot];
    int32_t category = w->carriedGoods[slot];
    return c->loadFood(c->userData, walker, bazaar, source, category, amount, slot);
}
/* 0x00496010: lookup uses current walker, but passes the original first argument. */
uint32_t BuyerDispatchGoods(const BuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot)
{
    const WalkerQueryRecord *w = &c->walkers[*c->currentWalker];
    int32_t amount = w->buyerAmounts[slot];
    int32_t category = w->carriedGoods[slot];
    return c->loadGoods(c->userData, walker, bazaar, source, category, amount, slot);
}
/* 0x00495DE0 */
void BuyerFinishShopping(const BuyerDispatchContext *c, int32_t walker)
{
    if (WalkerHasAnyValueBc(c->walkers, walker) != 0) {
        BuyerReturnHome(c->walkers, c->slotWalkers, walker);
    } else {
        c->walkers[walker].state = WalkerStateDead;
    }
}
