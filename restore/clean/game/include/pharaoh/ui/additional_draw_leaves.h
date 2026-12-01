#ifndef PHARAOH_UI_ADDITIONAL_DRAW_LEAVES_H
#define PHARAOH_UI_ADDITIONAL_DRAW_LEAVES_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/ui/bitmap_font.h"

typedef struct PharaohAdditionalBorderBindings {
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *flag; /* 0x007056C8 */
    const int32_t *redraw_count; /* 0x00F53F48 */
    const int32_t *x_a; /* 0x00EADD90 */
    const int32_t *y_a; /* 0x00EADD8C */
    const int32_t *x_b; /* 0x00F53F0C */
    const int32_t *y_b; /* 0x00F53F08 */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const PharaohInfoLayoutDrawContext *border;
} PharaohAdditionalBorderBindings;
typedef struct PharaohRaisedButtonBindings {
    int32_t *text_flag; /* 0x00E20778 */
    const int32_t *height; /* 0x00E38DAC */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *font_id; /* 0x00F56F8C */
    const PharaohBitmapFont *font;
    const PharaohUiTextLayoutContext *text;
    PharaohGraphicsPrimitives *graphics;
} PharaohRaisedButtonBindings;

/* 0x00516020 */
void pharaoh_info_draw_primary_border(const PharaohAdditionalBorderBindings *c);
/* 0x005292B0 */
void pharaoh_info_draw_secondary_border(const PharaohAdditionalBorderBindings *c);
/* 0x0052F850 */
void pharaoh_ui_draw_raised_language_button(const PharaohRaisedButtonBindings *c);
#endif
