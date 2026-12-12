#include "pharaoh/rendering/overlay_metrics.h"
#include "pharaoh/building/building_type_ids.h"

#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/religion/building_types.h"

int32_t pharaoh_overlay_fertility_height(
    const PharaohOverlayMetricContext *c, int32_t offset)
{
    uint8_t value = c->soil_fertility[offset];
    if (value == 0u) return 0;
    if (value < 10u) return 1;
    if (value < 20u) return 2;
    if (value < 30u) return 3;
    if (value < 40u) return 4;
    if (value < 50u) return 5;
    if (value < 60u) return 6;
    if (value < 70u) return 7;
    if (value < 80u) return 8;
    return 9;
}

int32_t pharaoh_overlay_desirability_height(
    const PharaohOverlayMetricContext *c, int32_t offset)
{
    int8_t value = c->desirability[offset];
    if ((c->terrain[offset] & c->terrain_building_flag) == 0u && value == 0)
        return 0;
    if (value < -10) return 0;
    if (value < -5) return 1;
    if (value < 0) return 2;
    if (value == 0) return 3;
    if (value < 5) return 4;
    if (value < 10) return 5;
    if (value < 15) return 6;
    if (value < 20) return 7;
    return value > 24 ? 9 : 8;
}

int32_t pharaoh_overlay_malaria_height(const PharaohOverlayBuilding *b)
{ return b->house_size == 0u ? 0 : b->malaria_risk / 100; }

int32_t pharaoh_overlay_disease_height(const PharaohOverlayBuilding *b)
{ return b->house_size == 0u ? 0 : b->plague_risk / 100; }

/* Complete C translation of Pharaoh.exe 0x00433E80. */
int32_t pharaoh_overlay_crime_height(const PharaohOverlayBuilding *b)
{
    if (b->type == BuildingPoliceStation || b->type == BuildingCourthouse || b->type == BuildingBurningRuin) return 0;
    if (b->house_size == 0u) return 0;
    return b->crime_risk / 100;
}

/* Complete typed translation of Pharaoh.exe 0x004342C0. */
int32_t pharaoh_overlay_food_stock_height(
    const PharaohBuildingTypeRecord *buildings,
    const PharaohHouseModel *house_models, int32_t building_id,
    int32_t food_supply_available)
{
    const PharaohBuildingTypeRecord *const b = &buildings[building_id];
    int32_t population = 0;
    int32_t stored = 0;
    int32_t percentage;
    int32_t index;

    if (b->building_type == BuildingBazaar || b->building_type == BuildingBazaarUp ||
        b->building_type == BuildingFishingWharf || b->building_type == BuildingGranary ||
        b->building_type == BuildingGranaryUp || b->house_size == 0u ||
        food_supply_available == 0) {
        return 0;
    }
    if (house_models[b->subtype].food_types != 0) {
        population = b->house_population;
    }
    for (index = 0; index < 8; ++index) {
        stored += b->house_food_54[index];
    }
    if (population == 0) {
        return 0;
    }
    percentage = pharaoh_scale_value_to_percent(stored, population).value;
    if (percentage > 200) {
        return 0;
    }
    if (percentage >= 100) {
        return 1;
    }
    return percentage <= 0 ? 10 : 5;
}

int32_t pharaoh_overlay_labor_height(const PharaohOverlayBuilding *b)
{
    if (b->house_size != 0u) return 0;
    /* Native 0x00434A2B sign-extends the 16-bit building field at +0x18. */
    return pharaoh_scale_value_to_percent((int16_t)b->houses_covered,
        300).value / 10;
}

/* Complete typed translation of Pharaoh.exe 0x004883D0 (stdcall, one
 * argument). The native scales the farm's signed WORD +0x54 against the
 * maximum farm progress DWORD 0x00BCA34C, passed here as maximum_progress. */
int32_t pharaoh_overlay_farm_progress_percent(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t maximum_progress)
{
    return pharaoh_scale_value_to_percent(
        buildings[building_id].farm_progress, maximum_progress).value;
}

/* Complete C translation of Pharaoh.exe 0x00434400. */
int32_t pharaoh_overlay_religion_height(const PharaohOverlayMetricContext *c,
    const PharaohOverlayBuilding *b)
{
    int32_t god, kind, count = 0;
    switch (b->type) {
    case 98: case 150: case 60: case 61: case 62: case 63: case 64: case 65:
    case 66: case 67: case 68: case 69: case 210:
        return 0;
    default:
        break;
    }
    if (b->house_size == 0u) return 0;
    for (god = 0; god < 5; ++god) for (kind = 0; kind < 3; ++kind)
        count += c->active_building_counts[pharaoh_religion_building_type_for_god(
            god, (PharaohGodBuildingKind)kind)];
    if (c->oracle_total + count == 0) return 0;
    /* Native 0x004344DE sign-extends the god count byte at +0x83. */
    return ((int8_t)b->num_gods * 17) / 10;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00433ED0.
   The explicit arguments replace its map-image global, active-image global,
   and nine city venue counters without changing their native widths. */
int32_t pharaoh_overlay_entertainment_height(
    const PharaohOverlayBuilding *b, int32_t map_image,
    int32_t *active_sprite_image, const int32_t active_venue_counts[9])
{
    uint32_t total;

    *active_sprite_image = map_image;
    if ((b->type >= BuildingBandstand && b->type <= BuildingBullfightSchool) || b->type == BuildingZoo) return 0;
    if (b->house_size == 0u) return 0;

    total = (uint32_t)active_venue_counts[0];
    for (int32_t index = 1; index < 9; ++index) {
        total += (uint32_t)active_venue_counts[index];
    }
    if (total == 0u) return 0;
    return 10 - b->entertainment / 10;
}

/* Complete C translation of Pharaoh.exe 0x00433D30. */
int32_t pharaoh_overlay_damage_terrain_height(
    const int16_t *damage_terrain, int32_t grid_offset)
{
    return damage_terrain[grid_offset] / 100;
}

/* Complete C translation of Pharaoh.exe 0x0043E770. */
int32_t pharaoh_building_type_overlay_tile_index(
    const int32_t *overlay_image_ids, int32_t building_type)
{
    if (building_type >= 0 && building_type < BuildingTypeCount &&
        overlay_image_ids[building_type] > 0) {
        return overlay_image_ids[building_type] - 1;
    }
    return -1;
}
