#pragma once

#include "building/TypeQueries.h"
#include "core/PercentageScale.h"

typedef struct HouseTaxMetric {
    uint32_t metric;
    uint8_t opaque04[84];
} HouseTaxMetric;
typedef struct TaxWeightedBand {
    uint32_t collected,uncollected;
} TaxWeightedBand;

typedef struct CityTaxContext {
    BuildingTypeRecord *buildings;
    const int32_t *highestBuildingId; /* 0x0078D790 */
    const HouseTaxMetric *metrics; /* 0x0070CE18, strided field, 88 bytes */
    const int32_t *taxRate; /* player + 0x0008 */
    const uint32_t *difficulty; /* 0x00E39080, full DWORD */
    const uint32_t *month;      /* 0x0078D7C0, full DWORD */
    const int32_t *difficultyScales; /* 0x005D1974 */
    /* All city fields below belong to the actual current player; native
       per-player stride49D8. Percentage children do not change that player. */
    uint32_t *populationCollected;   /* player + 0x2C20, 2 DWORDs */
    uint32_t *populationUncollected; /* player + 0x2C28, 2 DWORDs */
    TaxWeightedBand *weighted; /* player + 0x2C54, 2 rows */
    uint32_t *tierPopulation; /* player + 0x268C, 20 DWORDs */
    uint32_t *yearCollected;   /* player + 0x2C3C, 2 DWORDs */
    uint32_t *yearUncollected; /* player + 0x2C44, 2 DWORDs */
    uint32_t *coverage; /* player + 0x2C30, 3 DWORDs */
    uint32_t *treasury;        /* player + 0x000C */
    uint32_t *taxesThisYear; /* player + 0x2C4C */
    uint32_t *forecast;        /* player + 0x45EC */
} CityTaxContext;

/* Complete004599D0 and00459D20. Inputs bind actual shared native fields.
   Collection reports native percentage IDIV overflow via the existing C
   status, retaining prior effects and skipping the faulted coverage store. */
PercentageScaleStatus CityTaxesCollectMonth(
    const CityTaxContext *);
void CityTaxesEstimate(const CityTaxContext *);
