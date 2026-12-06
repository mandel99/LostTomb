#include "pharaoh/rendering/overlay_tiles.h"

#include <stddef.h>
#include <string.h>

/* Native 0x005D0050: the part offsets of footprints 2..6 (4, 9, 16, 25 and 36). */
const PharaohTileOffset pharaoh_overlay_tile_offsets[90]={
    {30,-15},{0,0},{60,0},{30,15},{60,-30},{30,-15},{90,-15},{0,0},{60,0},
    {120,0},{30,15},{90,15},{60,30},{90,-45},{60,-30},{120,-30},{30,-15},{90,-15},
    {150,-15},{0,0},{60,0},{120,0},{180,0},{30,15},{90,15},{150,15},{60,30},
    {120,30},{90,45},{120,-60},{90,-45},{150,-45},{60,-30},{120,-30},{180,-30},{30,-15},
    {90,-15},{150,-15},{210,-15},{0,0},{60,0},{120,0},{180,0},{240,0},{30,15},
    {90,15},{150,15},{210,15},{60,30},{120,30},{180,30},{90,45},{150,45},{120,60},
    {150,-75},{120,-60},{180,-60},{90,-45},{150,-45},{210,-45},{60,-30},{120,-30},{180,-30},
    {240,-30},{30,-15},{90,-15},{150,-15},{210,-15},{270,-15},{0,0},{60,0},{120,0},
    {180,0},{240,0},{300,0},{30,15},{90,15},{150,15},{210,15},{270,15},{60,30},
    {120,30},{180,30},{240,30},{90,45},{150,45},{210,45},{120,60},{180,60},{150,75}};
/* Native 0x005D267C: the edge kind of each of those parts. */
const int32_t pharaoh_overlay_edge_kinds[90]={
    0,1,2,3,0,1,2,1,3,2,3,3,3,0,1,2,1,3,2,1,3,3,2,3,3,3,3,3,3,0,
    1,2,1,3,2,1,3,3,2,1,3,3,3,2,3,3,3,3,3,3,3,3,3,3,0,1,2,1,3,2,
    1,3,3,2,1,3,3,3,2,1,3,3,3,3,2,1,3,3,3,2,3,3,3,3,3,3,3,3,3,3};
/* Native 0x005D1FF8: the part origin offset by view orientation / 2. */
const int32_t pharaoh_overlay_part_offsets[4][2]={{0,-2},{4,2},{2,4},{-2,0}};
/* Native 0x005D25AC: per overlay the zero-terminated building types shown. */
static const int32_t overlay_types_4[]={150,209,98,140,141,142,143,144,60,61,62,63,64,65,66,67,68,69,210,0};
static const int32_t overlay_types_8[]={167,0};
static const int32_t overlay_types_9[]={81,0};
static const int32_t overlay_types_10[]={55,184,40,44,45,57,0};
static const int32_t overlay_types_11[]={31,36,30,34,33,35,32,209,226,0};
static const int32_t overlay_types_12[]={31,36,0};
static const int32_t overlay_types_13[]={30,34,0};
static const int32_t overlay_types_14[]={33,35,0};
static const int32_t overlay_types_15[]={32,0};
static const int32_t overlay_types_16[]={226,0};
static const int32_t overlay_types_17[]={51,53,0};
static const int32_t overlay_types_18[]={51,0};
static const int32_t overlay_types_19[]={53,0};
static const int32_t overlay_types_21[]={49,0};
static const int32_t overlay_types_22[]={206,0};
static const int32_t overlay_types_23[]={46,0};
static const int32_t overlay_types_24[]={47,0};
static const int32_t overlay_types_25[]={86,87,187,188,189,0};
static const int32_t overlay_types_26[]={70,190,71,191,72,193,73,0};
static const int32_t overlay_types_43[]={206,0};
static const int32_t overlay_types_45[]={92,180,0};
static const int32_t overlay_types_48[]={46,0};
static const int32_t overlay_types_49[]={40,44,45,54,55,56,57,58,59,172,173,168,169,170,171,200,201,202,94,185,186,95,181,182,0};
static const int32_t overlay_types_50[]={184,0};
const int32_t *const pharaoh_overlay_building_types[52]={
    NULL,NULL,NULL,NULL,overlay_types_4,NULL,
    NULL,NULL,overlay_types_8,overlay_types_9,overlay_types_10,overlay_types_11,
    overlay_types_12,overlay_types_13,overlay_types_14,overlay_types_15,overlay_types_16,overlay_types_17,
    overlay_types_18,overlay_types_19,NULL,overlay_types_21,overlay_types_22,overlay_types_23,
    overlay_types_24,overlay_types_25,overlay_types_26,NULL,NULL,NULL,
    NULL,NULL,NULL,NULL,NULL,NULL,
    NULL,NULL,NULL,NULL,NULL,NULL,
    NULL,overlay_types_43,NULL,overlay_types_45,NULL,NULL,
    overlay_types_48,overlay_types_49,overlay_types_50,NULL};

