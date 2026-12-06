#include "pharaoh/commerce/buyer_dispatch.h"
#include <string.h>
_Static_assert(offsetof(PharaohWalkerQueryRecord, carried_goods) == 0x9c, "native categories");
_Static_assert(offsetof(PharaohWalkerQueryRecord, buyer_amounts) == 0xbc, "native amounts");

/* The original addresses are indexed by walker*0x184 + slot*4. */
static int32_t read_slot(const PharaohWalkerQueryRecord *w, size_t offset, int32_t slot)
{
    int32_t value;
    memcpy(&value, (const uint8_t *)w + offset + (size_t)slot * 4u, sizeof value);
    return value;
}
/* 0x00495CF0 */
uint32_t pharaoh_buyer_dispatch_food(const PharaohBuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot)
{
    const PharaohWalkerQueryRecord *w = &c->walkers[walker];
    int32_t amount = read_slot(w, 0xbc, slot);
    int32_t category = read_slot(w, 0x9c, slot);
    return c->load_food(c->user_data, walker, bazaar, source, category, amount, slot);
}
/* 0x00496010: lookup uses current walker, but passes the original first argument. */
uint32_t pharaoh_buyer_dispatch_goods(const PharaohBuyerDispatchContext *c,
    int32_t walker, int32_t bazaar, int32_t source, int32_t slot)
{
    const PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    int32_t amount = read_slot(w, 0xbc, slot);
    int32_t category = read_slot(w, 0x9c, slot);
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
