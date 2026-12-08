#ifndef PHARAOH_RENDERING_MINIMAP_NATIVE_METRICS_H
#define PHARAOH_RENDERING_MINIMAP_NATIVE_METRICS_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct PharaohMinimapNativeMetrics {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const uint8_t *map_edge; /* 0x00B67D1C */
    const int32_t *map_image; /* 0x00B7482C */
    int32_t *active_sprite_image; /* 0x00D3B5C0 */
    const int32_t *current_map_cell; /* 0x0070E488 */
    const int32_t *view_orientation; /* 0x00BCA2E0 */
    /* 0x004347B0 sums five active-building counters in two native runs. */
    const int32_t *active_tax_building_counts; /* 0x00705A28, three */
    const int32_t *active_tax_building_counts_2; /* 0x00705894, two */
    const int16_t *stock_values_799a2e; /* 0x00799A2E */
    const int16_t *house_stock_values_799a2c; /* 0x00799A2C */
} PharaohMinimapNativeMetrics;

int32_t pharaoh_minimap_fire_risk_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id);
int32_t pharaoh_minimap_damage_risk_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id);
int32_t pharaoh_minimap_tax_income_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id);
bool pharaoh_minimap_storage_delivery_missing(
    PharaohMinimapNativeMetrics *context, int32_t building_id);
int32_t pharaoh_minimap_resource_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id,
    int32_t resource, int32_t slot);

#endif
