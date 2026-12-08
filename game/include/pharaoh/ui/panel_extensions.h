#ifndef PHARAOH_UI_PANEL_EXTENSIONS_H
#define PHARAOH_UI_PANEL_EXTENSIONS_H
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/ui/city_pending_actions.h"
#include "pharaoh/ui/main_menu.h"
#include "pharaoh/commerce/empire_queries.h"

typedef struct PharaohPanelExtensions {
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohUiTextLayoutContext *text;
    const PharaohPanelFrameNativeContext *panel;
    const PharaohBitmapTextCenteredNativeContext *number_draw;
    const PharaohBitmapTextCatalogWrappedNativeContext *wrapped;
    const PharaohCityBuildPopupDrawContext *popup;
    const PharaohMenuRenderer *menu;
    PharaohImageDrawContext *image;
    const PharaohBitmapFont *(*resolve_font)(void *, int32_t);
    void *font_context;
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *panel_x; /* 0x00F53F0C */
    const int32_t *panel_y; /* 0x00F53F08 */
    const int32_t *focused; /* 0x007056C8 */
    const int32_t *font_normal; /* 0x00F56F8C */
    const int32_t *font_alt; /* 0x00F56F94 */
    const int32_t *font_white; /* 0x00F56F9C */
    const int32_t *font_selected; /* 0x00F56FA4 */
    const int32_t *font_title; /* 0x00F56FB4 */
    const int32_t *icon_base; /* 0x00F571FC */
    int32_t *text_width; /* 0x00E20778, shared with text drawing */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const char *amount_suffix; /* 0x007027D4 */
    const char *number_suffix; /* 0x0057C048 */
    const char *rate_suffix; /* 0x005E03EC */
    const char *money_suffix; /* 0x005F89CC */
    char *number_scratch; /* shared 256-byte formatter buffer */
    const int32_t *rate_values; /* 0x005D0320, 11 DWORDs */
    const int32_t *popup_right, *popup_left, *popup_side; /* 0x00F53F64, 0x00F53F60, 0x00F53F78 */
    const int32_t *popup_y, *submenu, *submenu_row, *submenu_count, *submenu_focus; /* 0x007056E8, 0x007056DC, 0x007056D0, 0x007056D8, 0x007056C4 */
    const int32_t *popup_labels, *submenu_labels; /* 0x005CF734, 0x005CF75C */
    const int32_t *submenu_arrow; /* 0x00F5690C */
    const int32_t *trade_resources; /* 0x00705650, 16 entries */
    const int32_t *trade_object; /* 0x0077591C */
    const PharaohEmpireObjectRecord *empire_objects; /* 0x0077F748 */
    const int16_t *scenario_value; /* 0x007848D8 */
    const int32_t *editor_values[3]; /* 0x00D38360, 0x00D38364, 0x00D38368 */
    const uint8_t *editor_rects; /* 0x005C5E20, 3 records stride 1C */
} PharaohPanelExtensions;
void pharaoh_ui_finance_amount_buttons(const PharaohPanelExtensions *); /* 005253C0 */
void pharaoh_ui_finance_amount_panel(const PharaohPanelExtensions *); /* 005250F0 */
void pharaoh_ui_finance_rates_panel(const PharaohPanelExtensions *); /* 00524E20 */
void pharaoh_ui_finance_value_panel(const PharaohPanelExtensions *); /* 005255A0 */
void pharaoh_ui_finance_gift_buttons(const PharaohPanelExtensions *); /* 00525720 */
void pharaoh_ui_build_menu_labels(const PharaohPanelExtensions *); /* 005208F0 */
void pharaoh_ui_empire_trade_resource_panel(const PharaohPanelExtensions *); /* 00534320 */
void pharaoh_ui_editor_signed_value_panel(const PharaohPanelExtensions *); /* 005305E0 */
void pharaoh_ui_editor_three_values_panel(const PharaohPanelExtensions *); /* 00530780 */
#endif
