#include "pharaoh/military/enemy_queries.h"

#include <string.h>
#include "pharaoh/scenario/player_record.h"

enum {
    GridStride = 228,
    WalkerStateAlive = 1, WalkerActionCorpse = 4, WalkerActionAttack = 5,
    EnemyActionInitial = 9, FormationMaximumWalkers = 16, MaximumLegions = 6,
    StrengthRings = 6, MaximumStrengthRadius = 7, SoldiersPerRing = 3,
    WalkerTypeArcher = 11, WalkerTypeCharioteer = 13, ProtectionBonus = 2,
    EnemyTypeFirst = 43, EnemyTypeLast = 53, WalkerTypeKingdomSoldier = 57,
    EnemyTypeEgyptianInfantry = 54, EnemyTypeEgyptianArcher = 55,
    EnemyTypeEgyptianChariot = 56, WalkerTypeBedouin = 99,
    MessageEnemiesLeaving = 304, WalkerRecordCount = 2000,
    AttackTypeRandom = 4, AttackListLength = 100, AttackStartDistance = 10000,
    BuildingStateInUse = 1, BuildingRecordCount = 4000,
    BuildingStorageYard = 72, BuildingStorageYardUpper = 193,
    StrengthSize = 0xCB10
};

/* Complete C translation of Pharaoh.exe 0x004B9F90. */
void pharaoh_set_enemies_fleeing(const PharaohEnemyQueryContext *c)
{
    int32_t *const left_cell = (int32_t *)((uint8_t *)c->enemies_to_leave +
        *c->current_player * sizeof(PharaohScenarioPlayerRuntime));
    int32_t left = *left_cell, first = 0;
    if (left <= 0)
        return;
    for (int32_t id = 1; id < WalkerRecordCount; ++id) {
        PharaohWalkerQueryRecord *w = &c->walkers[id];
        const uint8_t type = w->type;
        if (w->state != WalkerStateAlive)
            continue;
        if (left <= 0)
            break;
        if ((type >= EnemyTypeFirst && type <= EnemyTypeLast) || type == WalkerTypeKingdomSoldier ||
            type == WalkerTypeBedouin || type == EnemyTypeEgyptianInfantry ||
            type == EnemyTypeEgyptianArcher || type == EnemyTypeEgyptianChariot) {
            --left;
            w->action_state = WalkerActionCorpse;
            if (first == 0)
                first = w->grid_offset;
        }
    }
    *left_cell = 0;
    *c->message_use_popup = 1;
    c->post_message(c->user_data, MessageEnemiesLeaving, 0, first, 0, 0);
}

