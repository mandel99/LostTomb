#ifndef PHARAOH_ADVISOR_GRAPHS_LIVE_H
#define PHARAOH_ADVISOR_GRAPHS_LIVE_H
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/ui/unit_panel_live.h"
#include <stdint.h>
typedef struct PharaohAdvisorGraphsLive {
    const uint8_t *players; /* EA1870, stride49D8 */
    const int32_t *player; /* EAAC28 */
    int32_t *scale,*shift,*clip_bottom; /* F53DCC,F53DC8,D3B550 */
    const int32_t *screen_height,*origin_x,*origin_y,*image_base,*font_id;
    PharaohGraphicsPrimitives *graphics;
    PharaohImageDrawContext *drawing;
    const PharaohBitmapTextCenteredNativeContext *number;
    char *scratch; const char *suffix; /* 57C048 */
    const PharaohUiTextLayoutContext *text;
    const PharaohBitmapFont *font;
} PharaohAdvisorGraphsLive;
void pharaoh_advisor_draw_population_age_graph(PharaohAdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y); /*00527710*/
void pharaoh_advisor_draw_population_age_group_graph(PharaohAdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y); /*005278E0*/
typedef struct PharaohAdvisorPanelLive {
    uint8_t *players; const int32_t *player; /* EA1870, EAAC28 */
    const int32_t *origin_x,*origin_y;
    int32_t *x,*y,*width,*height; /* F53F0C,08,04,00 */
    const int32_t *animation,*title_image,*religion_image;
    const int32_t *font_title_id,*font_small_id,*font_body_id;
    const PharaohBitmapFont *font_title,*font_small,*font_body;
    int32_t *text_width; /* E20778 */
    const int16_t *god_available; /* 7848E2 */
    const int32_t *provision_amounts; /* 00784DE8 */
    PharaohGraphicsPrimitives *graphics;
    PharaohImageDrawContext *drawing;
    const PharaohPanelFrameNativeContext *panel;
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohUiTextLayoutContext *text;
    const PharaohUnitPanelLiveContext *unit_panel;
    void *user_data;
    void (*draw_religion_details)(void *); /*00529530*/
} PharaohAdvisorPanelLive;
void pharaoh_advisor_draw_provision_panel(PharaohAdvisorPanelLive *c); /*0052B520*/
void pharaoh_advisor_draw_religion_panel(PharaohAdvisorPanelLive *c); /*00529320*/
#endif
