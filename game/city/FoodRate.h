#pragma once
#include "city/Prosperity.h"

typedef struct FoodRateContext {
    const TempleWageBonusContext *requestedCity;
    const TempleWageBonusContext *selectedCity;
} FoodRateContext;

/* Complete004C5340. The second temple check uses the actual selected city,
   independently of the city passed to the first check. */
int32_t CityFoodConsumptionRate(const FoodRateContext *);
