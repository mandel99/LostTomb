#pragma once

#include "commerce/EmpireQueries.h"

typedef struct EmpireCityInitContext {
    EmpireObjectRecord *objects;         /* 0x0077F748 */
    EmpireCityRecord *cities;            /* 0x0077DE00 */
    const EmpireRouteRecord *routes;     /* 0x00776FB0 */
    /* Native tables at 0x0077592C and 0x0077646C, 20 route rows each. */
    EmpireTradeAmounts (*tradeAmounts)[20];          /* 0x0077592C */
    EmpireTradeAmounts (*tradeAmountDefaults)[20];  /* 0x0077646C */
} EmpireCityInitContext;

void EmpireObjectsInitCities(
    EmpireCityInitContext *context);
