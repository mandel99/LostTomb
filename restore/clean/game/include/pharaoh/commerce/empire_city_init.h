#ifndef PHARAOH_COMMERCE_EMPIRE_CITY_INIT_H
#define PHARAOH_COMMERCE_EMPIRE_CITY_INIT_H

#include "pharaoh/commerce/empire_queries.h"

typedef struct PharaohEmpireCityInitContext {
    PharaohEmpireObjectRecord *objects;
    PharaohEmpireCityRecord *cities;
    const PharaohEmpireRouteRecord *routes;
    /* Native tables at 0x0077592C and 0x0077646C, 20 route rows each. */
    PharaohEmpireTradeAmounts (*trade_amounts)[20];
    PharaohEmpireTradeAmounts (*trade_amount_defaults)[20];
} PharaohEmpireCityInitContext;

void pharaoh_empire_objects_init_cities(
    PharaohEmpireCityInitContext *context);

#endif
