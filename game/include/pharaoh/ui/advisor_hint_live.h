#ifndef PHARAOH_ADVISOR_HINT_LIVE_H
#define PHARAOH_ADVISOR_HINT_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohAdvisorHintLive {
    uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *button_parameter; /* 0x00D3B198 */
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    const uint8_t *button_visible; /* 0x006FDC88 */
    PharaohImageButtonRecord *const *buttons; /* 0x005F78F0 */
    void *user;
    int32_t (*food_supply)(void *); /* 447530, native EAX; adapter must propagate IDIV faults */
    const uint8_t *(*next_request)(void *,const uint8_t *); /* 44BAF0, receiver 785D70 */
    uint8_t (*request_enabled)(void *,const uint8_t *); /* 44D4C0 */
    int32_t (*invasion_running)(void *); /* 446610 */
    int32_t (*flood_quality)(void *); /* 4BD590, receiver D38360 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 4D6160 */
} PharaohAdvisorHintLive;
void pharaoh_advisor_hint_draw_live(const PharaohAdvisorHintLive *); /* 00538050 */
#endif
