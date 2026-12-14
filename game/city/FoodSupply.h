#pragma once
#include "city/FoodRate.h"
#include "scenario/TutorialComplete.h"
#include "map/RoadAccess.h"

typedef struct CityFoodContext {
    BuildingTypeRecord *buildings; /*0x007999D8*/
    const BuildingModelRecord *models; /*0x00705EA4,40-byte records*/
    const int32_t *buildingCount; /*0x0078D790*/
    const int32_t *population; /*player record +0x24 (EA1894)*/
    const uint32_t *editorActive; /*0x00784BBC*/
    uint32_t *stocks; /*9 DWORDs EA60AC + player*49D8*/
    uint32_t *totalStored,*availableTypes,*months,*staffedGranaries;
    uint32_t *under100,*under50,*under50WithFood;
    int32_t *monthlyNeed;
    RoadAccessContext *road;
    const FoodRateContext *rate;
    const TutorialCompletionContext *tutorial;
} CityFoodContext;

typedef struct CityFoodUpdateContext {
    const uint8_t *enabled; /*0x00EA624A*/
    const CityFoodContext *playerOne; /*native calls rebuild(1)*/
    BuildingTypeRecord *buildings; /*0x007999D8*/
    const int32_t *buildingCount; /*0x0078D790*/
    const uint32_t *editorActive; /*0x00784BBC*/
} CityFoodUpdateContext;

/* Complete0045D630/0045D5D0. Every player slot is the actual requested bank;
   the food-rate context retains its separate selected-player temple check. */
void CityRebuildFood(const CityFoodContext *);
void CityUpdateFood(const CityFoodUpdateContext *);
