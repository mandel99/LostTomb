#include "pharaoh/rendering/overlay_columns.h"
#include "pharaoh/rendering/overlay_ids.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"

#include <string.h>

enum {
    HouseRiskPlague = 0, HouseRiskMalaria = 1, HouseRiskCrime = 2,
    TEMPLE_FIRST = 0x41,
    TEMPLE_LAST = 0x45,
    STYLE_SERVICE = 0,
    STYLE_RISK = 1,
    STYLE_WATER = 2
};

static const PharaohBuildingTypeRecord *bld(const PharaohOverlayColumnContext *c, int32_t id)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings + (uint32_t)id;
}

/* house_food_types views the house model rows from their food_types field (0x0070CDF4). */
static int32_t house_food_types(const PharaohOverlayColumnContext *c, int32_t level)
{
    return ((const PharaohHouseModel *)(const void *)(c->house_food_types
        - offsetof(PharaohHouseModel, food_types)) + (uint32_t)level)->food_types;
}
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
    int32_t y, int fire)
{
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->runtime_value_038 != 0) return;
    if (c->is_farm(c->user_data, building) != 0) {
        const uint32_t edge = c->edges[*c->tile];
        const int32_t orientation = *c->orientation;
        if (orientation == 0) { if (edge != 0x50) return; }
        else if (orientation == 2) { if (edge != 0x40) return; }
        else if (orientation == 4) { if (edge != 0x42) return; }
        else if (orientation == 6) { if (edge != 0x52) return; }
    }
    const int32_t height = (fire ? b->fire_risk : b->damage_risk) / 100;
    int32_t pixel_x = x, pixel_y = y;
    const int32_t type = b->building_type;
    if (type >= TEMPLE_FIRST && type <= TEMPLE_LAST) {
        const int32_t *offset = c->part_offsets[b->industry_orientation >> 1];
        c->tile_to_pixel(c->user_data, b->x + offset[0], b->y + offset[1],
            &pixel_x, &pixel_y);
    }
    column_outlined(c, height, pixel_x, pixel_y, STYLE_RISK);
}
void pharaoh_overlay_draw_fire_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ risk_column(c, building, x, y, 1); }
void pharaoh_overlay_draw_damage_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ risk_column(c, building, x, y, 0); }

/* House risks: DWORD / 100; crime calls 0x004361A0, the others 0x00436180. */
static void house_risk(const PharaohOverlayColumnContext *c, int32_t building, int32_t x,
    int32_t y, int32_t kind)
{
    capture(c);
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->house_size == 0) return;
    if (kind == HouseRiskCrime) column(c, b->native_e4 / 100, x, y, STYLE_RISK);
    else column_outlined(c, (kind == HouseRiskPlague ? b->house_plague_risk : b->house_malaria_risk) / 100,
        x, y, STYLE_RISK);
}
void pharaoh_overlay_draw_malaria_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ house_risk(c, building, x, y, HouseRiskPlague); }
void pharaoh_overlay_draw_disease_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ house_risk(c, building, x, y, HouseRiskMalaria); }
void pharaoh_overlay_draw_crime_column(const PharaohOverlayColumnContext *c, int32_t building,
    int32_t x, int32_t y)
{ house_risk(c, building, x, y, HouseRiskCrime); }

/* House service access: unsigned byte / 10. */
void pharaoh_overlay_draw_entertainment_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->house_size != 0) column(c, b->house_entertainment / 10, x, y, STYLE_SERVICE);
}
void pharaoh_overlay_draw_education_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->house_size == 0) return;
    int32_t height;
    switch (b->house_education_level) {
    case 1: height = 2; break;
    case 2: height = 5; break;
    case 3: height = 8; break;
    default: return;
    }
    column(c, height, x, y, STYLE_SERVICE);
}
#define ACCESS_COLUMN(name, field, style) \
void name(const PharaohOverlayColumnContext *c, int32_t building, int32_t x, int32_t y) \
{ capture(c); { const PharaohBuildingTypeRecord *b = bld(c, building);     if (b->house_size != 0) column(c, b->field / 10, x, y, style); } }
ACCESS_COLUMN(pharaoh_overlay_draw_booth_column, house_booth_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_bandstand_column, house_bandstand_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_pavilion_column, house_pavilion_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_senet_column, house_senet_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_zoo_column, house_zoo_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_water_column, house_water_service, STYLE_WATER)
ACCESS_COLUMN(pharaoh_overlay_draw_school_column, house_school_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_library_column, house_library_access, STYLE_SERVICE)
/* These two mapped names are swapped: 0x00435B80 draws the dentist access
   (overlay 21) and 0x00435BE0 the physician access (overlay 22). */
