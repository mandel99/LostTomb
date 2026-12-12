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
    int32_t *animation; /* 0x00F53FD8 */
    int32_t *route_animation; /* 0x00F53FE0 */
    const int32_t *display_width; /* 0x00E38D9C */
    const int32_t *display_height; /* 0x00E38D98 */
    const int32_t *inset_x; /* 0x005D2A18 */
    const int32_t *inset_y; /* 0x005D2A1C */
    const int32_t *inset_bottom; /* 0x005D2A20 */
    const int32_t *content_width; /* 0x005D2A10 */
    const int32_t *content_height; /* 0x005D2A14 */
    int32_t *view_width; /* 0x00D3B574 */
    int32_t *view_height; /* 0x00D3B570 */
    int32_t *scroll_x; /* 0x00775910 */
    int32_t *scroll_y; /* 0x0077590C */
    int32_t *draw_scroll_x; /* 0x00D3B56C */
    int32_t *draw_scroll_y; /* 0x00D3B568 */
    int32_t *clip_left; /* 0x00D3B55C */
    int32_t *clip_top; /* 0x00D3B554 */
    int32_t *clip_right; /* 0x00D3B558 */
    int32_t *clip_bottom; /* 0x00D3B550 */
    const int32_t *background; /* 0x00F56DB4 */
    const int32_t *pixel_mode; /* 0x00E92DFC */
    const int32_t *font; /* 0x00F56F84 */
    const int32_t *image_count; /* 0x0126517C */
    const int32_t *banner; /* 0x00F56B0C */
    const int32_t *dots; /* 0x00F568C4 */
    const int32_t *ship; /* 0x00F569B4 */
    const int32_t *land; /* 0x00F569AC */
    const uint8_t *window; /* 0x00E38DDA */
    const uint8_t *editor_names; /* 0x00E39088 */
    const int32_t *expanded; /* 0x00784CB4 */
    const int32_t *selected_object; /* 0x0077591C */
    const int32_t *selected_route; /* 0x005D2A30 */
    const int32_t *empire_tool; /* 0x00775928, PharaohEmpireEditorTool */
    PharaohEmpireObjectRecord *objects; /* 0x0077F748, 200 */
    PharaohEmpireRouteRecord *routes; /* 0x00776FB0, 50 */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const PharaohSpriteImageRecord *images; /* 0x010D69F8 */
    PharaohEmpireEventMarker *markers; /* 0x00F535D0, 100 */
    int32_t *marker_count; /* 0x00F53FDC */
    const char *suffix; /* 0x0057C048 */
    void (*dash_blink)(void *); /* 0x004CD810 */
    void (*dashed_rect)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD710 */
    void (*city_route_probe)(void *,int32_t); /* 0x00444920 */
    int32_t (*text_measure)(void *,int32_t,int32_t,int32_t); /* 0x004CC6C0 */
    uint8_t (*next_frame)(void *,int32_t,uint8_t); /* 0x0052F790 */
    PharaohScenarioEvent *(*next_invasion)(void *,PharaohScenarioEvent *,int32_t); /* 0x0044BB90 */
    uint8_t (*event_running)(void *,PharaohScenarioEvent *); /* 0x0044D700 */
    int32_t (*months_remaining)(void *,PharaohScenarioEvent *); /* 0x0044D750 */
    PharaohScenarioEvent *(*next_request)(void *,PharaohScenarioEvent *); /* 0x0044BAF0 */
    uint8_t (*request_progress)(void *,PharaohScenarioEvent *,int32_t *,int32_t *,uint8_t *,int32_t *); /* 0x00449750 */
} PharaohEmpireMapLive;
void pharaoh_empire_map_draw_live(const PharaohEmpireMapLive *c); /* 0x0052F8B0 */
#endif
