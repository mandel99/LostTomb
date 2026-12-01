#ifndef PHARAOH_UI_EMPIRE_MAP_LIVE_H
#define PHARAOH_UI_EMPIRE_MAP_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/events/event_queries.h"
#include <stddef.h>
typedef struct PharaohEmpireMapLive {
    const PharaohWindowGlobals *g;
    const PharaohWindowDrawOperations *draw;
    int32_t *animation,*route_animation; /* F53FD8,F53FE0 */
    const int32_t *display_width,*display_height; /* E38D9C,E38D98 */
    const int32_t *inset_x,*inset_y,*inset_bottom,*content_width,*content_height; /* 5D2A18,5D2A1C,5D2A20,5D2A10,5D2A14 */
    int32_t *view_width,*view_height,*scroll_x,*scroll_y,*draw_scroll_x,*draw_scroll_y; /* D3B574,D3B570,775910,77590C,D3B56C,D3B568 */
    int32_t *clip_left,*clip_top,*clip_right,*clip_bottom; /* D3B55C,D3B554,D3B558,D3B550 */
    const int32_t *background,*color_mode,*font,*image_count; /* F56DB4,E92DFC,F56F84,126517C */
    const int32_t *banner,*dots,*ship,*land; /* F56B0C,F568C4,F569B4,F569AC */
    const uint8_t *window,*editor_names; /* E38DDA,E39088 */
    const int32_t *expanded,*selected_object,*selected_route,*editor_mode; /* 784CB4,77591C,5D2A30,775928 */
    PharaohEmpireObjectRecord *objects; /* 77F748, 200 */
    PharaohEmpireRouteRecord *routes; /* 776FB0, 50 */
    const PharaohEmpireCityRecord *cities; /* 77DE00 */
    const PharaohSpriteImageRecord *images; /* 10D69F8 */
    PharaohEmpireEventMarker *markers; /* F535D0, 100 */
    int32_t *marker_count; /* F53FDC */
    const char *suffix; /* 57C048 */
    void (*dash_blink)(void *); /* 004CD810 */
    void (*dashed_rect)(void *,int32_t,int32_t,int32_t,int32_t); /* 004CD710 */
    void (*city_route_probe)(void *,int32_t); /* 00444920 */
    int32_t (*text_measure)(void *,int32_t,int32_t,int32_t); /* 004CC6C0 */
    uint8_t (*next_frame)(void *,int32_t,uint8_t); /* 0052F790 */
    const uint8_t *(*resolve_path)(void *,uint32_t);
    PharaohScenarioEvent *(*next_invasion)(void *,PharaohScenarioEvent *,int32_t); /* 0044BB90 */
    uint8_t (*event_running)(void *,PharaohScenarioEvent *); /* 0044D700 */
    int32_t (*months_remaining)(void *,PharaohScenarioEvent *); /* 0044D750 */
    PharaohScenarioEvent *(*next_request)(void *,PharaohScenarioEvent *); /* 0044BAF0 */
    uint8_t (*request_progress)(void *,PharaohScenarioEvent *,int32_t *,int32_t *,uint8_t *,int32_t *); /* 00449750 */
} PharaohEmpireMapLive;
void pharaoh_empire_map_draw_live(const PharaohEmpireMapLive *c); /* 0052F8B0 */
#endif
