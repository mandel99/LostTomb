/* Tile collapse and robbery losses (Pharaoh.exe 0x004690F0, 0x00469140, 0x00469F80). */
#include "pharaoh/city/cell_collapse.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/native_field_view.h"
#include "pharaoh/core/percentage_adjust.h"

enum {
    B_STATE = 0x00, B_SIZE = 0x03, B_X = 0x06, B_Y = 0x08, B_GRID = 0x0c, B_TYPE = 0x10,
    B_FUNDS = 0xb8,
    P_STRIDE = 0x49d8, P_TREASURY = 0x0c, P_STOLEN_TOTAL = 0x2c84, P_SAVINGS = 0x4450,
    P_ROBBERIES = 0x448c, P_COLLAPSES = 0x4658, P_STOLEN_YEAR = 0x4764, P_SAVINGS_LOST = 0x4784,
    GRID_WIDTH = 228
};

static uint8_t *building(PharaohCellCollapseContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->buildings, PHARAOH_NV_BUILDING_STRIDE, id);
}

static uint8_t *player(PharaohCellCollapseContext *c)
{
    return c->players + (size_t)*c->current_player * P_STRIDE;
}

static void add_player(PharaohCellCollapseContext *c, size_t offset, int32_t delta)
{
    uint8_t *p = player(c);
    pharaoh_nv_set_i32(p, offset, pharaoh_nv_i32(p, offset) + delta);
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
        add_player(c, P_COLLAPSES, 1);
        amount = pharaoh_adjust_by_percentage(pharaoh_nv_i32(player(c), P_SAVINGS),
            rates[*c->difficulty]);
        if (amount != 0) {
            add_player(c, P_SAVINGS, -amount);
            add_player(c, P_SAVINGS_LOST, amount);
            c->post_warning(c->user, 199, 0, 0);
        }
        return;
    }
    if (!pharaoh_building_stores_treasury_funds(records, id)) {
        add_player(c, P_COLLAPSES, 1);
        return;
    }
    add_player(c, P_COLLAPSES, 1);
    amount = pharaoh_adjust_by_percentage(pharaoh_nv_i32(building(c, id), B_FUNDS),
        rates[*c->difficulty]);
    if (amount == 0)
        return;
    c->refresh_money_values(c->user);
    *c->money_popup = 1;
    {
        uint8_t *p = player(c);
        pharaoh_nv_set_i16(p, P_ROBBERIES, (int16_t)(pharaoh_nv_i16(p, P_ROBBERIES) + 1));
    }
    add_player(c, P_STOLEN_TOTAL, amount);
    add_player(c, P_STOLEN_YEAR, amount);
    add_player(c, P_TREASURY, -amount);
    switch (pharaoh_nv_i16(building(c, id), B_TYPE)) {
    case 0x54: case 0x55: case 0x56: case 0x57:
        c->post_warning(c->user, 201, 0, 0);
        break;
    case 0xb8:
        c->post_warning(c->user, 202, 0, 0);
        break;
    case 0xbb: case 0xbc: case 0xbd:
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
        if (c->terrain[cell] & 0x4000)
            c->kill_sentries_at(c->user, x, y);
        c->clear_building_rect(c->user, 0, x, y, 1, 1);
    } else {
        const int32_t id = pharaoh_building_follow_link(records, c->building_ids[cell]);
        uint8_t *b = building(c, id);
        int16_t type = pharaoh_nv_i16(b, B_TYPE);
        if ((uint8_t)pharaoh_building_type_is_monument(type) != 0)
            return;
        if (type == 0xca) {
            c->complex_clear_parts(c->user, id);
        } else if (type == 0x1f || type == 0x1e || type == 0x21 || type == 0xd1) {
            const int32_t main = pharaoh_building_main_part_id(records, id);
            if (main > 0) {
                *c->undo_venue_flag = 1;
                c->undo_venue_remove(c->user, main, pharaoh_nv_i16(building(c, main), B_TYPE));
            }
        } else {
            c->clear_building_rect(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y),
                pharaoh_nv_u8(b, B_SIZE), pharaoh_nv_u8(b, B_SIZE));
        }
        if (pharaoh_nv_u8(b, B_STATE) == 1) {
            type = pharaoh_nv_i16(b, B_TYPE);
            if (!keeps_property(type))
                robbery_losses(c, id);
            if (pharaoh_nv_i32(player(c), P_COLLAPSES) >= 12)
                pharaoh_nv_set_i32(player(c), P_COLLAPSES, 12);
            pharaoh_nv_set_u8(b, B_STATE, 4);
            c->spawn_dust(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y),
                pharaoh_nv_u8(b, B_SIZE), 1);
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
        uint8_t *b = building(c, id);
        int32_t grid, size;
        if (pharaoh_nv_u8(b, B_STATE) != 1 || pharaoh_nv_i16(b, B_TYPE) != type)
            continue;
        *c->routing_dirty = 0;
        grid = pharaoh_nv_i32(b, B_GRID);
        pharaoh_nv_set_u8(b, B_STATE, 4);
        c->clear_building_rect(c->user, id, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y),
            pharaoh_nv_u8(b, B_SIZE), pharaoh_nv_u8(b, B_SIZE));
        c->play_sound(c->user, 0x11);
        size = pharaoh_nv_u8(b, B_SIZE);
        c->routing_update_citizen_rect(c->user, pharaoh_nv_i16(b, B_X) - size,
            pharaoh_nv_i16(b, B_Y) - size, pharaoh_nv_i16(b, B_X) + size,
            pharaoh_nv_i16(b, B_Y) + size, 1);
        size = pharaoh_nv_u8(b, B_SIZE);
        c->routing_update_noncitizen_rect(c->user, pharaoh_nv_i16(b, B_X) - size,
            pharaoh_nv_i16(b, B_Y) - size, pharaoh_nv_i16(b, B_X) + size,
            pharaoh_nv_i16(b, B_Y) + size);
        return grid;
    }
    return 0;
}
