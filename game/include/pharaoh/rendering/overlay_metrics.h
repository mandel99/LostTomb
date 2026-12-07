#ifndef PHARAOH_RENDERING_OVERLAY_METRICS_H
#define PHARAOH_RENDERING_OVERLAY_METRICS_H

#include "pharaoh/building/model_types.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/rendering/overlay_columns.h"

#include <stdint.h>

typedef struct PharaohOverlayMetricContext {
    const uint8_t *soil_fertility; /* 0x00A5D4CC */
    const int8_t *desirability; /* 0x00AC2D4C */
    const uint32_t *terrain; /* 0x00AF598C */
    uint32_t terrain_building_flag;
    int32_t oracle_total; /* 0x00705C78 */
    const int32_t *active_building_counts; /* 0x0070573C */
} PharaohOverlayMetricContext;

int32_t pharaoh_overlay_fertility_height(
    const PharaohOverlayMetricContext *context, int32_t grid_offset);
int32_t pharaoh_overlay_desirability_height(
    const PharaohOverlayMetricContext *context, int32_t grid_offset);
int32_t pharaoh_overlay_malaria_height(
    const PharaohOverlayBuilding *building);
int32_t pharaoh_overlay_disease_height(
    const PharaohOverlayBuilding *building);
int32_t pharaoh_overlay_crime_height(const PharaohOverlayBuilding *building);
/* food_supply_available: native 0x00705854. */
int32_t pharaoh_overlay_food_stock_height(
    const PharaohBuildingTypeRecord *buildings,
    const PharaohHouseModel *house_models, int32_t building_id,
    int32_t food_supply_available);
int32_t pharaoh_overlay_labor_height(const PharaohOverlayBuilding *building);
int32_t pharaoh_overlay_farm_progress_percent(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t maximum_progress);
int32_t pharaoh_overlay_religion_height(
    const PharaohOverlayMetricContext *context,
    const PharaohOverlayBuilding *building);
int32_t pharaoh_overlay_entertainment_height(
    const PharaohOverlayBuilding *building, int32_t map_image,
    int32_t *active_sprite_image, const int32_t active_venue_counts[9]);
int32_t pharaoh_overlay_damage_terrain_height(
    const int16_t *damage_terrain, int32_t grid_offset);
int32_t pharaoh_building_type_overlay_tile_index(
    const int32_t *overlay_image_ids, int32_t building_type);

#endif
