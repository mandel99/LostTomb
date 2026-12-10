#ifndef PHARAOH_CITY_SUMMARY_LIVE_H
#define PHARAOH_CITY_SUMMARY_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/population/food_supply_query.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/ui/message_tokens.h"
#include "pharaoh/simulation/flood_simulation.h"

typedef struct PharaohCitySummaryButton {
    int16_t rect[4];
    uint8_t input_fields[20];
} PharaohCitySummaryButton;
_Static_assert(sizeof(PharaohCitySummaryButton)==28,"native rect stride");
typedef struct PharaohCitySummaryLive {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *draw;
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *portrait_image; /* 0x00F5681C */
    const int32_t *row_image; /* 0x00F5690C */
    const PharaohCitySummaryButton *rows; /* 0x005C5878, 13 records */
    const int32_t *scenario_flag; /* 0x00784BBC */
    const PharaohFoodSupplyQueryContext *food;
    PharaohScenarioEvent *events; /* 0x00785D74 */
    const int32_t *event_count; /* 0x00785D70 */
    const PharaohMessageTokenContext *messages;
    const PharaohFloodplainSettings *flood; /* 0x00D38360 */
    const int32_t *flood_month; /* 0x00D38360 */
    const int32_t *flood_phase; /* 0x00D386D0 */
    const PharaohBuildingTypeRecord *buildings;
    const int32_t *osiris_complex_id;
    const int16_t *osiris_complex_count;
    const char *number_suffix; /* 0x0057C048 */
    const char *percent_suffix; /* 0x005E03FC */
    const char *money_suffix; /* 0x005F89CC */
    void (*number_rect)(void *,int32_t,int32_t,const char *,const int16_t *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD290 */
    /* Native IDIV faults have no normal return. Bind a nonreturning fault adapter.
       If the adapter returns, this C routine aborts drawing immediately. */
    void (*divide_fault)(void *);
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160, advice 0x00538050 */
} PharaohCitySummaryLive;
void pharaoh_city_summary_draw_live(const PharaohCitySummaryLive *c); /* 0052C570 */
struct PharaohRequestListOperations;
/* 0x00538050 (window 0x4F background): advice for summary row `row` (D3B198). Stores the
   advisor index at *advisor_cell (player+0x4768) and, when menu_flags (6FDC88) enables it,
   draws that advisor's button advisor_buttons[index] (table 5F78F0). Draws nothing for a
   negative entry. Returns 0 only when divide_fault stopped it. */
int32_t pharaoh_city_summary_advice_live(const PharaohCitySummaryLive *c,
    const struct PharaohRequestListOperations *requests,int32_t row,int32_t *advisor_cell,
    const uint8_t *menu_flags,PharaohImageButtonRecord *const *advisor_buttons);
#endif
