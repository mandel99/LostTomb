#ifndef PHARAOH_SIMULATION_INDUSTRY_QUERIES_H
#define PHARAOH_SIMULATION_INDUSTRY_QUERIES_H

#include <stdbool.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"

typedef bool (*PharaohBuildingPredicate)(void *user_data, int32_t building_id);
typedef void (*PharaohRawProducerDrawFunction)(void *user_data, int32_t help,
    int32_t resource, int32_t language_group, int32_t shows_stock);

typedef struct PharaohIndustryQueryContext {
    int32_t current_month;      /* 0x0078D7C0 */
    int32_t flood_season_month; /* 0x00D386D0 */
    const int32_t *farm_harvest_months; /* 0x0056F5B8, four months per crop */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohBuildingPredicate is_farm; /* 0x00488030 */
    PharaohBuildingPredicate is_on_floodplain; /* 0x004894A0 */
    void *user_data;
} PharaohIndustryQueryContext;

/* 0x00508E00 draws the quarry panel with help 95 (stored at 0x00EADD54). */
typedef struct PharaohQuarryDrawContext {
    int32_t quarry_help;
    PharaohRawProducerDrawFunction draw_raw_producer;
    void *user_data;
} PharaohQuarryDrawContext;

int32_t pharaoh_farm_next_harvest_month(
    const PharaohIndustryQueryContext *context, int32_t building_id);
int32_t pharaoh_building_is_floodplain_farm(
    const PharaohIndustryQueryContext *context, int32_t building_id);
void pharaoh_draw_quarry(
    const PharaohQuarryDrawContext *context, int32_t resource);

#endif
