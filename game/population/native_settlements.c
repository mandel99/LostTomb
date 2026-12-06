/* Native settlements from map images (Pharaoh.exe 0x0046D480). */
#include "pharaoh/population/native_settlements.h"

#include "pharaoh/core/native_field_view.h"

enum {
    B_STATE = 0x00, B_X = 0x06, B_Y = 0x08, B_TYPE = 0x10, B_MEETING = 0x12,
    B_SPAWN_DELAY = 0x32, B_CROPS = 0x54, B_HEALTH = 0xc2,
    P_STRIDE = 0x49d8, P_MEETING_X = 0x45a0, P_MEETING_Y = 0x45a4,
    HUT = 0x58, MEETING = 0x59, CROPS = 0x5d, MAX_MEETINGS = 499, GRID_WIDTH = 228
};

static uint8_t *building(PharaohNativeSettlementContext *c, int32_t id)
{
    return pharaoh_nv_rec(c->buildings, PHARAOH_NV_BUILDING_STRIDE, id);
}

static void convert_tile(PharaohNativeSettlementContext *c, int32_t offset, int32_t x, int32_t y)
{
    int32_t variant = c->tile_variant[offset] & 1, type, id;
    int32_t *image = &c->images[offset];
    uint8_t *b;
    if (*c->map_editor_mode == 1)
        variant = 0;
    if (*image == *c->hut_image) {
        type = HUT;
        *image = *c->native_group;
    } else if (*image == *c->hut_image + 1) {
        type = HUT;
        *image = *c->native_group + 1;
    } else if (*image == *c->meeting_image) {
        type = MEETING;
        *image = *c->native_group + 2;
    } else if (*image == *c->crops_image) {
        type = CROPS;
        *image = *c->crops_group + variant;
    } else {
        c->clear_tiles(c->user, 0, x, y);
        return;
    }
    id = c->allocate(c->user, 1, type, x, y, 0, 0);
    c->building_ids[offset] = (int16_t)id;
    b = building(c, id);
    pharaoh_nv_set_u8(b, B_STATE, 1);
    if (type == CROPS) {
        pharaoh_nv_set_i16(b, B_CROPS, (int16_t)variant);
    } else if (type == MEETING) {
        uint8_t *p;
        c->building_ids[offset + 1] = (int16_t)id;
        c->building_ids[offset + GRID_WIDTH] = (int16_t)id;
        c->building_ids[offset + GRID_WIDTH + 1] = (int16_t)id;
        pharaoh_nv_set_u8(b, B_HEALTH, 100);
        if (*c->map_editor_mode == 0)
            c->land_mark(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), 2, 6);
        else
            c->land_unmark(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), 2, 8);
        p = c->players + (size_t)*c->current_player * P_STRIDE;
        if (pharaoh_nv_i32(p, P_MEETING_X) == 0) {
            pharaoh_nv_set_i32(p, P_MEETING_X, pharaoh_nv_i16(b, B_X));
            pharaoh_nv_set_i32(p, P_MEETING_Y, pharaoh_nv_i16(b, B_Y));
        }
    } else {
        const int32_t editor = *c->map_editor_mode;
        pharaoh_nv_set_u8(b, B_HEALTH, 100);
        pharaoh_nv_set_u8(b, B_SPAWN_DELAY, (uint8_t)variant);
        if (editor == 0)
            c->land_mark(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), 1, 3);
        else
            c->land_unmark(c->user, pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(b, B_Y), 1, 5);
    }
}

static int32_t difference(int32_t a, int32_t b)
{
    return a > b ? a - b : b > a ? b - a : 0;
}

void pharaoh_native_settlements_build(PharaohNativeSettlementContext *c)
{
    int32_t y, offset = *c->grid_start, highest, id, count = 0;
    for (y = 0; y < *c->map_height; ++y) {
        int32_t x;
        for (x = 0; x < *c->map_width; ++x, ++offset)
            if ((c->terrain[offset] & 8) && c->building_ids[offset] == 0)
                convert_tile(c, offset, x, y);
        offset += *c->grid_row_skip;
    }
    highest = *c->highest_building;
    *c->meeting_count = 0;
    if (highest <= 0)
        return;
    for (id = 1; id <= highest; ++id) {
        const uint8_t *b = building(c, id);
        if (pharaoh_nv_u8(b, B_STATE) == 1 && pharaoh_nv_i16(b, B_TYPE) == MEETING) {
            c->meeting_ids[count++] = (int16_t)id;
            *c->meeting_count = count;
            if (count > MAX_MEETINGS) {
                *c->meeting_count = MAX_MEETINGS;
                count = MAX_MEETINGS;
            }
        }
    }
    if (count <= 0)
        return;
    for (id = 1; id <= highest; ++id) {
        uint8_t *b = building(c, id);
        int32_t best = 1000, nearest = 0, i;
        if (pharaoh_nv_u8(b, B_STATE) != 1 || pharaoh_nv_i16(b, B_TYPE) != HUT)
            continue;
        *c->meeting_scan_count = 0;
        for (i = 0; i < count; ++i) {
            const int32_t meeting = c->meeting_ids[i];
            const uint8_t *m = building(c, meeting);
            int32_t d;
            *c->meeting_scan_count = count;
            *c->distance_x = difference(pharaoh_nv_i16(b, B_X), pharaoh_nv_i16(m, B_X));
            *c->distance_y = difference(pharaoh_nv_i16(b, B_Y), pharaoh_nv_i16(m, B_Y));
            d = *c->distance_y <= *c->distance_x ? *c->distance_x : *c->distance_y;
            if (d < best) {
                nearest = meeting;
                best = d;
            }
        }
        pharaoh_nv_set_i16(b, B_MEETING, (int16_t)nearest);
    }
}
