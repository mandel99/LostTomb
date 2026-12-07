#ifndef PHARAOH_CITY_TAXES_H
#define PHARAOH_CITY_TAXES_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/percentage_scale.h"

typedef struct PharaohHouseTaxMetric {
    uint32_t metric;
    uint8_t opaque_04[84];
} PharaohHouseTaxMetric;
typedef struct PharaohTaxWeightedBand {
    uint32_t collected,uncollected;
} PharaohTaxWeightedBand;

typedef struct PharaohCityTaxContext {
    PharaohBuildingTypeRecord *buildings;
    const int32_t *highest_building_id; /* 0x0078D790 */
    const PharaohHouseTaxMetric *metrics; /* 0x0070CE18, strided field, 88 bytes */
    const int32_t *tax_rate; /* player + 0x0008 */
    const uint32_t *difficulty; /* 0x00E39080, full DWORD */
    const uint32_t *month;      /* 0x0078D7C0, full DWORD */
    const int32_t *difficulty_scales; /* 0x005D1974 */
    /* All city fields below belong to the actual current player; native
       per-player stride49D8. Percentage children do not change that player. */
    uint32_t *population_collected;   /* player + 0x2C20, 2 DWORDs */
    uint32_t *population_uncollected; /* player + 0x2C28, 2 DWORDs */
    PharaohTaxWeightedBand *weighted; /* player + 0x2C54, 2 rows */
    uint32_t *tier_population; /* player + 0x268C, 20 DWORDs */
    uint32_t *year_collected;   /* player + 0x2C3C, 2 DWORDs */
    uint32_t *year_uncollected; /* player + 0x2C44, 2 DWORDs */
    uint32_t *coverage; /* player + 0x2C30, 3 DWORDs */
    uint32_t *treasury;        /* player + 0x000C */
    uint32_t *taxes_this_year; /* player + 0x2C4C */
    uint32_t *forecast;        /* player + 0x45EC */
} PharaohCityTaxContext;

/* Complete004599D0 and00459D20. Inputs bind actual shared native fields.
   Collection reports native percentage IDIV overflow via the existing C
   status, retaining prior effects and skipping the faulted coverage store. */
PharaohPercentageScaleStatus pharaoh_city_taxes_collect_month(
    const PharaohCityTaxContext *);
void pharaoh_city_taxes_estimate(const PharaohCityTaxContext *);

#endif
