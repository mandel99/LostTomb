/* Monument guild walker spawners (Pharaoh.exe 0x004612C0..0x00461720). */
#include "pharaoh/monuments/guild_spawners.h"

#include "pharaoh/core/native_field_view.h"
#include "pharaoh/core/percentage_scale.h"

enum {
    B_OWNER = 0x01, B_SIZE = 0x03, B_X = 0x06, B_Y = 0x08, B_TYPE = 0x10, B_DAMAGE = 0x18,
    B_SPAWN_DELAY = 0x32, B_LOADS = 0x3c, B_WORKERS = 0x40, B_STOCK = 0x54,
    B_WALKERS = 0xa6, B_STATUS = 0xc3, B_PAINT = 0xcc,
    W_X = 0x14, W_Y = 0x16, W_WAIT = 0x36, W_ACTION = 0x38, W_44 = 0x44, W_HOME = 0x5a,
    W_GHOST = 0x65, M_LABORERS = 0x14
};

static uint8_t *building(PharaohGuildSpawnContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->buildings, PHARAOH_NV_BUILDING_STRIDE, id);
}

static uint8_t *walker(PharaohGuildSpawnContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->walkers, PHARAOH_NV_WALKER_STRIDE, id);
}

/* Common prologue; returns the allowed walker count or 0. min_one keeps the
   0x004612C0 quirk in which 1..24 percent still allows one walker. */
static int32_t allowed_walkers(PharaohGuildSpawnContext *c, uint8_t *b, int32_t id, int min_one)
{
    int32_t pct;
    if (pharaoh_nv_i16(b, B_DAMAGE) < 1)
        pharaoh_nv_set_u8(b, B_STATUS, 2);
    if (!c->has_road_access(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y),
            pharaoh_nv_u8(b, B_SIZE)))
        return 0;
    if (pharaoh_nv_i16(b, B_DAMAGE) <= 0x32)
        c->spawn_floodplain_walker(c->user, id);
    pct = pharaoh_scale_value_to_percent(pharaoh_nv_i16(b, B_WORKERS),
        pharaoh_nv_i32(c->models, (size_t)pharaoh_nv_i16(b, B_TYPE) * PHARAOH_NV_MODEL_STRIDE +
            M_LABORERS)).value;
    if (pct >= 100) return 4;
    if (pct >= 0x4b) return 3;
    if (pct >= 0x32) return 2;
    if (pct >= 0x19) return 1;
    return min_one && pct >= 1 ? 1 : 0;
}

/* Count gate: the native code clears the spawn delay between two equal checks. */
static int may_spawn(uint8_t *b, int32_t allowed)
{
    if (allowed == 0 || pharaoh_nv_u8(b, B_WALKERS) >= allowed)
        return 0;
    pharaoh_nv_set_u8(b, B_SPAWN_DELAY, 0);
    return pharaoh_nv_u8(b, B_WALKERS) < allowed;
}

static int32_t create(PharaohGuildSpawnContext *c, uint8_t *b, int32_t id, int32_t type)
{
    const int32_t w = c->create_walker(c->user, pharaoh_nv_u8(b, B_OWNER), type, *c->road_x,
        *c->road_y, 0);
    uint8_t *r = walker(c, w);
    pharaoh_nv_set_u8(r, W_ACTION, 8);
    pharaoh_nv_set_i16(r, W_HOME, (int16_t)id);
    pharaoh_nv_set_i16(r, W_WAIT, 0);
    return w;
}

/* Dispatch tail shared by 0x004612C0 and 0x00461720: claim the job, consume
   100 units of the counter at offset and clear the current walker +0x44. */
static void dispatch(PharaohGuildSpawnContext *c, uint8_t *b, int32_t w, size_t offset,
    int clear_stock)
{
    pharaoh_nv_set_u8(walker(c, w), W_ACTION, 9);
    c->detach_slot_link(c->user, w);
    if (clear_stock)
        pharaoh_nv_set_i16(b, B_STOCK, 0);
    pharaoh_nv_set_i16(b, offset, (int16_t)(pharaoh_nv_i16(b, offset) - 100));
    pharaoh_nv_set_i16(walker(c, *c->current_walker), W_44, 0);
    if (pharaoh_nv_i16(b, offset) < 0)
        pharaoh_nv_set_i16(b, offset, 0);
}

static void make_ghost(PharaohGuildSpawnContext *c, int32_t w)
{
    pharaoh_nv_set_u8(walker(c, w), W_GHOST, 1);
    pharaoh_nv_set_u8(walker(c, w), W_ACTION, 4);
}

void pharaoh_guild_spawn_monument_worker(PharaohGuildSpawnContext *c, int32_t building_id)
{
    uint8_t *b = building(c, building_id);
    int32_t w;
    if (!may_spawn(b, allowed_walkers(c, b, building_id, 1)) || pharaoh_nv_i16(b, B_STOCK) < 400)
        return;
    w = create(c, b, building_id, 0x4f);
    pharaoh_nv_set_u8(b, B_WALKERS, (uint8_t)(pharaoh_nv_u8(b, B_WALKERS) + 1));
    c->set_patrol_target(c->user, w);
    pharaoh_nv_set_i16(walker(c, w), W_44, 0);
    if (c->find_monument_job(c->user, pharaoh_nv_i16(walker(c, w), W_X),
            pharaoh_nv_i16(walker(c, w), W_Y), w))
        dispatch(c, b, w, B_LOADS, 1);
    else
        make_ghost(c, w);
}

static void spawn_simple(PharaohGuildSpawnContext *c, int32_t building_id, int32_t type,
    int clear_loads)
{
    uint8_t *b = building(c, building_id);
    int32_t w;
    if (!may_spawn(b, allowed_walkers(c, b, building_id, 0)))
        return;
    w = create(c, b, building_id, type);
    c->set_patrol_target(c->user, w);
    pharaoh_nv_set_i16(walker(c, w), W_44, 0);
    pharaoh_nv_set_u8(b, B_WALKERS, (uint8_t)(pharaoh_nv_u8(b, B_WALKERS) + 1));
    pharaoh_nv_set_i16(b, B_STOCK, 0);
    if (clear_loads)
        pharaoh_nv_set_i16(b, B_LOADS, 0);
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
    uint8_t *b = building(c, building_id);
    int32_t w;
    if (!may_spawn(b, allowed_walkers(c, b, building_id, 0)))
        return;
    w = create(c, b, building_id, 0x6c);
    c->set_patrol_target(c->user, w);
    pharaoh_nv_set_i16(walker(c, w), W_44, 0);
    pharaoh_nv_set_u8(b, B_WALKERS, (uint8_t)(pharaoh_nv_u8(b, B_WALKERS) + 1));
    pharaoh_nv_set_i16(b, B_STOCK, 0);
    if (pharaoh_nv_i16(b, B_PAINT) > 99 && c->find_paint_task(c->user,
            pharaoh_nv_i16(walker(c, w), W_X), pharaoh_nv_i16(walker(c, w), W_Y), w)) {
        dispatch(c, b, w, B_PAINT, 0);
        return;
    }
    if (pharaoh_nv_i16(b, B_LOADS) > 99 && c->find_lamp_task(c->user,
            pharaoh_nv_i16(walker(c, w), W_X), pharaoh_nv_i16(walker(c, w), W_Y), w)) {
        dispatch(c, b, w, B_LOADS, 0);
        return;
    }
    make_ghost(c, w);
}
