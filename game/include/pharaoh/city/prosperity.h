#ifndef PHARAOH_CITY_PROSPERITY_H
#define PHARAOH_CITY_PROSPERITY_H

#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/core/percentage_scale.h"

typedef struct PharaohTempleWageBonusContext {
    const PharaohBuildingTypeRecord *buildings;
    const uint16_t *temple_count; /* 0x00EA5CE8 + player*0x49D8 */
    const int32_t *temple_building; /* 0x00EA5F9C + player*0x49D8 */
} PharaohTempleWageBonusContext;
typedef struct PharaohCompletedMonumentContext {
    PharaohMapSurfaceContext *surface;
    const int32_t *pyramid_anchor_offsets; /* 0x005F5D08 */
    const int16_t *sphinx_stage; /* 0x00EA5BAA + player*0x49D8 */
} PharaohCompletedMonumentContext;
typedef struct PharaohProsperityExplanationContext {
    /* Actual DWORD cells in native sum order; the player cells are player
       0's, each player record is 0x49D8 bytes further. */
    const int32_t *income[4]; /* 0x00EA601C, 0x00EA5CC4, 0x00EA44C0, 0x00EA44D8 */
    const int32_t *expense[5]; /* 0x00EA44F8, 0x00EA4500, 0x00EA44E8, 0x00EA448C, 0x00EA44E0 */
    const int32_t *value_ea44fc; /* 0x00EA44FC */
    const int32_t *value_ea41e4; /* 0x00EA41E4 */
    const int32_t *unfilled;     /* 0x00EA4474 */
    const int32_t *unemployment; /* 0x00EA446C */
    const int32_t *value_ea5e18; /* 0x00EA5E18 */
    const int32_t *value_ea447c; /* 0x00EA447C */
    const int32_t *value_ea3f78; /* 0x00EA3F78 */
    const int32_t *value_ea3f7c; /* 0x00EA3F7C */
    const int32_t *population;   /* 0x00EA1894 */
    const int32_t *value_ea5d58; /* 0x00EA5D58 */
    const int32_t *value_ea5be8; /* 0x00EA5BE8 */
    const int32_t *prosperity; /* 0x00EA5B40 */
    const int32_t *cap;        /* 0x00EA5F18 */
    int32_t *trend;            /* 0x00EA5B54 */
    int32_t *explanation;      /* 0x00EA5CA8 */
    const int32_t *current_year; /* 0x0078D7BC */
    const int16_t *scenario_start_year; /* 0x007848D8 */
    const PharaohTempleWageBonusContext *temple;
    const PharaohCompletedMonumentContext *monuments;
} PharaohProsperityExplanationContext;

/* Complete004C38F0 and00451B10. Monument result is logical AL only; no
   residual upper EAX/flags are exposed. Surface mode3 uses real map logic
   and the actual pyramid-placement scratch, without rendering callbacks. */
int32_t pharaoh_city_temple_complex_wage_bonus(
    const PharaohTempleWageBonusContext *);
uint8_t pharaoh_city_has_completed_monument(
    const PharaohCompletedMonumentContext *);
/* Complete0046E410. All player pointers bind the same actual current player.
   Real children leave that selector unchanged. Percentage faults propagate
   before monument checks/output stores, as the original exception does. */
PharaohPercentageScaleStatus pharaoh_city_ratings_prosperity_explanation(
    const PharaohProsperityExplanationContext *);

#endif