ACCESS_COLUMN(pharaoh_overlay_draw_physician_column, house_dentist_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_dentist_column, house_physician_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_apothecary_column, house_apothecary_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_mortuary_column, house_mortuary_access, STYLE_SERVICE)
ACCESS_COLUMN(pharaoh_overlay_draw_courthouse_column, house_courthouse_access, STYLE_SERVICE)
#undef ACCESS_COLUMN

/* Food stocks +0x54 of the foods 1..8 the city can produce or import, as a
   percentage of the population +0x1C when the house level eats (0x0070CDF4). */
void pharaoh_overlay_draw_bazaar_access_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->house_size == 0) return;
    const int32_t level = b->subtype;
    int32_t population = house_food_types(c, level);
    if (population != 0) population = b->house_population;
    int32_t stock = 0;
    for (int32_t resource = 1; resource <= 8; ++resource) {
        if (c->can_produce(c->user_data, resource) == 0 &&
            c->can_import_potentially(c->user_data, resource) == 0) continue;
        stock += b->house_inventory[resource - 1];
    }
    const int32_t percent = population != 0 ?
        pharaoh_scale_value_to_percent(stock, population).value : 0;
    column(c, percent / 100, x, y, STYLE_SERVICE);
}
void pharaoh_overlay_draw_religion_column(const PharaohOverlayColumnContext *c,
    int32_t building, int32_t x, int32_t y)
{
    capture(c);
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->house_size != 0) column(c, b->house_god_count * 17, x, y, STYLE_SERVICE);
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
    const PharaohBuildingTypeRecord *b = bld(c, building);
    if (b->house_size == 0) return;
    column(c, b->tax_collector_service * 20 / 100, x, y, STYLE_SERVICE);
    pharaoh_overlay_draw_tax_coins(c, c->house_tax_income(c->user_data, building), x, y);
}

void pharaoh_overlay_draw_building_column(const PharaohOverlayColumnContext *c, uint32_t overlay,
    int32_t building, int32_t x, int32_t y)
{
    switch (overlay) {
    case OverlayFire: pharaoh_overlay_draw_fire_column(c, building, x, y); break;
    case OverlayDamage: pharaoh_overlay_draw_damage_column(c, building, x, y); break;
    case OverlayCrime: pharaoh_overlay_draw_crime_column(c, building, x, y); break;
    case OverlayDisease: pharaoh_overlay_draw_malaria_column(c, building, x, y); break;
    case OverlayMalaria: pharaoh_overlay_draw_disease_column(c, building, x, y); break;
    case OverlayEntertainment: pharaoh_overlay_draw_entertainment_column(c, building, x, y); break;
    case OverlayEducation: pharaoh_overlay_draw_education_column(c, building, x, y); break;
    case OverlayJuggler: pharaoh_overlay_draw_booth_column(c, building, x, y); break;
    case OverlayMusician: pharaoh_overlay_draw_bandstand_column(c, building, x, y); break;
    case OverlayDancer: pharaoh_overlay_draw_pavilion_column(c, building, x, y); break;
    case OverlaySenetPlayers: pharaoh_overlay_draw_senet_column(c, building, x, y); break;
    case OverlayZookeepers: pharaoh_overlay_draw_zoo_column(c, building, x, y); break;
    case OverlayBazaarAccess: pharaoh_overlay_draw_bazaar_access_column(c, building, x, y); break;
    case OverlayReligion: pharaoh_overlay_draw_religion_column(c, building, x, y); break;
    case OverlayScribalSchools: pharaoh_overlay_draw_school_column(c, building, x, y); break;
    case OverlayLibrary: pharaoh_overlay_draw_library_column(c, building, x, y); break;
    case OverlayWaterCrossings: break; /* 0x0051F780 */
    case OverlayDentist: pharaoh_overlay_draw_physician_column(c, building, x, y); break;
    case OverlayWater: pharaoh_overlay_draw_water_column(c, building, x, y); break;
    case OverlayApothecary: pharaoh_overlay_draw_apothecary_column(c, building, x, y); break;
    case OverlayPhysician: pharaoh_overlay_draw_dentist_column(c, building, x, y); break;
    case OverlayMortuary: pharaoh_overlay_draw_mortuary_column(c, building, x, y); break;
    case OverlayTaxIncome: pharaoh_overlay_draw_tax_income_column(c, building, x, y); break;
    case OverlayLabor: pharaoh_overlay_coverage_column_draw(c->column, building, x, y); break;
    case OverlayProblems: c->status_top(c->user_data, building, x, y); break;
    case OverlayInfectedHousing: c->house_status(c->user_data, building, x, y); break;
    case OverlayMagistrate: pharaoh_overlay_draw_courthouse_column(c, building, x, y); break;
    default: break;
    }
}