enum {
    BUILDING_STRIDE = 0x108,
    WALKER_STRIDE = 0x184,
    MODEL_STRIDE = 0x28,
    GROUP_MEADOW = 0x1fb,
    GROUP_PROBLEM = 0x205,
    GROUP_DESIRABILITY = 0x22a,
    GROUP_DESIRABILITY_HOUSE = 0x22b,
    GROUP_WATER_TILE = 0x22c,
    GROUP_WATER_HOUSE = 0x22d,
    GROUP_STATUS_ICONS = 0x113,
    GROUP_LEVEL_SHADES = 0x21e,
    OVERLAY_PROBLEMS = 0x1f
};

static uint8_t *bld(const PharaohOverlayTileContext *c, int32_t id)
{
    return c->buildings + (size_t)id * BUILDING_STRIDE;
}

static int16_t rd16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }
static int32_t rd32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void wr32(uint8_t *p, size_t o, int32_t v) { memcpy(p + o, &v, 4); }

static uint32_t cell(const PharaohOverlayTileContext *c) { return c->scan->tile; }
static int32_t group_base(const PharaohOverlayTileContext *c, int32_t g) { return c->image_groups[g][1]; }

static void draw(const PharaohOverlayTileContext *c, int32_t image, int32_t x, int32_t y)
{
    c->ops->draw_image(c->ops->user_data, image, x, y);
}

static void draw_top(const PharaohOverlayTileContext *c, int32_t image, int32_t x, int32_t y)
{
    c->ops->draw_top(c->ops->user_data, image, x, y);
}

/* Native footprint anchor: footprint 0 keeps the tile origin, 1..5 move to the
   building's drawing origin; other values return 0. */
static int footprint_anchor(const PharaohOverlayTileContext *c, uint32_t footprint,
    int32_t *x, int32_t *y)
{
    const PharaohCityGroundScan *s = c->scan;

    switch (footprint) {
    case 0: return 1;
    case 1: *x += (int32_t)s->tile_x[3] + 1; *y -= (int32_t)s->tile_y[3]; return 1;
    case 2: *x += (int32_t)s->tile_x[2] + 2; *y -= (int32_t)s->tile_y[2]; return 1;
    case 3: *x += (int32_t)s->tile_x[1] + 3; *y -= (int32_t)s->tile_y[1]; return 1;
    case 4: *x += (int32_t)s->tile_x[0] + 4; *y -= (int32_t)s->tile_y[0]; return 1;
    case 5:
        *x += (int32_t)s->tile_x[0] + (int32_t)s->tile_x[3] + 5;
        *y = *y - (int32_t)s->tile_y[0] - (int32_t)s->tile_y[3];
        return 1;
    default: return 0;
    }
}

/* Map image at the anchored footprint; `always` draws unanchored for 6..15. */
static void draw_map_image(const PharaohOverlayTileContext *c, int32_t x, int32_t y,
    int top, int always)
{
    uint32_t footprint = c->footprints[cell(c)] & 0xfu;

    *c->active_image = c->images[cell(c)];
    if (!footprint_anchor(c, footprint, &x, &y) && !always)
        return;
    if (top)
        draw_top(c, (int32_t)*c->active_image, x, y);
    else
        draw(c, (int32_t)*c->active_image, x, y);
}

