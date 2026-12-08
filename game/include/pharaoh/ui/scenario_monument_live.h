#ifndef PHARAOH_SCENARIO_MONUMENT_LIVE_H
#define PHARAOH_SCENARIO_MONUMENT_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/monuments/stages.h"
typedef struct PharaohScenarioMonumentButton { int16_t rect[4]; uint8_t other[20]; } PharaohScenarioMonumentButton;
typedef struct PharaohScenarioMonumentLive {
    const PharaohWindowDrawOperations *draw;
    const volatile int32_t *origin_x; /* 0x00E38DA8 */
    const volatile int32_t *origin_y; /* 0x00E38DA4 */
    const volatile int32_t *focus; /* 0x007056C8 */
    const volatile int32_t *normal_font; /* 0x00F56F8C */
    const volatile int32_t *title_font; /* 0x00F56FB4 */
    const volatile int32_t *resource_image; /* 0x00F571FC */
    const volatile uint32_t *phase; /* 0x00784CBC */
    const volatile int32_t *scenario_mode; /* 0x00D3B198 */
    int16_t *slots; /* 0x00784DE0, 3 */
    const PharaohMonumentMenuOption *options; /* 0x005D19C8, stride 16 */
    int32_t *resource_goals; /* 0x00784DE8, 36 */
    volatile uint8_t *rating_enabled; /* 0x00784C3E */
    volatile int32_t *rating_goal; /* 0x00784C2C */
    const PharaohScenarioMonumentButton *buttons; /* 0x005C6F08, 18 entries */
    const PharaohScenarioMonumentButton *phase_button; /* 0x005C7100 */
    const char *rating_suffix; /* 0x007027D4 */
    const char *resource_suffix; /* 0x0057C048 */
    void *user;
    uint8_t (*valid_option)(void *,int32_t); /* 0x0040C8B0 */
    uint8_t (*resource_allowed)(void *,int32_t); /* 0x00442870 */
    double (*rating)(void *,int32_t); /* 0x004F78A0, ST(0); truncated like 56133C */
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
} PharaohScenarioMonumentLive;
void pharaoh_scenario_monument_draw_live(const PharaohScenarioMonumentLive *c); /* 005374A0 */
#endif
