#ifndef PHARAOH_SIMULATION_DISEASE_H
#define PHARAOH_SIMULATION_DISEASE_H

#include <stdint.h>

#include "pharaoh/building/type_queries.h"

int32_t pharaoh_city_health_find_plague_house(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id);
void pharaoh_city_health_change(int32_t *health, int32_t amount);

typedef struct PharaohDiseaseUpdateContext {
    PharaohBuildingTypeRecord *buildings;                    /* 0x007999D8 */
    const int16_t *building_grid;                            /* 0x00B4E6FC */
    const int32_t *highest_building_id;                      /* 0x0078D790 */
    const int32_t *map_width, *map_height, *map_origin;      /* 0x00BCA2D0/D4/D8 */
    const uint8_t *current_month;                            /* 0x0078D7C0 */
    int32_t *scan_x, *scan_y, *scan_tile;                    /* 0x00D3B4E4/E0, 0x00BC9768 */
    int32_t *plague_house, *malaria_house, *disease_house;   /* 0x0070E12C/28/24 */
    int32_t *plague_pending, *malaria_pending, *disease_pending; /* 0x0070E138/34/30 */
    int32_t *message_popup;                                  /* 0x00E950DC */
    void (*infect_house)(void *user_data, int32_t building_id);  /* 0x0042FB30 */
    const int32_t *city_health;          /* 0x00EA1888: health rating, player stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
    void (*publish_message)(void *user_data, int32_t message_id,
        int32_t building_type, int32_t grid_offset, int32_t zero_a, int32_t zero_b); /* 0x004E0CF0 */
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
