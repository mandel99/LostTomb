#ifndef PHARAOH_CITY_LABOR_H
#define PHARAOH_CITY_LABOR_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/city/labor_types.h"
#include "pharaoh/core/percentage_scale.h"
#include "pharaoh/simulation/industry_queries.h"

typedef struct PharaohLaborTypeCategory {
    int32_t category;
    uint8_t opaque_04[16];
} PharaohLaborTypeCategory;
typedef struct PharaohLaborBuildingModel {
    int32_t workers;
    uint8_t opaque_04[36];
} PharaohLaborBuildingModel;
typedef struct PharaohLaborWeight {
    int32_t category,weight;
} PharaohLaborWeight;

typedef struct PharaohCityLaborContext {
    /* Ten20-byte rows atEA439C + actual player*49D8. Category9 participates
       in total demand and the sufficient-workers path; priority/weight and
       shortage sums use categories0..8, as in the original. */
    PharaohLaborCategory *categories; /* 0x00EA439C */
    const int32_t *available; /* 0x00EA4398 */
    /* The four results belong to the same current player record. */
    int32_t *employed; /* 0x00EA4464 */
    int32_t *free_workers; /* 0x00EA4468 */
    int32_t *unemployment_rate; /* 0x00EA446C */
    int32_t *unfilled; /* 0x00EA4474 */
    const PharaohLaborWeight *weights; /* 0x005DA44C, nine pairs, stride 8 */
    const PharaohLaborTypeCategory *type_categories; /* 0x005D06EC, stride 20 */
    const PharaohLaborBuildingModel *models; /* 0x00705EB8, stride 40 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highest_building_id; /* 0x0078D790 */
    const int16_t *resource_flags; /* 0x00EA4126, player record of 0x24EC WORDs */
    /* Existing real488050 C owner and its genuine predicate bindings. */
    const PharaohIndustryQueryContext *industry;
} PharaohCityLaborContext;

/* Complete00459100/00459400/004595A0. Borrow actual live fields and tables.
   The allocator reports the existing percentage helper's native IDIV fault
   status; on that fault the final rate store is not reached. This status is
   a C fault channel, not a claim about residual native EAX. */
void pharaoh_city_labor_rebuild_demand(const PharaohCityLaborContext *);
PharaohPercentageScaleStatus pharaoh_city_labor_allocate_categories(
    const PharaohCityLaborContext *);
void pharaoh_city_labor_rebuild_building_shares(const PharaohCityLaborContext *);

typedef struct PharaohFerryContext PharaohFerryContext;
/* Complete00459670. Ferry and labor contexts borrow the same building pool;
   actual children leave the selected player unchanged. */
void pharaoh_city_labor_assign_buildings(const PharaohCityLaborContext *,
    PharaohFerryContext *);

#endif
