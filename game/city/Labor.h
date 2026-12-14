#pragma once

#include "building/TypeQueries.h"
#include "city/LaborTypes.h"
#include "core/PercentageScale.h"
#include "simulation/IndustryQueries.h"

typedef struct LaborTypeCategory {
    int32_t category;
    uint8_t opaque04[16];
} LaborTypeCategory;
typedef struct LaborBuildingModel {
    int32_t workers;
    uint8_t opaque04[36];
} LaborBuildingModel;
typedef struct LaborWeight {
    int32_t category,weight;
} LaborWeight;

typedef struct CityLaborContext {
    /* Ten20-byte rows atEA439C + actual player*49D8. Category9 participates
       in total demand and the sufficient-workers path; priority/weight and
       shortage sums use categories0..8, as in the original. */
    LaborCategory *categories; /* 0x00EA439C */
    const int32_t *available; /* 0x00EA4398 */
    /* The four results belong to the same current player record. */
    int32_t *employed; /* 0x00EA4464 */
    int32_t *freeWorkers; /* 0x00EA4468 */
    int32_t *unemploymentRate; /* 0x00EA446C */
    int32_t *unfilled; /* 0x00EA4474 */
    const LaborWeight *weights; /* 0x005DA44C, nine pairs, stride 8 */
    const LaborTypeCategory *typeCategories; /* 0x005D06EC, stride 20 */
    const LaborBuildingModel *models; /* 0x00705EB8, stride 40 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highestBuildingId; /* 0x0078D790 */
    const int16_t *resourceFlags; /* 0x00EA4126, player record of 0x24EC WORDs */
    /* Existing real488050 C owner and its genuine predicate bindings. */
    const IndustryQueryContext *industry;
} CityLaborContext;

/* Complete00459100/00459400/004595A0. Borrow actual live fields and tables.
   The allocator reports the existing percentage helper's native IDIV fault
   status; on that fault the final rate store is not reached. This status is
   a C fault channel, not a claim about residual native EAX. */
void CityLaborRebuildDemand(const CityLaborContext *);
PercentageScaleStatus CityLaborAllocateCategories(
    const CityLaborContext *);
void CityLaborRebuildBuildingShares(const CityLaborContext *);

typedef struct FerryContext FerryContext;
/* Complete00459670. Ferry and labor contexts borrow the same building pool;
   actual children leave the selected player unchanged. */
void CityLaborAssignBuildings(const CityLaborContext *,
    FerryContext *);
