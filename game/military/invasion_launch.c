/* Invasion troop and boat spawning. */
#include "pharaoh/military/invasion_launch.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/walker/walker_action_ids.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/military/formation_ids.h"


static PharaohWalkerQueryRecord *walker(const PharaohInvasionLaunchContext *c, int32_t id)
{
    return (PharaohWalkerQueryRecord *)(void *)c->walkers + id;
}

/* formation_fields views the formation records from their home_y field (0x00BCBA00). */
static PharaohArmyFormation *formation_record(const PharaohInvasionLaunchContext *c, int32_t id)
{
    return (PharaohArmyFormation *)(void *)(c->formation_fields
        - offsetof(PharaohArmyFormation, home_y)) + id;
}

static void next_counter(const PharaohInvasionLaunchContext *c)
{
    ++*c->invasion_counter;
    if (*c->invasion_counter > 32000) {
        *c->invasion_counter = 1;
    }
}

static int32_t entry_direction(const PharaohInvasionLaunchContext *c, int32_t x, int32_t y)
{
    if (y == 0) {
        return 4;
    }
    if (y >= *c->map_height - 1) {
        return 0;
    }
    if (x == 0) {
        return 2;
    }
    return x < *c->map_width - 1 ? 4 : 6;
}

static void resolve_point(const PharaohInvasionLaunchContext *c, int32_t index, int32_t *x, int32_t *y)
{
    *x = c->point_x[index];
    *y = c->point_y[index];
    if (*x == -1 || *y == -1) {
        *x = *c->entry_x;
        *y = *c->entry_y;
    }
}

/* Up to 16 per formation: one group, two halves, or thirds. */
static int32_t split(int32_t total, int32_t sizes[4])
{
    if (total <= 0) {
        return 0;
    }
    if (total <= 0x10) {
        sizes[0] = total;
        return 1;
    }
    if (total <= 0x20) {
        sizes[1] = total / 2;
        sizes[0] = total - total / 2;
        return 2;
    }
    sizes[1] = sizes[2] = total / 3;
    sizes[0] = total - 2 * (total / 3);
    return 3;
}

static int32_t launch_by_sea(const PharaohInvasionLaunchContext *c,
    const PharaohInvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event, const PharaohScenarioEvent *e)
{
    int32_t sea_x[3] = {0}, sea_y[3] = {0}, count = 0, index, x, y, direction, tile, boats;
    int32_t pick = 0, px, py;

    if (size >= 0x96) {
        size = 0x96;
    }
    next_counter(c);
    for (int32_t i = 0; i < 3; ++i) {
        if (c->sea_points[i] != -1) {
            sea_x[count] = c->sea_points[i];
            sea_y[count] = c->sea_points[i + 3];
            ++count;
        }
    }
    index = point - 1;
    for (int32_t tries = 8; tries < 0x10 && c->point_x[index] == -1; ++tries) {
        if (++index > 0x0f) {
            index = 8;
        }
    }
    resolve_point(c, index, &x, &y);
    direction = entry_direction(c, x, y);
    tile = *c->map_grid_start + y * 0xe4 + x;
    /* The native reads BYTE +0x36 through a null record for an invalid
       event index: an access fault. */
    if (event != 0x8c && e == NULL) {
        o->null_event_fault(o->user_data);
        return 0;
    }
    boats = event == 0x8c ? size / 4 : e->invasion_ship_count;
    for (int32_t i = 0; i < boats; ++i) {
        int32_t id;
        PharaohWalkerQueryRecord *w;
        if (kind == InvasionNationEgyptian) {
            id = o->create_walker(o->user_data, 0, 100, x, y, direction);
        } else {
            int32_t fx = x, fy = y;
            o->free_water_tile(o->user_data, &fx, &fy);
            id = o->create_walker(o->user_data, 0, 0x5d, fx, fy, direction);
        }
        w = walker(c, id);
        w->reserved_00d = 0;
        w->action_state = InvaderWarshipActionWaiting;
        w->wait_ticks = (int16_t)(i * 25 + 10);
        o->name_walker(o->user_data, id);
        w->is_ghost = 1;
        w->is_boat = 1;
        w->cart_image_id = 0;
        o->init_combat(o->user_data, id);
        w->wait_ticks_next_target = (uint8_t)*c->month;
    }
    if (count > 0) {
        pharaoh_random_generator_advance(&c->random);
        pick = (int32_t)(c->random.values->random_1_15_bit % (uint32_t)count);
    }
    if (size == 0) {
        return tile;
    }
    px = (int16_t)sea_x[pick];
    py = (int16_t)sea_y[pick];
    for (int32_t boat = 0; size != 0; ++boat) {
        int32_t load, id, fx = x, fy = y;
        PharaohWalkerQueryRecord *w;
        if (size >= 0x10) {
            load = 0x10;
            size -= 0x10;
        } else {
            load = size;
            size = 0;
        }
        o->free_water_tile(o->user_data, &fx, &fy);
        id = o->create_walker(o->user_data, 0, kind == InvasionNationEgyptian ? WalkerTypeEgyptianTransport : WalkerTypeEnemyTransport, fx, fy, direction);
        w = walker(c, id);
        w->ship_landing_x = (int16_t)(px);
        w->ship_landing_y = (int16_t)(py);
        w->reserved_00d = 0;
        w->action_state = InvaderTransportActionWaiting;
        w->wait_ticks = (int16_t)(boat * 40 + 10);
        o->name_walker(o->user_data, id);
        w->is_ghost = 1;
        w->is_boat = 1;
        w->cart_image_id = 0;
        o->init_transport(o->user_data, id);
        w->transport_state_130 = 1;
        w->invasion_soldiers = load;
        w->invasion_sequence = *c->invasion_counter;
        w->invasion_nation = kind;
        w->invasion_formation_param = target;
        w->invasion_event_17c = event;
    }
    return tile;
}