/* Complete C translation of Pharaoh.exe 0x004BA040. */
void pharaoh_reset_enemy_walkers(const PharaohEnemyQueryContext *c, int32_t formation_id)
{
    const PharaohEnemyFormation *f = &c->formations[formation_id];
    for (int32_t i = 0; i < FormationMaximumWalkers; ++i) {
        const int32_t id = f->walkers[i];
        if (id > 0) {
            PharaohWalkerQueryRecord *w = &c->walkers[id];
            if (w->action_state != WalkerActionAttack && w->action_state != WalkerActionCorpse) {
                w->action_state = EnemyActionInitial;
                w->wait_ticks = 0;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA180. */
__declspec(noinline) void pharaoh_add_soldier_strength(const PharaohEnemyQueryContext *c,
    int32_t x, int32_t y, int32_t radius, int32_t amount)
{
    int32_t x_min = x - radius, y_min = y - radius, x_max = x + radius, y_max = y + radius;
    int32_t grid, row_step;
    if (x_min < 0) x_min = 0;
    if (y_min < 0) y_min = 0;
    if (x_max >= *c->map_width) x_max = *c->map_width - 1;
    if (y_max >= *c->map_height) y_max = *c->map_height - 1;
    *c->map_result_y = y_min;
    grid = *c->grid_origin + y_min * GridStride + x_min;
    row_step = x_min - x_max + GridStride - 1;
    if (y_min > y_max)
        return;
    *c->map_result_y = y_max + 1;
    for (int32_t yy = y_min; yy <= y_max; ++yy) {
        *c->map_result_x = x_min;
        if (x_min <= x_max) {
            *c->map_result_x = x_max + 1;
            for (int32_t xx = x_min; xx <= x_max; ++xx, ++grid) {
                const uint8_t value = (uint8_t)(c->soldier_strength[grid] + amount);
                const int32_t walker = c->walker_grid[grid];
                c->soldier_strength[grid] = value;
                if (walker > 0 && c->walkers[walker].type >= WalkerTypeArcher &&
                    c->walkers[walker].type <= WalkerTypeCharioteer)
                    c->soldier_strength[grid] = (uint8_t)(value + ProtectionBonus);
            }
        }
        grid += row_step;
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA090. */
void pharaoh_update_soldier_strength(const PharaohEnemyQueryContext *c)
{
    memset(c->soldier_strength, 0, StrengthSize);
    for (int32_t id = 1; id <= MaximumLegions; ++id) {
        const PharaohEnemyFormation *f = &c->formations[id];
        if (f->in_use != 1 || f->is_legion == 0)
            continue;
        for (int32_t ring = 0; ring < StrengthRings; ++ring)
            if (f->num_walkers > ring * SoldiersPerRing)
                pharaoh_add_soldier_strength(c, f->x, f->y, MaximumStrengthRadius - ring, 1);
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA290. */
int32_t pharaoh_get_maximum_soldier_strength(const PharaohEnemyQueryContext *c,
    int32_t x, int32_t y, int32_t radius)
{
    int32_t x_min = x - radius, y_min = y - radius, x_max = x + radius, y_max = y + radius;
    int32_t best = 0, best_x = x, best_y = y, grid, row_step, yy;
    if (x_min < 0) x_min = 0;
    if (y_min < 0) y_min = 0;
    if (x_max >= *c->map_width) x_max = *c->map_width - 1;
    if (y_max >= *c->map_height) y_max = *c->map_height - 1;
    *c->map_result_y = y_min;
    grid = *c->grid_origin + y_min * GridStride + x_min;
    row_step = x_min - x_max + GridStride - 1;
    if (y_min > y_max)
        return 0;
    for (yy = y_min; yy <= y_max; ++yy) {
        int32_t xx = x_min;
        *c->map_result_x = x_min;
        if (x_min <= x_max) {
            for (; xx <= x_max; ++xx, ++grid) {
                if (c->routing_distance[grid] > 0 && c->soldier_strength[grid] > best) {
                    best = c->soldier_strength[grid];
                    best_x = xx;
                    best_y = yy;
                }
            }
            *c->map_result_x = xx;
        }
        grid += row_step;
    }
    *c->map_result_y = yy;
    if (best <= 0)
        return 0;
    *c->map_result_y = best_y;
    *c->map_result_x = best_x;
    return 1;
}

/* One pass of the target search over all buildings in use. */
static void find_target(const PharaohEnemyQueryContext *c, const PharaohEnemyFormation *f,
    const int16_t *types, int32_t *best_index, int32_t *best_distance, int32_t *best_id)
{
    for (int32_t id = 1; id < BuildingRecordCount; ++id) {
        const PharaohEnemyTargetBuilding *b = &c->buildings[id];
        if (b->state != BuildingStateInUse || c->soldier_strength[b->grid_offset] != 0 ||
            c->routing_distance[b->grid_offset] <= 0)
            continue;
        for (int32_t i = 0; i <= *best_index && i < AttackListLength; ++i) {
            int32_t dx, dy, distance;
            if (types[i] == 0)
                break;
            if (b->type != types[i])
                continue;
            dx = f->x > b->x ? f->x - b->x : (f->x < b->x ? b->x - f->x : 0);
            dy = f->y > b->y ? f->y - b->y : (f->y < b->y ? b->y - f->y : 0);
            *c->target_distance_x = dx;
            *c->target_distance_y = dy;
            distance = dx >= dy ? dx : dy;
            if (i < *best_index) {
                *best_index = i;
                *best_distance = distance;
                *best_id = id;
            } else if (distance < *best_distance) {
                *best_distance = distance;
                *best_id = id;
            }
            break;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA3B0. */
uint8_t pharaoh_set_enemy_target_building(const PharaohEnemyQueryContext *c, int32_t formation_id)
{
    PharaohEnemyFormation *f = &c->formations[formation_id];
    int32_t kind = f->attack_type, best_index = AttackListLength;
    int32_t best_distance = AttackStartDistance, best_id = 0;
    const PharaohEnemyTargetBuilding *b;
    if (kind == AttackTypeRandom)
        kind = (int32_t)(pharaoh_crt_random_next(c->crt_random) & 3u);
    c->build_enemy_routing(c->user_data, f->x, f->y, -2, -2);
    find_target(c, f, c->attack_priority + kind * AttackListLength, &best_index, &best_distance, &best_id);
    if (best_id <= 0) {
        find_target(c, f, c->attack_fallback, &best_index, &best_distance, &best_id);
        if (best_id <= 0)
            return 0;
    }
    b = &c->buildings[best_id];
    if (b->type == BuildingStorageYard || b->type == BuildingStorageYardUpper) {
        f->destination_x = (int16_t)(b->x + 1);
        f->destination_y = b->y;
        f->destination_building_id = (int16_t)(best_id + 1);
    } else {
        f->destination_x = b->x;
        f->destination_y = b->y;
        f->destination_building_id = (int16_t)best_id;
    }
    return 1;
}