static const PharaohTileOffset *tile_offsets(const PharaohOverlayTileContext *c,
    uint32_t footprint, int32_t *count, PharaohTileOffset *single)
{
    static const int32_t counts[6] = {1, 4, 9, 16, 25, 36};

    if (footprint >= 1 && footprint <= 5) {
        *count = counts[footprint];
        return c->size_offsets[footprint - 1];
    }
    single->x = 0;
    single->y = 0;
    *count = 1;
    return single;
}

/* Water image of a building tile. `bits` is terrain & 0x2080 in 0x004321A0
   but the full terrain word in 0x00431CE0 and 0x00432320 (native compare). */
static int32_t water_building_image(const PharaohOverlayTileContext *c, uint8_t house,
    uint8_t house_water, uint32_t high_bits, uint32_t compare_bits)
{
    int32_t image = group_base(c, house != 0 ? GROUP_WATER_HOUSE : GROUP_WATER_TILE);

    if ((high_bits & 0x2000u) == 0 && (house == 0 || house_water == 0)) {
        if (compare_bits == 0x80u)
            image += 1;
    } else {
        image += 2;
    }
    return image;
}

static int32_t water_tile_image(const PharaohOverlayTileContext *c, uint32_t terrain)
{
    int32_t image = group_base(c, GROUP_WATER_TILE);

    if ((terrain & 0x2000u) != 0)
        return image + 2;
    if ((terrain & 0x2080u) == 0x80u)
        return image + 1;
    return image;
}

static void draw_water_house_tiles(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    uint32_t high_bits, uint32_t compare_bits, int top)
{
    int32_t id = c->building_ids[cell(c)];
    const uint8_t *b = bld(c, id);
    PharaohTileOffset single;
    int32_t count, image;
    const PharaohTileOffset *offsets;

    if (b[5] != 0 && b[0x77] != 0) {
        pharaoh_overlay_draw_building_problems(c, id, x, y, 0);
        return;
    }
    offsets = tile_offsets(c, c->footprints[cell(c)] & 0xfu, &count, &single);
    image = water_building_image(c, b[5], b[0x77], high_bits, compare_bits);
    for (int32_t i = 0; i < count; ++i) {
        if (top)
            draw_top(c, image, offsets[i].x + x, offsets[i].y + y);
        else
            draw(c, image, offsets[i].x + x, offsets[i].y + y);
    }
}

void pharaoh_overlay_draw_water_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y)
{
    uint32_t terrain = c->terrain[cell(c)];

    if ((terrain & 0x26341777u) != 0) {
        if ((terrain & 8u) != 0) {
            *c->active_image = (uint32_t)group_base(c, GROUP_PROBLEM);
            pharaoh_overlay_draw_building_problems(c, c->building_ids[cell(c)], x, y, 0);
        } else {
            draw_map_image(c, x, y, 0, 0);
        }
        return;
    }
    if ((terrain & 0x40000000u) != 0) {
        draw_water_house_tiles(c, x, y, terrain, terrain, 0);
        return;
    }
    if ((terrain & 0x4000u) != 0) {
        *c->active_image = (uint32_t)((c->random[cell(c)] & 7) + group_base(c, GROUP_MEADOW));
    } else if ((terrain & 8u) != 0) {
        if (c->ops->shows_building(c->ops->user_data, c->building_ids[cell(c)]) == 0)
            pharaoh_overlay_draw_water_building(c, x, y, terrain & 0x2080u, 0);
        else
            draw_map_image(c, x, y, 0, 1);
        return;
    } else {
        *c->active_image = (uint32_t)water_tile_image(c, terrain);
    }
    draw(c, (int32_t)*c->active_image, x, y);
}

void pharaoh_overlay_draw_water_building(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    uint32_t water_bits, uint8_t top)
{
    draw_water_house_tiles(c, x, y, water_bits, water_bits, top != 0);
}

void pharaoh_overlay_draw_water_top(PharaohOverlayTileContext *c, int32_t x, int32_t y)
{
    uint32_t terrain = c->terrain[cell(c)];

    if ((terrain & 0x26341777u) != 0) {
        if ((terrain & 8u) == 0)
            draw_map_image(c, x, y, 1, 0);
        return;
    }
    if ((terrain & 8u) == 0) {
        *c->active_image = (uint32_t)water_tile_image(c, terrain);
        draw_top(c, (int32_t)*c->active_image, x, y);
        return;
    }
    draw_water_house_tiles(c, x, y, terrain, terrain & 0x2080u, 1);
}

