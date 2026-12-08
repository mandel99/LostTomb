#ifndef PHARAOH_REQUEST_ADVISOR_LIVE_H
#define PHARAOH_REQUEST_ADVISOR_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/commerce/empire_queries.h"

typedef struct PharaohRequestAdvisorLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *route_records; /* 0x007770F0, byte at stride 144h */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const uint8_t *alternate_city_names; /* 0x00E39088 */
    const int32_t *advisor_image_base, *route_image_base, *resource_image_base; /* 0x00F5681C, 0x00F56B04, 0x00F571FC */
    const char *number_suffix; /* 0x0057C048 */
    void *user;
    void (*update_gift_costs)(void *); /* 0x004E7DB0 */
    const PharaohScenarioEvent *(*next_request)(void *,const PharaohScenarioEvent *); /* 0x0044BAF0, receiver 785D70 */
    uint8_t (*enabled)(void *,const PharaohScenarioEvent *); /* 0x0044D4C0 */
    int32_t (*route_city)(void *,int32_t); /* 0x004449D0 */
    int32_t (*months_until_due)(void *,const PharaohScenarioEvent *); /* 0x0044C9A0 */
    int32_t (*months_left)(void *,const PharaohScenarioEvent *); /* 0x0044C100 */
    const uint8_t *(*player_name)(void *); /* 0x00447840, no logical arguments */
    void (*draw_name)(void *,const uint8_t *,int32_t,int32_t,int32_t,uint16_t); /* 4CC770: same four preceding args remain on stack */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
} PharaohRequestAdvisorLive;
void pharaoh_request_advisor_draw_live(const PharaohRequestAdvisorLive *); /* 00523EA0 */
#endif
