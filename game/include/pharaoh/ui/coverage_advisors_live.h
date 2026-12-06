#ifndef PHARAOH_UI_COVERAGE_ADVISORS_LIVE_H
#define PHARAOH_UI_COVERAGE_ADVISORS_LIVE_H
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/ui/panel_frame.h"
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/population/culture_metrics.h"
typedef struct PharaohCoverageAdvisorLive {
    const volatile int32_t *origin_x,*origin_y; /* 00E38DA8,00E38DA4 */
    const volatile int32_t *animation; /* 00F53F48 */
    volatile int32_t *left,*top,*width,*height; /* 00F53F0C,08,04,00 */
    const volatile int32_t *image_base; /* 00F5681C */
    const volatile int32_t *title_font,*normal_font,*small_font; /* 00F56FB4,8C,9C */
    volatile int32_t *text_width; /* 00E20778 */
    const volatile int32_t *service_counts; /* 0070573C, at least 227 entries */
    const volatile int32_t *coverage; /* 0078D5F0, seven entries */
    const volatile uint32_t *current_player; /* 00EAAC28 */
    const uint8_t *players; /* 00EA1870, stride 49D8 */
    const char *suffix; /* 0057C048 */
    char *scratch_text;
    PharaohGraphicsPrimitives *graphics;
    PharaohImageDrawContext *images;
    const PharaohPanelFrameNativeContext *panel;
    const PharaohUiTextLayoutContext *text;
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohBitmapTextCenteredNativeContext *number;
    const PharaohBitmapTextCatalogWrappedNativeContext *wrapped;
    const PharaohBitmapFont *(*font_by_id)(void *,int32_t);
    void *user;
    void (*update_entertainment)(void *,int32_t); /* 004E9890 */
    /* Binding must publish the clean culture metrics into live player fields. */
    void (*calculate_culture)(void *); /* 004550E0 */
} PharaohCoverageAdvisorLive;
void pharaoh_advisor_education_coverage_live(const PharaohCoverageAdvisorLive *c); /* 00528360 */
void pharaoh_advisor_entertainment_coverage_live(const PharaohCoverageAdvisorLive *c); /* 00528950 */
#endif
