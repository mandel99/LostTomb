#include "pharaoh/rendering/overlay_columns.h"
#include "pharaoh/core/percentage_scale.h"

#include <string.h>

enum {
    BUILDING_STRIDE = 0x108,
    HOUSE_MODEL_STRIDE = 0x58,
    TEMPLE_FIRST = 0x41,
    TEMPLE_LAST = 0x45,
    STYLE_SERVICE = 0,
    STYLE_RISK = 1,
    STYLE_WATER = 2
};

static const uint8_t *bld(const PharaohOverlayColumnContext *c, int32_t id)
{
    return c->buildings + (size_t)(uint32_t)id * BUILDING_STRIDE;
}
static int16_t rd16(const uint8_t *p, size_t o) { int16_t v; memcpy(&v, p + o, 2); return v; }
static int32_t rd32(const uint8_t *p, size_t o) { int32_t v; memcpy(&v, p + o, 4); return v; }
static void column(const PharaohOverlayColumnContext *c, int32_t height, int32_t x, int32_t y,
    int32_t style)
{
    pharaoh_overlay_column_draw(c->column, height, x, y, style);
}
/* 0x00436180, the forwarder the fire, damage, malaria and disease columns call. */
static void column_outlined(const PharaohOverlayColumnContext *c, int32_t height, int32_t x,
    int32_t y, int32_t style)
{
    pharaoh_overlay_column_draw_outlined(c->column, height, x, y, style);
}
static void capture(const PharaohOverlayColumnContext *c)
{
    *c->active_image = (int32_t)c->images[*c->tile];
}

/* 0x00435290/0x004353A0: a farm shows the column on its one corner tile of
   the view orientation; temples 0x41..0x45 move it to their part offset. */
static void risk_column(const PharaohOverlayColumnContext *c, int32_t building, int32_t x,
    int32_t y, size_t risk_offset)
{
    const uint8_t *b = bld(c, building);
    if (rd16(b, 0x38) != 0) return;
    if (c->is_farm(c->user_data, building) != 0) {
        const uint32_t edge = c->edges[*c->tile];
        const int32_t orientation = *c->orientation;
        if (orientation == 0) { if (edge != 0x50) return; }
        else if (orientation == 2) { if (edge != 0x40) return; }
        else if (orientation == 4) { if (edge != 0x42) return; }
        else if (orientation == 6) { if (edge != 0x52) return; }
    }
    const int32_t height = rd16(b, risk_offset) / 100;
    int32_t pixel_x = x, pixel_y = y;
    const int32_t type = rd16(b, 0x10);
    if (type >= TEMPLE_FIRST && type <= TEMPLE_LAST) {
        const int32_t *offset = c->part_offsets[b[0xaa] >> 1];
        c->tile_to_pixel(c->user_data, rd16(b, 6) + offset[0], rd16(b, 8) + offset[1],
            &pixel_x, &pixel_y);
    }
    column_outlined(c, height, pixel_x, pixel_y, STYLE_RISK);
}
void pharaoh_overlay_draw_fire_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ risk_column(c, building, x, y, 0x48); }
void pharaoh_overlay_draw_damage_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ risk_column(c, building, x, y, 0x46); }

/* House risks: DWORD / 100; crime calls 0x004361A0, the others 0x00436180. */
static void house_risk(const PharaohOverlayColumnContext *c, int32_t building, int32_t x,
    int32_t y, size_t offset)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] == 0) return;
    if (offset == 0xe4) column(c, rd32(b, offset) / 100, x, y, STYLE_RISK);
    else column_outlined(c, rd32(b, offset) / 100, x, y, STYLE_RISK);
}
void pharaoh_overlay_draw_malaria_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ house_risk(c, building, x, y, 0xfc); }
void pharaoh_overlay_draw_disease_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ house_risk(c, building, x, y, 0xe8); }
void pharaoh_overlay_draw_crime_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ house_risk(c, building, x, y, 0xe4); }

/* House service access: unsigned byte / 10. */
static void house_access(const PharaohOverlayColumnContext *c, int32_t building, int32_t x,
    int32_t y, size_t offset, int32_t style)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] != 0) column(c, b[offset] / 10, x, y, style);
}
void pharaoh_overlay_draw_entertainment_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] != 0) column(c, (int8_t)b[0x80] / 10, x, y, STYLE_SERVICE);
}
void pharaoh_overlay_draw_education_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] == 0) return;
    int32_t height;
    switch (b[0x81]) {
    case 1: height = 2; break;
    case 2: height = 5; break;
    case 3: height = 8; break;
    default: return;
    }
    column(c, height, x, y, STYLE_SERVICE);
}
#define ACCESS_COLUMN(name, offset, style) \
void name(const PharaohOverlayColumnContext *c, int32_t building, int32_t x, int32_t y) \
{ house_access(c, building, x, y, offset, style); }
ACCESS_COLUMN(pharaoh_overlay_draw_booth_column, 0x6c, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_bandstand_column, 0x6d, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_pavilion_column, 0x6f, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_senet_column, 0x71, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_zoo_column, 0x86, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_water_column, 0x77, STYLE_WATER)
ACCESS_COLUMN(pharaoh_overlay_draw_school_column, 0x72, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_library_column, 0x73, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_physician_column, 0x75, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_dentist_column, 0x6e, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_apothecary_column, 0x76, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_mortuary_column, 0x78, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_courthouse_column, 0x70, STYLE_SERVICE)
#undef ACCESS_COLUMN

