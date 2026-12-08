#ifndef PHARAOH_ADVISOR_GRAPHS_LIVE_H
#define PHARAOH_ADVISOR_GRAPHS_LIVE_H
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/ui/unit_panel_live.h"
#include <stdint.h>
typedef struct PharaohAdvisorGraphsLive {
    const uint8_t *players; /* 0x00EA1870, stride49D8 */
    const int32_t *player; /* 0x00EAAC28 */
    int32_t *scale; /* 0x00F53DCC */
    int32_t *shift; /* 0x00F53DC8 */
    int32_t *clip_bottom; /* 0x00D3B550 */
    const int32_t *screen_height; /* 0x00E38DAC */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *image_base; /* 0x00F56904 */
    const int32_t *font_id; /* 0x00F56F84 */
    PharaohGraphicsPrimitives *graphics;
    PharaohImageDrawContext *drawing;
    const PharaohBitmapTextCenteredNativeContext *number;
    char *scratch;
    const char *suffix; /* 0x0057C048 */
    const PharaohUiTextLayoutContext *text;
    const PharaohBitmapFont *font;
} PharaohAdvisorGraphsLive;
void pharaoh_advisor_draw_population_age_graph(PharaohAdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y); /*00527710*/
void pharaoh_advisor_draw_population_age_group_graph(PharaohAdvisorGraphsLive *c,int32_t large,int32_t x,int32_t y); /*005278E0*/
typedef struct PharaohAdvisorPanelLive {
    uint8_t *players; /* 0x00EA1870 */
    const int32_t *player; /* 0x00EAAC28 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    int32_t *x; /* 0x00F53F0C */
    int32_t *y; /* 0x00F53F08 */
    int32_t *width; /* 0x00F53F04 */
    int32_t *height; /* 0x00F53F00 */
    const int32_t *animation; /* 0x00F53F48 */
    const int32_t *title_image; /* 0x00F5681C */
    const int32_t *religion_image; /* 0x00F55C5C */
    const int32_t *font_title_id; /* 0x00F56FB4 */
    const int32_t *font_small_id; /* 0x00F56F8C */
    const int32_t *font_body_id; /* 0x00F56F9C */
    const PharaohBitmapFont *font_title,*font_small,*font_body;
    int32_t *text_width; /* 0x00E20778 */
    const int16_t *god_available; /* 0x007848E2 */
    const int32_t *provision_amounts; /* 0x00784DE8 */
    PharaohGraphicsPrimitives *graphics;
    PharaohImageDrawContext *drawing;
    const PharaohPanelFrameNativeContext *panel;
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohUiTextLayoutContext *text;
    const PharaohUnitPanelLiveContext *unit_panel;
    void *user_data;
    void (*draw_religion_details)(void *); /* 0x00529530 */
} PharaohAdvisorPanelLive;
void pharaoh_advisor_draw_provision_panel(PharaohAdvisorPanelLive *c); /*0052B520*/
void pharaoh_advisor_draw_religion_panel(PharaohAdvisorPanelLive *c); /*00529320*/
#endif
