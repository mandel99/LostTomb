#include "pharaoh/commerce/buyer_dispatch.h"
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord, carried_goods) == 0x9c, "native categories");
_Static_assert(offsetof(PharaohWalkerQueryRecord, buyer_amounts) == 0xbc, "native amounts");

/* 0x00495CF0 */
uint32_t pharaoh_buyer_dispatch_food(const PharaohBuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot)
{
    const PharaohWalkerQueryRecord *w = &c->walkers[walker];
    int32_t amount = w->buyer_amounts[slot];
    int32_t category = w->carried_goods[slot];
    return c->load_food(c->user_data, walker, bazaar, source, category, amount, slot);
}
/* 0x00496010: lookup uses current walker, but passes the original first argument. */
uint32_t pharaoh_buyer_dispatch_goods(const PharaohBuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot)
{
    const PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    int32_t amount = w->buyer_amounts[slot];
    int32_t category = w->carried_goods[slot];
    return c->load_goods(c->user_data, walker, bazaar, source, category, amount, slot);
}
/* 0x00495DE0 */
void pharaoh_buyer_finish_shopping(const PharaohBuyerDispatchContext *c, int32_t walker)
{
    if (pharaoh_walker_has_any_value_bc(c->walkers, walker) != 0) {
        pharaoh_buyer_return_home(c->walkers, c->slot_walkers, walker);
    } else {
        c->walkers[walker].state = 2;
    }
}