/* Food stocks +0x54 of the foods 1..8 the city can produce or import, as a
   percentage of the population +0x1C when the house level eats (0x0070CDF4). */
void pharaoh_overlay_draw_bazaar_access_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] == 0) return;
    const int32_t level = rd16(b, 0x12);
    int32_t population = rd32(c->house_food_types,
        (size_t)(uint32_t)level * HOUSE_MODEL_STRIDE);
    if (population != 0) population = rd16(b, 0x1c);
    int32_t stock = 0;
    for (int32_t resource = 1; resource <= 8; ++resource) {
        if (c->can_produce(c->user_data, resource) == 0 &&
            c->can_import_potentially(c->user_data, resource) == 0) continue;
        stock += rd16(b, 0x54 + (size_t)(resource - 1) * 2);
    }
    const int32_t percent = population != 0 ?
        pharaoh_scale_value_to_percent(stock, population).value : 0;
    column(c, percent / 100, x, y, STYLE_SERVICE);
}
void pharaoh_overlay_draw_religion_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] != 0) column(c, (int8_t)b[0x83] * 17, x, y, STYLE_SERVICE);
}
/* A separate native procedure that 0x00435D60 calls. */
__declspec(noinline) void pharaoh_overlay_draw_tax_coins(const PharaohOverlayColumnContext *c, int32_t value,
    int32_t x, int32_t y)
{
    if (value >= 200) value = 200;
    const int32_t minimum = value <= 0 ? 0 : 3;
    if (value <= minimum) value = minimum;
    int32_t coins = value / 3;
    x += 15;
    y += 10;
    while (coins > 0) {
        const int32_t image = coins >= 4 ? 3 : coins % 4 - 1;
        (void)pharaoh_image_draw(c->column->images, *c->coin_image_base + image, x, y);
        coins -= 4;
        y -= 12;
    }
}
void pharaoh_overlay_draw_tax_income_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const uint8_t *b = bld(c, building);
    if (b[5] == 0) return;
    column(c, b[0x4e] * 20 / 100, x, y, STYLE_SERVICE);
    pharaoh_overlay_draw_tax_coins(c, c->house_tax_income(c->user_data, building), x, y);
}

void pharaoh_overlay_draw_building_column(const PharaohOverlayColumnContext *c, uint32_t overlay,
    int32_t building, int32_t x, int32_t y)
{
    switch (overlay) {
    case 0x08: pharaoh_overlay_draw_fire_column(c, building, x, y); break;
    case 0x09: pharaoh_overlay_draw_damage_column(c, building, x, y); break;
    case 0x0a: pharaoh_overlay_draw_crime_column(c, building, x, y); break;
    case 0x2b: pharaoh_overlay_draw_malaria_column(c, building, x, y); break;
    case 0x30: pharaoh_overlay_draw_disease_column(c, building, x, y); break;
    case 0x0b: pharaoh_overlay_draw_entertainment_column(c, building, x, y); break;
    case 0x11: pharaoh_overlay_draw_education_column(c, building, x, y); break;
    case 0x0c: pharaoh_overlay_draw_booth_column(c, building, x, y); break;
    case 0x0d: pharaoh_overlay_draw_bandstand_column(c, building, x, y); break;
    case 0x0e: pharaoh_overlay_draw_pavilion_column(c, building, x, y); break;
    case 0x0f: pharaoh_overlay_draw_senet_column(c, building, x, y); break;
    case 0x10: pharaoh_overlay_draw_zoo_column(c, building, x, y); break;
    case 0x1a: pharaoh_overlay_draw_bazaar_access_column(c, building, x, y); break;
    case 0x04: pharaoh_overlay_draw_religion_column(c, building, x, y); break;
    case 0x12: pharaoh_overlay_draw_school_column(c, building, x, y); break;
    case 0x13: pharaoh_overlay_draw_library_column(c, building, x, y); break;
    case 0x14: break; /* 0x0051F780 */
    case 0x15: pharaoh_overlay_draw_physician_column(c, building, x, y); break;
    case 0x2d: pharaoh_overlay_draw_water_column(c, building, x, y); break;
    case 0x17: pharaoh_overlay_draw_apothecary_column(c, building, x, y); break;
    case 0x16: pharaoh_overlay_draw_dentist_column(c, building, x, y); break;
    case 0x18: pharaoh_overlay_draw_mortuary_column(c, building, x, y); break;
    case 0x19: pharaoh_overlay_draw_tax_income_column(c, building, x, y); break;
    case 0x1d: pharaoh_overlay_coverage_column_draw(c->column, building, x, y); break;
    case 0x1f: c->status_top(c->user_data, building, x, y); break;
    case 0x2c: c->house_status(c->user_data, building, x, y); break;
    case 0x32: pharaoh_overlay_draw_courthouse_column(c, building, x, y); break;
    default: break;
    }
}
