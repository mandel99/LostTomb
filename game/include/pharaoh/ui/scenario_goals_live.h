#ifndef PHARAOH_SCENARIO_GOALS_LIVE_H
#define PHARAOH_SCENARIO_GOALS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohScenarioGoalsLive {
    const PharaohWindowDrawOperations *draw;
    const volatile int32_t *origin_x,*origin_y,*focus,*normal_font,*title_font; /* 0x00E38DA8, 0x00E38DA4, 0x007056C8, 0x00F56F8C, 0x00F56FB4 */
    const volatile int16_t *scenario_mode; /* 0x00784B60 */
    const volatile uint8_t *goal_phase; /* 0x00784CBE */
    const volatile int32_t *goal_count,*goal_type; /* 0x00784C34, 0x00784C38 */
    const volatile uint8_t *goal_flags; /* 0x00784C3C, four bytes */
    const volatile int32_t *goal_population,*goal_prosperity,*goal_rating; /* 0x00784C24, 0x00784C28, 0x00784C30 */
    const volatile int32_t *date_goal_1_enabled,*date_goal_1,*date_goal_2_enabled,*date_goal_2,*final_goal_enabled,*final_goal; /* 0x00784C48, 0x00784C4C, 0x00784C50, 0x00784C54, 0x00784C58, 0x00784C5C */
    const volatile int16_t *start_year; /* 0x007848D8 */
    volatile int32_t *text_width; /* 0x00E20778 */
    const char *suffix; /* 0x0057C048 */
    void *user;
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCCB0 */
    int32_t (*goal_text_count)(void *); /* 0x004F4FF0 */
} PharaohScenarioGoalsLive;
void pharaoh_scenario_goals_draw_live(const PharaohScenarioGoalsLive *c); /* 00533470 */
#endif
