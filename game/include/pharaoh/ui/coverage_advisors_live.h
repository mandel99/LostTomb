#ifndef PHARAOH_UI_COVERAGE_ADVISORS_LIVE_H
#define PHARAOH_UI_COVERAGE_ADVISORS_LIVE_H
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/ui/panel_frame.h"
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/population/culture_metrics.h"
typedef struct PharaohCoverageAdvisorLive {
    const volatile int32_t *origin_x; /* 0x00E38DA8 */
    const volatile int32_t *origin_y; /* 0x00E38DA4 */
    const volatile int32_t *animation; /* 0x00F53F48 */
    volatile int32_t *left; /* 0x00F53F0C */
    volatile int32_t *top; /* 0x00F53F08 */
    volatile int32_t *width; /* 0x00F53F04 */
    volatile int32_t *height; /* 0x00F53F00 */
    const volatile int32_t *image_base; /* 0x00F5681C */
    const volatile int32_t *title_font; /* 0x00F56FB4 */
    const volatile int32_t *normal_font; /* 0x00F56F8C */
    const volatile int32_t *small_font; /* 0x00F56F9C */
    volatile int32_t *text_width; /* 0x00E20778 */
    const volatile int32_t *service_counts; /* 0x0070573C, at least 227 entries */
    const volatile int32_t *coverage; /* 0x0078D5F0, seven entries */
    const volatile uint32_t *current_player; /* 0x00EAAC28 */
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const char *suffix; /* 0x0057C048 */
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
    void (*update_entertainment)(void *,int32_t); /* 0x004E9890 */
    /* Binding must publish the clean culture metrics into live player fields. */
    void (*calculate_culture)(void *); /* 0x004550E0 */
} PharaohCoverageAdvisorLive;
void pharaoh_advisor_education_coverage_live(const PharaohCoverageAdvisorLive *c); /* 0x00528360 */
void pharaoh_advisor_entertainment_coverage_live(const PharaohCoverageAdvisorLive *c); /* 0x00528950 */
#endif