void pharaoh_overlay_draw_irrigation_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y)
{
    if ((c->terrain[cell(c)] & 0x20000002u) == 0x20000002u) {
        uint32_t footprint = c->footprints[cell(c)] & 0xfu;
        PharaohTileOffset single;
        const PharaohTileOffset *offsets;
        int32_t count;

        *c->active_image = (uint32_t)group_base(c, GROUP_WATER_TILE);
        offsets = tile_offsets(c, footprint == 1 || footprint == 2 ? footprint : 0, &count,
            &single);
        for (int32_t i = 0; i < count; ++i)
            draw(c, (int32_t)*c->active_image, x + offsets[i].x, offsets[i].y + y);
        return;
    }
    draw_map_image(c, x, y, 0, 0);
}

static int walker_is_busy_worker(const PharaohOverlayTileContext *c, const uint8_t *b)
{
    int32_t walker = rd16(b, 0x2a);
    const uint8_t *w;

    if (walker == 0)
        return 0;
    w = c->walkers + (size_t)walker * WALKER_STRIDE;
    return w[2] == 4 && w[0x30] == 8 && w[0x5e] != 0;
}

static int listed_service_type(int32_t type)
{
    if (type >= 0x6e && type <= 0x72)
        return 1;
    switch (type) {
    case 0x20: case 0x2f: case 0x33: case 0x35: case 0x4a: case 0x71: case 0xb1:
    case 0xb2: case 0xbb: case 0xbc: case 0xbd: case 0xc2: case 0xcb: case 0xcc:
    case 0xcd: case 0xe2: case 0xe7: case 0xe8: case 0xe9:
        return 1;
    default:
        return 0;
    }
}

/* Returns 1 when the walker/storage checks mark the building (+0xC3), with
   `flags` updated for the 0x100 case. */
static int service_problem(PharaohOverlayTileContext *c, int32_t *id_slot, uint8_t *b,
    uint32_t *flags)
{
    const PharaohOverlayTileOperations *o = c->ops;
    int32_t id = *id_slot;
    int32_t type = rd16(b, 0x10);

    if (o->is_farm(o->user_data, id) != 0 || (type >= 0x6a && type <= 0x6d))
        return walker_is_busy_worker(c, b);
    if (!listed_service_type(type))
        return 0;
    if (o->has_special_service(o->user_data, id) != 0)
        return 0;
    if (walker_is_busy_worker(c, b))
        return 1;
    if (rd16(b, 0x3c) >= 1)
        return 0;
    if (type == 0x4a) {
        uint16_t boat = (uint16_t)rd16(b, 0xb4);

        if ((boat & 0xf000u) == 0) {
            if (o->wharf_needs_boat(o->user_data, id_slot) == 0)
                return 0;
        } else if ((boat & 0xf000u) == 0x1000u && (boat & 0xfffu) == 0x19u) {
            return 0;
        }
    }
    *flags |= 0x100u;
    return 1;
}

