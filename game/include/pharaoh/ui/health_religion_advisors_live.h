#ifndef PHARAOH_HEALTH_RELIGION_ADVISORS_LIVE_H
#define PHARAOH_HEALTH_RELIGION_ADVISORS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/scenario/player_record.h"
typedef struct PharaohHealthReligionAdvisorLive {
    const PharaohWindowDrawOperations *draw;
    PharaohWindowGlobals g;
    const volatile int32_t *image_base; /* 0x00F5681C */
    const volatile int32_t *service_counts; /* 0x0070573C */
    const volatile int32_t *coverage; /* 0x0078D5F0 */
    const volatile uint32_t *current_player; /* 0x00EAAC28 */
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    volatile int32_t *text_height; /* 0x00E20774 */
    const char *suffix; /* 0x0057C048 */
    void *user;
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    const int16_t *god_enabled; /* 0x007848E2, 5 */
    const int16_t *temple_enabled; /* 0x00784DB0, 5 (7848E2+0x4ce) */
    const uint8_t *god_buttons; /* 0x005C59E8, 28-byte stride */
    const int32_t *building_counts; /* 0x00705AF0 */
    volatile int32_t *religion_mode; /* 0x00EADD44 */
    const volatile int32_t *wrath_bolt_image,*happy_ankh_image; /* 0x00F56794, 0x00F56464 */
    void (*select_angriest)(void *); /* 0x004E9F50 */
    void (*religion_footer)(void *); /* 0x00528F10 */
} PharaohHealthReligionAdvisorLive;
void pharaoh_advisor_health_draw_live(const PharaohHealthReligionAdvisorLive *c); /* 00527BF0 */
void pharaoh_advisor_religion_draw_live(const PharaohHealthReligionAdvisorLive *c); /* 005298E0 */
#endif
