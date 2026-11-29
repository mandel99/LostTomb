#ifndef PHARAOH_SIMULATION_DISEASE_H
#define PHARAOH_SIMULATION_DISEASE_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"

int32_t pharaoh_city_health_find_plague_house(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id);
void pharaoh_city_health_change(int32_t *health, int32_t amount);

typedef struct PharaohDiseaseUpdateContext {
    PharaohBuildingTypeRecord *buildings;
    const int16_t *building_grid;
    const int32_t *highest_building_id;
    const int32_t *map_width, *map_height, *map_origin;
    const uint8_t *current_month;
    int32_t *scan_x, *scan_y, *scan_tile;
    int32_t *plague_house, *malaria_house, *disease_house;
    int32_t *plague_pending, *malaria_pending, *disease_pending;
    int32_t *message_popup;
    void (*infect_house)(void *user_data, int32_t building_id);
    int32_t (*health_rating)(void *user_data);
    void (*publish_message)(void *user_data, int32_t message_id,
        int32_t building_type, int32_t grid_offset, int32_t zero_a, int32_t zero_b);
    void *user_data;
} PharaohDiseaseUpdateContext;

void pharaoh_city_health_plague_spread(PharaohDiseaseUpdateContext *context,
    int32_t x, int32_t y);
void pharaoh_city_health_malaria(PharaohDiseaseUpdateContext *context,
    int32_t building_id);
uint32_t pharaoh_city_health_spread_plague(PharaohDiseaseUpdateContext *context,
    int32_t building_id);
void pharaoh_city_health_decrease_plague_distance(PharaohDiseaseUpdateContext *context);
void pharaoh_city_health_post_disease_messages(PharaohDiseaseUpdateContext *context);

#endif