void pharaoh_overlay_update_building_problems(PharaohOverlayTileContext *c, int32_t building)
{
    const PharaohOverlayTileOperations *o = c->ops;
    uint8_t *b = bld(c, building);
    uint32_t flags;

    if (rd16(b, 0x10) == 0x5c) {
        wr32(b, 0x100, 0);
        return;
    }
    if (building == 0 || rd16(b, 0x38) != 0)
        return;
    flags = 0;
    if (rd16(b, 0x46) > 800)
        flags = 1;
    if (rd16(b, 0x48) > 800)
        flags |= 2;
    wr32(b, 0x100, (int32_t)flags);
    if (b[5] == 0) {
        int32_t workers;

        if (service_problem(c, &building, b, &flags)) {
            wr32(b, 0x100, (int32_t)flags);
            b[0xc3] = 1;
        }
        workers = rd32(c->model_workers, (size_t)rd16(b, 0x10) * MODEL_STRIDE);
        if (workers == 0)
            return;
        if (o->resource_is_permitted(o->user_data, building) == 0) {
            if (rd16(b, 0x1a) < 1 && o->is_floodplain_farm(o->user_data, building) == 0)
                flags |= 0x1000u;
            else if (rd16(b, 0x40) == 0)
                flags |= 0x200u;
            else if (workers > rd16(b, 0x40))
                flags |= 0x400u;
        } else {
            flags |= 0x800u;
        }
        wr32(b, 0x100, (int32_t)flags);
    } else if (b[0] != 0) {
        int16_t population = rd16(b, 0x1c);

        if (population == 0)
            flags |= 8u;
        else if (rd32(b, 0xec) != 0 && rd32(b, 0xec) < 3)
            flags |= 0x10u;
        wr32(b, 0x100, (int32_t)flags);
        if (b[0x87] == 1) {
            flags |= 0x20u;
        } else if (b[0x87] == 2) {
            flags |= 0x2000u;
        } else if (rd32(b, 0xfc) > 800) {
            if (population == 0)
                goto finish;
            flags |= 4u;
        }
        wr32(b, 0x100, (int32_t)flags);
        if (population == 0)
            goto finish;
        if (rd32(b, 0xe4) > 800)
            flags |= 0x40u;
        wr32(b, 0x100, (int32_t)flags);
        o->update_evolve_text(o->user_data, building);
        b = bld(c, building);
        if (b[0x85] <= 0x1d || b[0x85] == 0x48 || b[0x85] == 0x46)
            flags |= 0x80u;
        wr32(b, 0x100, (int32_t)flags);
    }
finish:
    if (rd32(b, 0x100) != 0 && b[0xc3] == 0)
        b[0xc3] = 1;
}

static int32_t root_flags(const PharaohOverlayTileContext *c, int32_t building)
{
    int32_t root = pharaoh_building_follow_link(
        (const PharaohBuildingTypeRecord *)(const void *)c->buildings, building);

    return rd32(bld(c, root), 0x100);
}

static int32_t edge_kind_start(uint32_t footprint)
{
    static const int32_t starts[6] = {0, 0, 4, 13, 29, 54};
    return starts[footprint];
}

static void draw_problem_edges(PharaohOverlayTileContext *c, int32_t building, uint32_t footprint,
    int32_t x, int32_t y, int32_t variant)
{
    const uint8_t *house_record = bld(c, building);
    int32_t count;
    PharaohTileOffset single;
    const PharaohTileOffset *offsets = tile_offsets(c, footprint, &count, &single);
    const int32_t *kinds = c->edge_kinds + edge_kind_start(footprint);

    if (*c->overlay == OVERLAY_PROBLEMS) {
        int32_t root = pharaoh_building_follow_link(
            (const PharaohBuildingTypeRecord *)(const void *)c->buildings, building);
        int32_t flagged;

        if (footprint <= 2) {
            house_record = bld(c, root);
            flagged = rd32(house_record, 0x100) != 0;
        } else {
            flagged = rd32(bld(c, building), 0x100) != 0;
        }
        if (flagged) {
            draw_map_image(c, x, y, 0, 0);
            return;
        }
    }
    for (int32_t i = 0; i < count; ++i) {
        *c->active_image = (uint32_t)(group_base(c, GROUP_PROBLEM) + kinds[i] + variant);
        if (house_record[5] != 0)
            *c->active_image += 4;
        draw(c, (int32_t)*c->active_image, offsets[i].x + x, offsets[i].y + y);
    }
}

static int32_t complex_edge_kind(int32_t orientation, int32_t row, int32_t column,
    int32_t rows, int32_t columns)
{
    if (orientation == 0) {
        if (row == 0)
            return column == 0 ? 0 : (column > 0 ? 1 : 3);
        return row > 0 && column == 0 ? 2 : 3;
    }
    if (orientation == 2) {
        if (row == rows - 1) {
            if (column == 0)
                return 0;
            if (column > 0)
                return 2;
        }
        return row > 0 && column == 0 ? 1 : 3;
    }
    if (orientation == 4) {
        if (row == rows - 1) {
            if (column == columns - 1)
                return 0;
            if (column >= 0)
                return 1;
        }
        return row >= 0 && column == columns - 1 ? 2 : 3;
    }
    if (row == 0) {
        if (column == columns - 1)
            return 0;
        if (column >= 0)
            return 2;
        return 3;
    }
    if (row < 0)
        return 3;
    return column == columns - 1 ? 1 : 3;
}

