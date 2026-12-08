#ifndef PHARAOH_WINDOW_EXTENSIONS_LIVE_H
#define PHARAOH_WINDOW_EXTENSIONS_LIVE_H
#include "pharaoh/ui/panel_extensions.h"
#include "pharaoh/ui/image_button_input.h"
#include "pharaoh/ui/empire_window_draw.h"
#include "pharaoh/commerce/resource_supply.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/runtime/text_input_state.h"
typedef struct PharaohSidebarTooltipsLive {
    const int32_t *rows; /* 0x00EADD84 */
    const int32_t *x; /* 0x00EADD90 */
    const int32_t *y; /* 0x00EADD8C */
    const int32_t *available; /* 0x00EADCE8,15 DWORDs */
    const uint8_t *enabled; /* 0x006FDC60 */
    PharaohImageButtonRecord *const *buttons; /* 0x005F78F0 */
    /* Native trailing trigger immediately after each single-record list. */
    const int16_t *(*trailing_trigger)(const PharaohImageButtonRecord *);
    uint8_t *active; /* 0x00E38DC9 */
    uint8_t *hover; /* 0x00E38DC8 */
    const int32_t *cursor_x,*cursor_y;
    PharaohButtonHitState *hit;
    PharaohImageButtonInputState *input;
} PharaohSidebarTooltipsLive;
void pharaoh_sidebar_tooltips_live(const PharaohSidebarTooltipsLive *); /* 00515C60 */
typedef struct PharaohWindowExtensionsLive {
    const PharaohPanelExtensions *panel;
    PharaohGraphicsPrimitives *graphics;
    const PharaohResourceAvailabilityContext *availability;
    const int32_t *animation; /* 0x00F53F48 */
    int32_t *panel_x; /* 0x00F53F0C */
    int32_t *panel_y; /* 0x00F53F08 */
    int32_t *panel_width; /* 0x00F53F04 */
    int32_t *panel_height; /* 0x00F53F00 */
    const int32_t *resource_icon_base; /* 0x00F5681C */
    const PharaohEmpireWindowState *empire;
    const PharaohEmpireWindowOperations *empire_ops;
    void (*draw_empire_controls)(void); /* 0x0052E6F0 */
    void (*draw_empire_details)(void); /* 0x0052EC50 */
    PharaohTextInputState *text_input;
    PharaohBitmapTextDrawState *bitmap_text;
    const uint8_t *name; /* 0x00E38E74 */
    void (*draw_caret)(int32_t,int32_t,uint16_t); /* 0x00537140 */
} PharaohWindowExtensionsLive;
void pharaoh_ui_resource_availability_panel(const PharaohWindowExtensionsLive *); /* 00559E10 */
void pharaoh_ui_empire_trade_window(const PharaohWindowExtensionsLive *); /* 0052D4E0 */
void pharaoh_ui_name_entry_panel(const PharaohWindowExtensionsLive *); /* 00520B90 */
#endif
