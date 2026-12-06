#include "pharaoh/simulation/industry_production.h"

int32_t pharaoh_industry_has_produced_resource(
    const PharaohIndustryProduction *building)
{
    int32_t required_progress = PHARAOH_INDUSTRY_PROGRESS_PER_INPUT;
    if (building->subtype != PHARAOH_INDUSTRY_INPUT_NONE)
        required_progress += PHARAOH_INDUSTRY_PROGRESS_PER_INPUT;
    return building->progress >= required_progress;
}

void pharaoh_industry_start_new_production(PharaohIndustryProduction *building)
{
    building->progress = 0;
    if (building->subtype != PHARAOH_INDUSTRY_INPUT_NONE &&
        building->loads_stored != 0) {
        building->loads_stored = (int16_t)(building->loads_stored -
            PHARAOH_INDUSTRY_INPUT_LOAD);
    }
    if (building->second_input_resource != PHARAOH_INDUSTRY_INPUT_NONE &&
        building->second_input_stock != 0) {
        int32_t load = building->type == PHARAOH_INDUSTRY_TYPE_BRICKWORKS ?
            PHARAOH_INDUSTRY_STRAW_LOAD : PHARAOH_INDUSTRY_INPUT_LOAD;
        building->second_input_stock = (int16_t)(building->second_input_stock - load);
    }
}

/* Complete C translation of Pharaoh.exe 0x0047C260. */
void pharaoh_native_crops_advance(PharaohNativeCropAnimation *buildings,
    int32_t building_id, int32_t *image_grid, int32_t crop_image_base)
{
    PharaohNativeCropAnimation *building = &buildings[building_id];
    building->progress = (int16_t)((uint16_t)building->progress + 1u);
    if (building->progress >= 5) building->progress = 0;
    image_grid[building->grid_offset] = crop_image_base + building->progress;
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
