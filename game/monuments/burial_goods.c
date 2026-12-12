/* Burial provisions dialog (window 0x4C) of the monuments overseer. */
#include "pharaoh/monuments/burial_goods.h"
#include "pharaoh/commerce/resource_ids.h"

#include <string.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/monuments/provision_kinds.h"
#include "pharaoh/ui/monument_tokens.h"
#include "pharaoh/ui/window_ids.h"

static const PharaohScenarioPlayerRuntime *crec(const uint8_t *player)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)player;
}

static PharaohScenarioPlayerRuntime *rec(uint8_t *player)
{
    return (PharaohScenarioPlayerRuntime *)(void *)player;
}

static int32_t stored_loads(const uint8_t *player, int32_t resource)
{
    return (int32_t)crec(player)->resources_stored[resource] / 100;
}

/* Complete C translation of Pharaoh.exe 0x0040CD30. */
int32_t MonumentsOverseerBurialGoodsResourceAt(const int32_t *required, int32_t n)
{
    int32_t count = 0;
    if (pharaoh_monument_count_provision_kinds(required, 0) == 0) return 0;
    for (int32_t resource = 1; resource < BURIAL_GOODS_KIND_COUNT; ++resource) {
        if (required[resource] > 0) ++count;
        if (count == n) return resource;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0040AE00. */
void MonumentsOverseerBurialGoodsShow(uint8_t *current_window, uint8_t *redraw_requested)
{
    *current_window = WindowBurialProvisions;
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040CD70. Goods counted one by one
   (resources 10, 24, 25, 26, 28, 30, 35 and 36) need one stored unit, the others
   a full load of 100. */
void MonumentsOverseerBurialGoodsOpen(const MonumentsOverseerBurialGoodsContext *c)
{
    const int32_t resource =
        MonumentsOverseerBurialGoodsResourceAt(c->required, c->button_parameter + 1);
    if (resource == ResourceNone) return;
    const int32_t delivered = c->delivered[resource];
    const int32_t remaining = c->required[resource] - delivered;
    int32_t unit = 100;
    switch (resource) {
    case ResourceWeapons: case ResourcePlainStone: case ResourceLimestone: case ResourceGranite: case ResourceChariots: case ResourceSandstone: case ResourceMarble: case ResourceDeben:
        unit = 1;
        break;
    default:
        break;
    }
    if (remaining <= 0) {
        c->popup_open(c->user_data, BURIAL_GOODS_POPUP_ALL_DELIVERED, 0);
        return;
    }
    if ((int32_t)crec(c->player)->resources_stored[resource] < unit) {
        c->popup_open(c->user_data, BURIAL_GOODS_POPUP_NOT_ENOUGH, 1);
        return;
    }
    rec(c->player)->burial_goods_resource = resource;
    rec(c->player)->burial_goods_delivered = delivered;
    rec(c->player)->burial_goods_amount = 0;
    MonumentsOverseerBurialGoodsShow(c->current_window, c->redraw_requested);
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B380. */
void MonumentsOverseerBurialGoodsBack(const MonumentsOverseerBurialGoodsContext *c)
{
    *c->current_window = WindowAdvisors;
    *c->redraw_requested = 1;
    c->delivered[crec(c->player)->burial_goods_resource] =
        crec(c->player)->burial_goods_delivered;
}

/* Complete C translation of Pharaoh.exe 0x0040B1F0. A tomb part (subtype != 0)
   only redraws; the tomb itself is marked complete (stage 1) at 100 percent. */
void MonumentsOverseerBurialGoodsConsumeGoods(const MonumentsOverseerBurialGoodsSendContext *c)
{
    uint8_t *const player = c->dialog.player;
    const int32_t resource = crec(player)->burial_goods_resource;
    const int32_t amount = crec(player)->burial_goods_amount;
    c->dialog.delivered[resource] += amount;
    (void)c->withdraw(c->user_data, c->player_id, resource, amount * 100);
    if (c->resources_complete(c->user_data) != 0) {
        for (int32_t id = 1; id <= *c->building_count; ++id) {
            PharaohBuildingTypeRecord *const b = &c->buildings[id];
            int32_t (*progress)(void *, int32_t, int32_t *) = NULL;
            switch (b->building_type) {
            case PHARAOH_MONUMENT_SMALL_ROYAL_TOMB: progress = c->small_tomb_progress; break;
            case PHARAOH_MONUMENT_MEDIUM_ROYAL_TOMB: progress = c->medium_tomb_progress; break;
            case PHARAOH_MONUMENT_LARGE_ROYAL_TOMB: progress = c->large_tomb_progress; break;
            case PHARAOH_MONUMENT_GRAND_ROYAL_TOMB: progress = c->grand_tomb_progress; break;
            default: continue;
            }
            if (b->subtype != 0) {
                c->tomb_update_map(c->user_data, id);
            } else if (progress(c->user_data, id, NULL) == 100) {
                b->monument_stage = 1;
                c->tomb_update_map(c->user_data, id);
            }
        }
        c->map_refresh(c->user_data);
    }
    *c->dialog.current_window = WindowAdvisors;
    *c->dialog.redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B3B0. */
void MonumentsOverseerBurialGoodsSelectAll(const MonumentsOverseerBurialGoodsContext *c)
{
    const int32_t resource = crec(c->player)->burial_goods_resource;
    const int32_t remaining = c->required[resource] - c->delivered[resource];
    const int32_t loads = stored_loads(c->player, resource);
    rec(c->player)->burial_goods_amount = remaining < loads ? remaining : loads;
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B420. */
void MonumentsOverseerBurialGoodsIncrease(const MonumentsOverseerBurialGoodsContext *c)
{
    const int32_t resource = crec(c->player)->burial_goods_resource;
    const int32_t amount = crec(c->player)->burial_goods_amount + 1;
    const int32_t remaining = c->required[resource] - c->delivered[resource];
    const int32_t loads = stored_loads(c->player, resource);
    const int32_t limit = loads < remaining ? loads : remaining;
    rec(c->player)->burial_goods_amount = amount < limit ? amount : limit;
    *c->redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x0040B4B0. */
void MonumentsOverseerBurialGoodsDecrease(const MonumentsOverseerBurialGoodsContext *c)
{
    if (*c->left_pressed != 0) {
        const int32_t amount = crec(c->player)->burial_goods_amount;
        if (amount > 0) rec(c->player)->burial_goods_amount = amount - 1;
    }
    *c->redraw_requested = 1;
}
