#ifndef PHARAOH_CITY_FOOD_SUPPLY_H
#define PHARAOH_CITY_FOOD_SUPPLY_H
#include "pharaoh/city/food_rate.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/map/road_access.h"

typedef struct PharaohCityFoodContext {
    PharaohBuildingTypeRecord *buildings; /*0x007999D8*/
    const PharaohBuildingModelRecord *models; /*0x00705EA4,40-byte records*/
    const int32_t *building_count; /*0x0078D790*/
    const int32_t *population; /*player record +0x24 (EA1894)*/
    const uint32_t *editor_active; /*0x00784BBC*/
    uint32_t *stocks; /*9 DWORDs EA60AC + player*49D8*/
    uint32_t *total_stored,*available_types,*months,*staffed_granaries;
    uint32_t *under_100,*under_50,*under_50_with_food;
    int32_t *monthly_need;
    PharaohRoadAccessContext *road;
    const PharaohFoodRateContext *rate;
    const PharaohTutorialCompletionContext *tutorial;
} PharaohCityFoodContext;

typedef struct PharaohCityFoodUpdateContext {
    const uint8_t *enabled; /*0x00EA624A*/
    const PharaohCityFoodContext *player_one; /*native calls rebuild(1)*/
    PharaohBuildingTypeRecord *buildings; /*0x007999D8*/
    const int32_t *building_count; /*0x0078D790*/
    const uint32_t *editor_active; /*0x00784BBC*/
} PharaohCityFoodUpdateContext;

/* Complete0045D630/0045D5D0. Every player slot is the actual requested bank;
   the food-rate context retains its separate selected-player temple check. */
void pharaoh_city_rebuild_food(const PharaohCityFoodContext *);
void pharaoh_city_update_food(const PharaohCityFoodUpdateContext *);
#endif