static void draw_complex_edges(PharaohOverlayTileContext *c, const uint8_t *b)
{
    uint8_t orientation = b[0xaa];
    int32_t rows, columns, step;
    int32_t base_x = rd16(b, 6) + c->part_offsets[orientation >> 1][0];
    int32_t base_y = rd16(b, 8) + c->part_offsets[orientation >> 1][1];

    switch (orientation) {
    case 0: rows = 13; columns = 7; step = 1; break;
    case 2: rows = 7; columns = 13; step = 5; break;
    case 4: rows = 13; columns = 7; step = 5; break;
    case 6: rows = 7; columns = 13; step = 1; break;
    default: return;
    }
    for (int32_t row = 0; row < rows; ++row) {
        for (int32_t column = 0; column < columns; ++column) {
            int32_t kind = complex_edge_kind(*c->view_orientation, row, column, rows, columns);
            int32_t px, py;

            c->ops->tile_to_pixel(c->ops->user_data, row * step + base_x,
                column * step + base_y, &px, &py);
            *c->active_image = (uint32_t)(group_base(c, GROUP_PROBLEM) + kind);
            draw(c, (int32_t)*c->active_image, px, py);
        }
    }
}

void pharaoh_overlay_draw_building_problems(PharaohOverlayTileContext *c, int32_t building,
    int32_t x, int32_t y, int32_t variant)
{
    const uint8_t *b;
    int32_t root, type, flagged;
    uint32_t footprint;

    if (building == 0)
        return;
    if (*c->overlay == OVERLAY_PROBLEMS)
        pharaoh_overlay_update_building_problems(c, building);
    root = pharaoh_building_follow_link(
        (const PharaohBuildingTypeRecord *)(const void *)c->buildings, building);
    flagged = rd32(bld(c, root), 0x100) != 0 && *c->overlay == OVERLAY_PROBLEMS;
    if (c->ops->shows_building(c->ops->user_data, root) != 0)
        goto map_image;
    b = bld(c, building);
    type = rd16(b, 0x10);
    if (type == 0xd1 || flagged)
        goto map_image;
    footprint = c->footprints[cell(c)] & 0xfu;
    if ((type == 0x1f || type == 0x1e || type == 0x21) && (c->terrain[cell(c)] & 0x60u) != 0) {
        draw_map_image(c, x, y, 0, 1);
        return;
    }
    if (type == 0x48) {
        const int32_t *kinds = c->edge_kinds + 4;

        if (*c->view_orientation == 0) {
            x -= 60;
            y += 30;
        } else if (*c->view_orientation == 4) {
            x -= 60;
            y -= 30;
        } else if (*c->view_orientation == 6) {
            x -= 120;
        }
        for (int32_t i = 0; i < 9; ++i) {
            *c->active_image = (uint32_t)(group_base(c, GROUP_PROBLEM) + kinds[i]);
            if (b[5] != 0)
                *c->active_image += 4;
            draw(c, (int32_t)*c->active_image, x + c->size_offsets[1][i].x,
                c->size_offsets[1][i].y + y);
        }
        return;
    }
    if (type == 0x49)
        return;
    if (type >= 0x41 && type <= 0x45) {
        if (rd16(b, 0x38) == 0)
            draw_complex_edges(c, b);
        return;
    }
    if (footprint != 0) {
        if (footprint <= 5)
            draw_problem_edges(c, building, footprint, x, y, variant);
        return;
    }
    if (b[5] == 0) {
        if (*c->overlay == OVERLAY_PROBLEMS && root_flags(c, building) != 0) {
            *c->active_image = c->images[cell(c)];
            draw(c, (int32_t)*c->active_image, x, y);
            return;
        }
        *c->active_image = (uint32_t)(group_base(c, GROUP_PROBLEM) + variant);
    } else if (*c->overlay == OVERLAY_PROBLEMS && b[0xc3] != 0) {
        *c->active_image = c->images[cell(c)] + (uint32_t)variant;
    } else {
        *c->active_image = (uint32_t)(group_base(c, GROUP_PROBLEM) + 4 + variant);
    }
    draw(c, (int32_t)*c->active_image, x, y);
    return;
map_image:
    draw_map_image(c, x, y, 0, 1);
}

