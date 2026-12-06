#ifndef PHARAOH_SCENARIO_MONUMENT_LIVE_H
#define PHARAOH_SCENARIO_MONUMENT_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/monuments/stages.h"
typedef struct PharaohScenarioMonumentButton { int16_t rect[4]; uint8_t other[20]; } PharaohScenarioMonumentButton;
typedef struct PharaohScenarioMonumentLive {
    const PharaohWindowDrawOperations *draw;
    const volatile int32_t *origin_x,*origin_y,*focus,*normal_font,*title_font,*resource_image; /* E38DA8,E38DA4,7056C8,F56F8C,F56FB4,F571FC */
    const volatile uint32_t *phase; /* 784CBC */
    const volatile int32_t *scenario_mode; /* D3B198 */
    int16_t *slots; /* 784DE0, 3 */
    const PharaohMonumentMenuOption *options; /* 5D19C8, stride 16 */
    int32_t *resource_goals; /* 784DE8, 36 */
    volatile uint8_t *rating_enabled; /* 784C3E */
    volatile int32_t *rating_goal; /* 784C2C */
    const PharaohScenarioMonumentButton *buttons; /* 5C6F08, 18 entries */
    const PharaohScenarioMonumentButton *phase_button; /* 5C7100 */
    const char *rating_suffix,*resource_suffix;
    void *user;
    uint8_t (*valid_option)(void *,int32_t); /* 40C8B0 */
    uint8_t (*resource_allowed)(void *,int32_t); /* 442870 */
    int32_t (*rating)(void *,int32_t); /* 4F78A0 then 56133C; native x87 adapter */
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCE90 */
} PharaohScenarioMonumentLive;
void pharaoh_scenario_monument_draw_live(const PharaohScenarioMonumentLive *c); /* 005374A0 */
#endif
