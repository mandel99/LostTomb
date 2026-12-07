#include "pharaoh/simulation/industry_production.h"

/* Complete C translation of Pharaoh.exe 0x00455BF0. */
int32_t pharaoh_industry_has_produced_resource(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    int32_t required_progress = PHARAOH_INDUSTRY_PROGRESS_PER_INPUT;
    if (building->subtype != PHARAOH_INDUSTRY_INPUT_NONE)
        required_progress += PHARAOH_INDUSTRY_PROGRESS_PER_INPUT;
    return building->farm_progress >= required_progress;
}

/* Complete C translation of Pharaoh.exe 0x00455C30. The first input stock is
 * the WORD +0x3C; the second input is the stock +0xCC of resource +0xCE. */
void pharaoh_industry_start_new_production(
    PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    PharaohBuildingTypeRecord *building = &buildings[building_id];
    building->farm_progress = 0;
    if (building->subtype != PHARAOH_INDUSTRY_INPUT_NONE &&
        building->loads_stored_render != 0) {
        building->loads_stored_render = (int16_t)(building->loads_stored_render -
            PHARAOH_INDUSTRY_INPUT_LOAD);
    }
    if (building->secondary_resource_model != PHARAOH_INDUSTRY_INPUT_NONE &&
        building->secondary_input_stock != 0) {
        int32_t load = building->building_type == PHARAOH_INDUSTRY_TYPE_BRICKWORKS ?
            PHARAOH_INDUSTRY_STRAW_LOAD : PHARAOH_INDUSTRY_INPUT_LOAD;
        building->secondary_input_stock =
            (int16_t)(building->secondary_input_stock - load);
    }
}

/* Complete C translation of Pharaoh.exe 0x0047C260. */
void pharaoh_native_crops_advance(PharaohBuildingTypeRecord *buildings,
    int32_t building_id, int32_t *image_grid, int32_t crop_image_base)
{
    PharaohBuildingTypeRecord *building = &buildings[building_id];
    building->farm_progress = (int16_t)((uint16_t)building->farm_progress + 1u);
    if (building->farm_progress >= 5) building->farm_progress = 0;
    image_grid[building->grid_offset] = crop_image_base + building->farm_progress;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00488630. */
void pharaoh_industry_update_month_schedule(uint8_t schedule[10],
    const int32_t months[10][4], uint32_t current_month,
    uint32_t alternate_mode)
{
    int32_t previous;
    uint32_t row = 0;
    if (alternate_mode != 0) return;
    previous = (int32_t)(current_month - 1u) % 11;
    while (row < 10u) {
        uint32_t column = 0;
        while (column < 4u) {
            const int32_t month = months[row][column];
            if (month == previous && schedule[row] != 0) {
                schedule[row] = 0;
                row = 0;
            } else {
                if (month == -1) break;
                if (month == (int32_t)current_month) {
                    schedule[row] = 1;
                    break;
                }
            }
            ++column;
        }
        ++row;
    }
}