void pharaoh_overlay_draw_desirability(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    uint8_t top)
{
    uint32_t terrain = c->terrain[cell(c)];
    int32_t value = c->desirability[cell(c)];
    /* Native selects the forwarder 0x004339A0 or 0x00433980. */
    void (*paint)(PharaohOverlayTileContext *, int32_t, int32_t, int32_t) =
        top != 0 ? pharaoh_overlay_draw_top_forward
                 : pharaoh_overlay_draw_image_forward;

    if ((terrain & 0x26341777u) == 0 || (terrain & 8u) != 0) {
        int32_t group = GROUP_DESIRABILITY, level = 0, id;

        if ((terrain & 0x4000u) != 0) {
            *c->active_image = (uint32_t)((c->random[cell(c)] & 7) + group_base(c, GROUP_MEADOW));
            paint(c, (int32_t)*c->active_image, x, y);
            return;
        }
        if ((terrain & 0x28u) == 0 && value == 0) {
            *c->active_image = c->images[cell(c)];
            paint(c, (int32_t)*c->active_image, x, y);
            return;
        }
        id = c->building_ids[cell(c)];
        if (id != 0 && bld(c, id)[5] != 0)
            group = GROUP_DESIRABILITY_HOUSE;
        if (value > -11)
            level = value < 0x46 ? value / 10 + 2 : 9;
        paint(c, group_base(c, group) + level, x, y);
    } else if ((c->edges[cell(c)] & 0x40u) != 0) {
        draw_map_image(c, x, y, top != 0, 0);
    }
}

void pharaoh_overlay_draw_image_forward(PharaohOverlayTileContext *c, int32_t image,
    int32_t x, int32_t y)
{
    draw(c, image, x, y);
}

void pharaoh_overlay_draw_top_forward(PharaohOverlayTileContext *c, int32_t image,
    int32_t x, int32_t y)
{
    draw_top(c, image, x, y);
}

void pharaoh_overlay_draw_desirability_top(PharaohOverlayTileContext *c, int32_t x, int32_t y)
{
    pharaoh_overlay_draw_desirability(c, x, y, 1);
}

/* 0x00434AA0 */
void pharaoh_overlay_draw_goods_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y,
    int32_t resource, int32_t house_resource)
{
    const uint32_t terrain = c->terrain[cell(c)];
    const int32_t id = c->building_ids[cell(c)];
    const uint8_t *b = bld(c, id);
    double amount;
    int32_t level;

    if ((terrain & 0x26341677u) != 0 && (terrain & 8u) == 0) {
        if ((c->edges[cell(c)] & 0x40u) != 0)
            draw_map_image(c, x, y, 0, 0);
        return;
    }
    if ((terrain & 0x4100u) != 0) {
        *c->active_image = (uint32_t)((c->random[cell(c)] & 7) + group_base(c, GROUP_MEADOW));
        draw(c, (int32_t)*c->active_image, x, y);
        return;
    }
    if ((terrain & 8u) == 0) {
        *c->active_image = c->images[cell(c)];
        draw(c, (int32_t)*c->active_image, x, y);
        return;
    }
    switch (rd16(b, 0x10)) {
    case 0x46:
    case 0xbe:
        amount = (double)rd16(b, 0x56 + (size_t)house_resource * 2u);
        break;
    case 0x47:
    case 0xbf:
        amount = (double)rd16(b, 0x56 + (size_t)resource * 2u);
        break;
    case 0x48:
    case 0xc1:
        amount = (double)c->ops->storage_amount(c->ops->user_data, id, resource);
        break;
    case 0x49:
        amount = (double)c->ops->storage_amount(c->ops->user_data,
            pharaoh_building_follow_link((const PharaohBuildingTypeRecord *)(const void *)c->buildings, id), resource);
        break;
    default:
        if (b[5] == 0) {
            level = 0;
            goto draw_level;
        }
        amount = (double)rd16(b, 0x54 + (size_t)house_resource * 2u) * 4.0;
        break;
    }
    /* Native float constants 0x0056F558 and 0x0056F554; ftol truncation. */
    level = 4 - (int32_t)(amount * (double)0.0003125f * -9.0);
    if (level > 9)
        level = 9;
draw_level:
    *c->active_image = (uint32_t)(group_base(c, GROUP_LEVEL_SHADES) + level);
    draw(c, (int32_t)*c->active_image, x, y);
}

