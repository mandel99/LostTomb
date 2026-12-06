#ifndef PHARAOH_UI_POPULATION_ADVISOR_LIVE_H
#define PHARAOH_UI_POPULATION_ADVISOR_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include <stddef.h>
typedef struct PharaohPopulationAdvisorLive {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *draw;
    const int32_t *mode; /* 00605A40 */
    const int32_t *portrait,*graph_background,*bullet; /* F5681C,F55C5C,F5690C */
    const int32_t *current_player; /* EAAC28 */
    const uint8_t *players; /* EA1870, stride 0x49D8 */
    const int32_t *scenario_no_food; /* 00784BBC */
    const char *suffix; /* 0057C048 */
    void (*graph_age)(void *,int32_t,int32_t,int32_t); /* 00527360 */
    void (*graph_census)(void *,int32_t,int32_t,int32_t); /* 00527710 */
    void (*graph_history)(void *,int32_t,int32_t,int32_t); /* 005278E0 */
    int32_t (*food_supply)(void *); /* 00447530; adapt typed result with native divide-fault policy */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 004CCC30 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 004D6160 */
    /* Native IDIV faults for invalid divisor/overflow. This adapter must not return normally. */
    void (*divide_fault)(void *);
    void *user; /* user data of the callbacks above; draw operations keep their own */
} PharaohPopulationAdvisorLive;
void pharaoh_population_advisor_draw_live(const PharaohPopulationAdvisorLive *c); /* 00525CB0 */
#endif
