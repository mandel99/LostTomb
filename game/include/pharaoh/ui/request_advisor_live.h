#ifndef PHARAOH_REQUEST_ADVISOR_LIVE_H
#define PHARAOH_REQUEST_ADVISOR_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/commerce/empire_queries.h"

typedef struct PharaohRequestAdvisorLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    const uint8_t *players; /* EA1870, stride 49D8 */
    const int32_t *current_player; /* EAAC28 */
    const uint8_t *route_records; /* 7770F0, byte at stride 144h */
    const PharaohEmpireCityRecord *cities; /* 77DE00 */
    const uint8_t *alternate_city_names; /* E39088 */
    const int32_t *advisor_image_base, *route_image_base, *resource_image_base; /* F5681C, F56B04, F571FC */
    const char *number_suffix; /* 57C048 */
    void *user;
    void (*update_gift_costs)(void *); /* 4E7DB0 */
    const PharaohScenarioEvent *(*next_request)(void *,const PharaohScenarioEvent *); /* 44BAF0, receiver 785D70 */
    uint8_t (*enabled)(void *,const PharaohScenarioEvent *); /* 44D4C0 */
    int32_t (*route_city)(void *,int32_t); /* 4449D0 */
    int32_t (*months_until_due)(void *,const PharaohScenarioEvent *); /* 44C9A0 */
    int32_t (*months_left)(void *,const PharaohScenarioEvent *); /* 44C100 */
    const uint8_t *(*player_name)(void *); /* 447840, no logical arguments */
    void (*draw_name)(void *,const uint8_t *,int32_t,int32_t,int32_t,uint16_t); /* 4CC770: same four preceding args remain on stack */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 4CCC30 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 4D6160 */
} PharaohRequestAdvisorLive;
void pharaoh_request_advisor_draw_live(const PharaohRequestAdvisorLive *); /* 00523EA0 */
#endif