static int32_t fertility_level(uint8_t value)
{
    return value < 0x5a ? value / 10 + 1 : 9;
}

static void draw_fertility(PharaohOverlayTileContext *c, int32_t x, int32_t y, int top)
{
    const uint8_t value = c->fertility[cell(c)];
    const uint32_t terrain = c->terrain[cell(c)];

    if (value != 0) {
        *c->active_image = (uint32_t)(group_base(c, GROUP_LEVEL_SHADES) + fertility_level(value));
    } else if ((terrain & 0x26341677u) == 0 || (terrain & 8u) != 0) {
        *c->active_image = c->images[cell(c)];
    } else {
        if ((c->edges[cell(c)] & 0x40u) != 0)
            draw_map_image(c, x, y, top, 0);
        return;
    }
    if (top)
        draw_top(c, (int32_t)*c->active_image, x, y);
    else
        draw(c, (int32_t)*c->active_image, x, y);
}

/* 0x00434E10 */
void pharaoh_overlay_draw_fertility_ground(PharaohOverlayTileContext *c, int32_t x, int32_t y)
{
    draw_fertility(c, x, y, 0);
}

/* 0x00435050 */
void pharaoh_overlay_draw_fertility_top(PharaohOverlayTileContext *c, int32_t x, int32_t y)
{
    draw_fertility(c, x, y, 1);
}

/* 0x00435E70: the icons belong to the linked building for types 0x41..0x45
   only on their anchored edge tile; that case requires a non-zero footprint. */
void pharaoh_overlay_draw_building_status_top(PharaohOverlayTileContext *c, int32_t building,
    int32_t x, int32_t y)
{
    const int32_t linked = pharaoh_building_follow_link((const PharaohBuildingTypeRecord *)(const void *)c->buildings, building);
    const uint8_t *b = bld(c, building);
    int32_t footprint, owner = building, icon_x, icon_y;

    if (rd32(bld(c, linked), 0x100) == 0)
        return;
    /* The native reads the footprint (0x00B285CC) only past this check. */
    footprint = (int32_t)(c->footprints[cell(c)] & 0xfu);
    draw_map_image(c, x, y, 1, 0);
    if (b[5] == 0) {
        if (rd16(b, 0x10) == 0x47) {
            c->ops->draw_storage_goods(c->ops->user_data, building, (int32_t)cell(c), x, y);
        } else if (c->ops->is_farm(c->ops->user_data, building) != 0) {
            if ((c->edges[cell(c)] & 0x40u) != 0)
                c->ops->draw_farm_crops(c->ops->user_data, building,
                    (int32_t)c->scan->tile_x[2] + x + 2, y - (int32_t)c->scan->tile_y[2], 1);
        } else {
            const int16_t type = rd16(bld(c, linked), 0x10);
            if (type >= 0x41 && type <= 0x45) {
                if (footprint == 0 || (c->edges[cell(c)] & 0x40u) == 0)
                    return;
                owner = linked;
            }
        }
    }
    icon_x = (int32_t)c->scan->tile_x[3] * footprint + x + 0x12;
    icon_y = (int32_t)c->scan->tile_y[3] * footprint + y - 2;
    for (int32_t i = 0; i < 0x0e; ++i) {
        if ((rd32(bld(c, owner), 0x100) & (1 << i)) != 0) {
            draw(c, group_base(c, GROUP_STATUS_ICONS) + (i == 0x0c ? 9 : i), icon_x, icon_y);
            icon_y -= 0x0e;
        }
    }
}
