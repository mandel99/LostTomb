#ifndef PHARAOH_SCENARIO_GOALS_LIVE_H
#define PHARAOH_SCENARIO_GOALS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohScenarioGoalsLive {
    const PharaohWindowDrawOperations *draw;
    const volatile int32_t *origin_x,*origin_y,*focus,*normal_font,*title_font;
    const volatile int16_t *scenario_mode; /* 784B60 */
    const volatile uint8_t *goal_phase; /* 784CBE */
    const volatile int32_t *goal_count,*goal_type; /* 784C34,784C38 */
    const volatile uint8_t *goal_flags; /* 784C3C, four bytes */
    const volatile int32_t *goal_population,*goal_prosperity,*goal_rating; /* 784C24,784C28,784C30 */
    const volatile int32_t *date_goal_1_enabled,*date_goal_1,*date_goal_2_enabled,*date_goal_2,*final_goal_enabled,*final_goal; /* 784C48..784C5C */
    const volatile int16_t *start_year; /* 7848D8 */
    volatile int32_t *text_width; /* E20778 */
    const char *suffix; /* 57C048 */
    void *user;
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCE90 */
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCCB0 */
    int32_t (*goal_text_count)(void *); /* 4F4FF0 */
} PharaohScenarioGoalsLive;
void pharaoh_scenario_goals_draw_live(const PharaohScenarioGoalsLive *c); /* 00533470 */
#endif
