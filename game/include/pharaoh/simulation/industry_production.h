#ifndef PHARAOH_SIMULATION_INDUSTRY_PRODUCTION_H
#define PHARAOH_SIMULATION_INDUSTRY_PRODUCTION_H

#include <stdbool.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"

typedef struct PharaohNativeCropAnimation {
    int32_t grid_offset;
    int16_t progress;
} PharaohNativeCropAnimation;

enum {
    PHARAOH_INDUSTRY_INPUT_NONE = 0,
    PHARAOH_INDUSTRY_TYPE_BRICKWORKS = 204,
    PHARAOH_INDUSTRY_INPUT_LOAD = 100,
    PHARAOH_INDUSTRY_STRAW_LOAD = 25,
    PHARAOH_INDUSTRY_PROGRESS_PER_INPUT = 200
};

int32_t pharaoh_industry_has_produced_resource(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id);
void pharaoh_industry_start_new_production(
    PharaohBuildingTypeRecord *buildings, int32_t building_id);
void pharaoh_native_crops_advance(PharaohNativeCropAnimation *buildings,
    int32_t building_id, int32_t *image_grid, int32_t crop_image_base);
void pharaoh_industry_update_month_schedule(uint8_t schedule[10],
    const int32_t months[10][4], uint32_t current_month,
    uint32_t alternate_mode);

#endif
