#ifndef PHARAOH_CITY_LABOR_UNEMPLOYMENT_H
#define PHARAOH_CITY_LABOR_UNEMPLOYMENT_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/city/labor.h"
#include "pharaoh/ui/city_message_publish.h"

/* Typed view of the native 0x49D8-byte city bank fields used here. */
typedef struct PharaohUnemploymentCity {
    uint8_t reserved_0000[0x2bfc];
    int32_t unemployment_percentage;
    int32_t unemployment_percentage_for_senate;
    int32_t workers_needed;
    uint8_t reserved_2c08[0x49d8 - 0x2c08];
} PharaohUnemploymentCity;

_Static_assert(sizeof(PharaohUnemploymentCity) == 0x49d8 &&
    offsetof(PharaohUnemploymentCity, unemployment_percentage) == 0x2bfc &&
    offsetof(PharaohUnemploymentCity, workers_needed) == 0x2c04,
    "native unemployment city fields");

typedef struct PharaohUnemploymentContext {
    PharaohUnemploymentCity *cities;
    const uint32_t *current_player;
    const PharaohCityLaborContext *labor;
    const int16_t *scenario_start_year;
    const int32_t *current_year;
    int32_t *workers_message_delay;
    const PharaohCityMessagePublishContext *messages;
} PharaohUnemploymentContext;

/* Complete typed C translation of Pharaoh.exe 0x00459350. */
void pharaoh_city_labor_update_unemployment(const PharaohUnemploymentContext *context);

#endif
