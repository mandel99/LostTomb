#ifndef PHARAOH_HEALTH_RELIGION_ADVISORS_LIVE_H
#define PHARAOH_HEALTH_RELIGION_ADVISORS_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohHealthReligionAdvisorLive {
    const PharaohWindowDrawOperations *draw;
    PharaohWindowGlobals g;
    const volatile int32_t *image_base; /* F5681C */
    const volatile int32_t *service_counts; /* 70573C */
    const volatile int32_t *coverage; /* 78D5F0 */
    const volatile uint32_t *current_player; /* EAAC28 */
    const uint8_t *players; /* EA1870, stride 49D8 */
    volatile int32_t *text_height; /* E20774 */
    const char *suffix; /* 57C048 */
    void *user;
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCE90 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 4D6160 */
    const int16_t *god_enabled; /* 7848E2, 5 */
    const int16_t *temple_enabled; /* 784DB0, 5 (7848E2+0x4ce) */
    const uint8_t *god_buttons; /* 5C59E8, 28-byte stride */
    const int32_t *building_counts; /* 705AF0 */
    volatile int32_t *religion_mode; /* EADD44 */
    const volatile int32_t *blessing_image,*curse_image; /* F56794,F56464 */
    void (*select_angriest)(void *); /* 4E9F50 */
    void (*religion_footer)(void *); /* 528F10 */
} PharaohHealthReligionAdvisorLive;
void pharaoh_advisor_health_draw_live(const PharaohHealthReligionAdvisorLive *c); /* 00527BF0 */
void pharaoh_advisor_religion_draw_live(const PharaohHealthReligionAdvisorLive *c); /* 005298E0 */
#endif
