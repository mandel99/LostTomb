/* Tile collapse and robbery losses (Pharaoh.exe 0x004690F0, 0x00469140, 0x00469F80). */
#include "pharaoh/city/cell_collapse.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    GRID_WIDTH = 228
};

static PharaohBuildingTypeRecord *building(PharaohCellCollapseContext *c, int32_t id)
{
    return (PharaohBuildingTypeRecord *)(void *)c->buildings + id;
}

static PharaohScenarioPlayerRuntime *player(PharaohCellCollapseContext *c)
{
    return (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
}

static void add_player(int32_t *cell, int32_t delta)
{
    *cell += delta;
}

void pharaoh_city_cell_add_heat(PharaohCellCollapseContext *c, int32_t cell, int32_t threshold)
{
    ++c->heat[cell];
    if (threshold < c->heat[cell])
        pharaoh_city_cell_collapse(c, (cell - *c->grid_start) % GRID_WIDTH,
            (cell - *c->grid_start) / GRID_WIDTH, cell);
}

static int keeps_property(int16_t type)
{
    switch (type) {
    case 10: case 11: case 0x36: case 0x37: case 0x39: case 0x3a: case 0x3b: case 0x51:
    case 0x5c: case 0xaa: case 0xab: case 0xac: case 0xad: case 200: case 0xc9: case 0xca:
        return 1;
    default:
        return 0;
    }
}

static void robbery_losses(PharaohCellCollapseContext *c, int32_t id)
{
    static const int32_t rates[5] = { 0, 15, 30, 60, 100 };
    const PharaohBuildingTypeRecord *records = (const PharaohBuildingTypeRecord *)c->buildings;
    int32_t amount;
    if (pharaoh_building_is_mansion(records, id)) {
        add_player(&player(c)->collapse_count, 1);
        amount = pharaoh_adjust_by_percentage(player(c)->personal_savings,
            rates[*c->difficulty]);
        if (amount != 0) {
            add_player(&player(c)->personal_savings, -amount);
            add_player(&player(c)->savings_lost, amount);
            c->post_warning(c->user, 199, 0, 0);
        }
        return;
    }
    if (!pharaoh_building_stores_treasury_funds(records, id)) {
        add_player(&player(c)->collapse_count, 1);
        return;
    }
    add_player(&player(c)->collapse_count, 1);
    amount = pharaoh_adjust_by_percentage((int32_t)building(c, id)->money_value,
        rates[*c->difficulty]);
    if (amount == 0)
        return;
    c->refresh_money_values(c->user);
    *c->money_popup = 1;
    {
        PharaohScenarioPlayerRuntime *p = player(c);
        p->robbery_count = (int16_t)(p->robbery_count + 1);
    }
    add_player(&player(c)->stolen_amount_total, amount);
    add_player(&player(c)->stolen_amount_current_year, amount);
    add_player(&player(c)->treasury, -amount);
    switch (building(c, id)->building_type) {
    case BuildingVillagePalace: case BuildingTownPalace: case BuildingTaxCollector: case BuildingTaxCollectorUp:
        c->post_warning(c->user, 201, 0, 0);
        break;
    case BuildingCourthouse:
        c->post_warning(c->user, 202, 0, 0);
        break;
    case BuildingVillagePalaceUp: case BuildingTownPalaceUp: case BuildingCityPalace:
        c->post_warning(c->user, 200, 0, 0);
        break;
    default:
        break;
    }
}

void pharaoh_city_cell_collapse(PharaohCellCollapseContext *c, int32_t x, int32_t y, int32_t cell)
{
    const PharaohBuildingTypeRecord *records = (const PharaohBuildingTypeRecord *)c->buildings;
    if (c->building_ids[cell] < 1) {
        if (c->terrain[cell] & TerrainFlagWall)
            c->kill_sentries_at(c->user, x, y);
        c->clear_building_rect(c->user, 0, x, y, 1, 1);
    } else {
        const int32_t id = pharaoh_building_follow_link(records, c->building_ids[cell]);
        PharaohBuildingTypeRecord *b = building(c, id);
        int16_t type = b->building_type;
        if ((uint8_t)pharaoh_building_type_is_monument(type) != 0)
            return;
        if (type == BuildingGatehouseUp) {
            c->complex_clear_parts(c->user, id);
        } else if (type == BuildingBooth || type == BuildingBandstand || type == BuildingPavilion || type == BuildingFestivalSquare) {
            const int32_t main = pharaoh_building_main_part_id(records, id);
            if (main > 0) {
                *c->undo_venue_flag = 1;
                c->undo_venue_remove(c->user, main, building(c, main)->building_type);
            }
        } else {
            c->clear_building_rect(c->user, id, b->x, b->y,
                b->size, b->size);
        }
        if (b->state == BuildingStateInUse) {
            type = b->building_type;
            if (!keeps_property(type))
                robbery_losses(c, id);
            if (player(c)->collapse_count >= 12)
                player(c)->collapse_count = 12;
            b->state = BuildingStateRubble;
            c->spawn_dust(c->user, b->x, b->y,
                b->size, 1);
            c->destroy_linked_parts(c->user, id, 0);
        }
    }
    c->repair_sentries(c->user);
    c->refresh_wall_region(c->user, x, y, 3);
    c->refresh_channel_region(c->user, x - 2, y - 2, x + 2, y + 2, 0);
    c->routing_init_citizen(c->user);
    c->routing_init_noncitizen(c->user);
    c->routing_init_walls(c->user);
}

int32_t pharaoh_city_destroy_first_of_type(PharaohCellCollapseContext *c, int32_t type)
{
    int32_t id;
    for (id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *b = building(c, id);
        int32_t grid, size;
        if (b->state != BuildingStateInUse || b->building_type != type)
            continue;
        *c->routing_dirty = 0;
        grid = b->grid_offset;
        b->state = BuildingStateRubble;
        c->clear_building_rect(c->user, id, b->x, b->y,
            b->size, b->size);
        c->play_sound(c->user, 0x11);
        size = b->size;
        c->routing_update_citizen_rect(c->user, b->x - size,
            b->y - size, b->x + size,
            b->y + size, 1);
        size = b->size;
        c->routing_update_noncitizen_rect(c->user, b->x - size,
            b->y - size, b->x + size,
            b->y + size);
        return grid;
    }
    return 0;
}