int32_t pharaoh_invasion_launch(const PharaohInvasionLaunchContext *c,
    const PharaohInvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event)
{
    PharaohScenarioEvent *e = NULL;
    int32_t groups[3], sizes[3][4], total, b, a, x, y, direction, tile, spawned = 0;
    uint32_t terrain;

    if (event >= 0 && event < *c->event_count) {
        e = (PharaohScenarioEvent *)(void *)c->events + event;
        e->is_active = 1;
    }
    if (point >= 9 && point <= 0x10 && kind != InvasionNationBedouin) {
        return launch_by_sea(c, o, kind, size, point, target, event, e);
    }
    total = pharaoh_adjust_by_percentage(size, c->difficulty_percent[*c->difficulty]);
    if (total >= 0x96) {
        total = 0x96;
    }
    next_counter(c);
    if (kind == InvasionNationEgyptian) {
        (void)pharaoh_adjust_by_percentage(total, *c->kingdom_percent_a);
        b = pharaoh_adjust_by_percentage(total, *c->kingdom_percent_b);
        a = pharaoh_adjust_by_percentage(total, *c->kingdom_percent_c);
    } else if (kind == InvasionNationBedouin) {
        (void)pharaoh_adjust_by_percentage(total, *c->pharaoh_percent);
        b = pharaoh_adjust_by_percentage(total, 0);
        a = pharaoh_adjust_by_percentage(total, 0);
    } else {
        (void)pharaoh_adjust_by_percentage(total, *c->enemy_percent_a);
        b = pharaoh_adjust_by_percentage(total, *c->enemy_percent_b);
        a = pharaoh_adjust_by_percentage(total, *c->enemy_percent_c);
    }
    memset(sizes, 0, sizeof sizes);
    groups[0] = split(total - a - b, sizes[0]);
    groups[1] = split(b, sizes[1]);
    groups[2] = split(a, sizes[2]);
    if (kind == 0x0b) {
        x = *c->exit_x;
        y = *c->exit_y;
        if (x == -1 || y == -1) {
            x = *c->entry_x;
            y = *c->entry_y;
        }
    } else {
        int32_t valid = 0, index;
        for (int32_t i = 0; i < 8; ++i) {
            if (c->point_x[i] != -1) {
                ++valid;
            }
        }
        if (point == 8) {
            const uint32_t r = c->random.values->random_1_7_bit;
            index = (int32_t)(valid <= 2 ? r & 1u : valid <= 4 ? r & 3u : r & 7u);
        } else {
            index = point - 1;
        }
        for (int32_t tries = 0; tries < 8 && c->point_x[index] == -1; ++tries) {
            if (++index >= 8) {
                index = 0;
            }
        }
        resolve_point(c, index, &x, &y);
    }
    direction = entry_direction(c, x, y);
    tile = *c->map_grid_start + y * 0xe4 + x;
    terrain = c->terrain[tile];
    if ((terrain & 0x203u) != 0) {
        return -1;
    }
    if ((terrain & TerrainFlagWater) != 0) {
        if ((terrain & TerrainFlagRoad) == 0) {
            return -1;
        }
    } else if ((terrain & TerrainMaskBuildingCanalWallGatehouse) != 0) {
        o->collapse_cell(o->user_data, x, y, tile);
    }
    for (int32_t g = 0; g < 3; ++g) {
        int32_t type, rank = FormationLayoutEnemyDoubleLine;
        if (groups[g] <= 0) {
            continue;
        }
        if (kind == InvasionNationEgyptian) {
            type = g == 1 ? WalkerTypeEgyptianArcher : g == 2 ? WalkerTypeEgyptianChariot : WalkerTypeEgyptianInfantry;
        } else if (kind == InvasionNationBedouin) {
            type = WalkerTypeBedouinInfantry;
            rank = FormationLayoutMob;
        } else {
            type = g == 1 ? WalkerTypeEnemyArcher : g == 2 ? WalkerTypeEnemyChariot : WalkerTypeEnemyInfantry;
        }
        for (int32_t k = 0; k < groups[g]; ++k) {
            const int32_t formation = o->allocate_formation(o->user_data, type, rank, direction, x, y);
            PharaohArmyFormation *f;
            if (formation <= 0) {
                continue;
            }
            f = formation_record(c, formation);
            f->attack_type = (int16_t)target;
            f->orientation = (uint8_t)direction;
            f->invasion_kind = (uint8_t)kind;
            f->invasion_id = (int16_t)event;
            f->invasion_sequence = (int16_t)*c->invasion_counter;
            for (int32_t j = 0; j < sizes[g][k]; ++j) {
                const int32_t id = o->create_walker(o->user_data, 0, type, x, y, direction);
                PharaohWalkerQueryRecord *w = walker(c, id);
                w->reserved_00d = 0;
                w->action_state = EnemyActionRegrouping;
                w->wait_ticks = (int16_t)((j + spawned * 20 + 1) * 10);
                w->formation_id_60 = (int16_t)(formation);
                o->name_walker(o->user_data, id);
                w->is_ghost = 1;
            }
            ++spawned;
        }
    }
    return tile;
}
