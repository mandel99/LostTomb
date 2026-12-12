/* Monument guild walker spawners (Pharaoh.exe 0x004612C0..0x00461720). */
#include "pharaoh/monuments/guild_spawners.h"
#include "pharaoh/walker/walker_action_ids.h"

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/core/percentage_scale.h"

static PharaohBuildingTypeRecord *building(PharaohGuildSpawnContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static PharaohWalkerQueryRecord *walker(PharaohGuildSpawnContext *c, int32_t id)
{
    return (PharaohWalkerQueryRecord *)(void *)c->walkers + id;
}

/* Common prologue; returns the allowed walker count or 0. min_one keeps the
   0x004612C0 quirk in which 1..24 percent still allows one walker. */
static int32_t allowed_walkers(PharaohGuildSpawnContext *c, PharaohBuildingTypeRecord *b, int32_t id, int min_one)
{
    int32_t pct;
    if (b->houses_covered < 1)
        b->native_c3 = 2;
    if (!c->has_road_access(c->user, b->x, b->y,
            b->size))
        return 0;
    if (b->houses_covered <= 0x32)
        c->spawn_floodplain_walker(c->user, id);
    pct = pharaoh_scale_value_to_percent(b->num_workers,
        ((const PharaohBuildingModelRecord *)(const void *)c->models)[b->building_type].laborers).value;
    if (pct >= 100) return 4;
    if (pct >= 0x4b) return 3;
    if (pct >= 0x32) return 2;
    if (pct >= 0x19) return 1;
    return min_one && pct >= 1 ? 1 : 0;
}

/* Count gate: the native code clears the spawn delay between two equal checks. */
static int may_spawn(PharaohBuildingTypeRecord *b, int32_t allowed)
{
    if (allowed == 0 || b->runtime_value_a6 >= allowed)
        return 0;
    b->walker_spawn_delay = 0;
    return b->runtime_value_a6 < allowed;
}

static int32_t create(PharaohGuildSpawnContext *c, PharaohBuildingTypeRecord *b, int32_t id, int32_t type)
{
    const int32_t w = c->create_walker(c->user, b->player, type, *c->road_x,
        *c->road_y, 0);
    PharaohWalkerQueryRecord *r = walker(c, w);
    r->action_state = 8;
    r->building_id = (int16_t)id;
    r->wait_ticks = 0;
    return w;
}

/* Dispatch tail shared by 0x004612C0 and 0x00461720: claim the job, consume
   100 units of `counter` and clear the current walker's roam length. */
static void dispatch(PharaohGuildSpawnContext *c, PharaohBuildingTypeRecord *b, int32_t w,
    int16_t *counter, int clear_stock)
{
    walker(c, w)->action_state = 9;
    c->detach_slot_link(c->user, w);
    if (clear_stock)
        b->guild_material_stock = 0;
    *counter = (int16_t)(*counter - 100);
    walker(c, *c->current_walker)->roam_length = 0;
    if (*counter < 0)
        *counter = 0;
}

static void make_ghost(PharaohGuildSpawnContext *c, int32_t w)
{
    walker(c, w)->is_ghost = 1;
    walker(c, w)->action_state = WalkerActionDying;
}

void pharaoh_guild_spawn_monument_worker(PharaohGuildSpawnContext *c, int32_t building_id)
{
    PharaohBuildingTypeRecord *b = building(c, building_id);
    int32_t w;
    if (!may_spawn(b, allowed_walkers(c, b, building_id, 1)) || b->guild_material_stock < 400)
        return;
    w = create(c, b, building_id, 0x4f);
    b->runtime_value_a6 = (uint8_t)(b->runtime_value_a6 + 1);
    c->set_patrol_target(c->user, w);
    walker(c, w)->roam_length = 0;
    if (c->find_monument_job(c->user, walker(c, w)->x,
            walker(c, w)->y, w))
        dispatch(c, b, w, &b->storage_link_amount, 1);
    else
        make_ghost(c, w);
}

static void spawn_simple(PharaohGuildSpawnContext *c, int32_t building_id, int32_t type,
    int clear_loads)
{
    PharaohBuildingTypeRecord *b = building(c, building_id);
    int32_t w;
    if (!may_spawn(b, allowed_walkers(c, b, building_id, 0)))
        return;
    w = create(c, b, building_id, type);
    c->set_patrol_target(c->user, w);
    walker(c, w)->roam_length = 0;
    b->runtime_value_a6 = (uint8_t)(b->runtime_value_a6 + 1);
    b->guild_material_stock = 0;
    if (clear_loads)
        b->storage_link_amount = 0;
}

void pharaoh_guild_spawn_walker_51(PharaohGuildSpawnContext *c, int32_t building_id)
{
    spawn_simple(c, building_id, 0x51, 0);
}

void pharaoh_guild_spawn_walker_50(PharaohGuildSpawnContext *c, int32_t building_id)
{
    spawn_simple(c, building_id, 0x50, 1);
}

void pharaoh_guild_spawn_artisan(PharaohGuildSpawnContext *c, int32_t building_id)
{
    PharaohBuildingTypeRecord *b = building(c, building_id);
    int32_t w;
    if (!may_spawn(b, allowed_walkers(c, b, building_id, 0)))
        return;
    w = create(c, b, building_id, 0x6c);
    c->set_patrol_target(c->user, w);
    walker(c, w)->roam_length = 0;
    b->runtime_value_a6 = (uint8_t)(b->runtime_value_a6 + 1);
    b->guild_material_stock = 0;
    if (b->secondary_input_stock > 99 && c->find_paint_task(c->user,
            walker(c, w)->x, walker(c, w)->y, w)) {
        dispatch(c, b, w, &b->secondary_input_stock, 0);
        return;
    }
    if (b->storage_link_amount > 99 && c->find_lamp_task(c->user,
            walker(c, w)->x, walker(c, w)->y, w)) {
        dispatch(c, b, w, &b->storage_link_amount, 0);
        return;
    }
    make_ghost(c, w);
}
