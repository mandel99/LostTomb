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
    const int32_t *origin_x, *origin_y; /* E38DA8, E38DA4 */
    const int32_t *panel_x, *panel_y; /* F53F0C, F53F08 */
    const int32_t *focused; /* 7056C8 */
    const int32_t *font_normal, *font_alt, *font_white, *font_selected, *font_title; /* F56F8C, F56F94, F56F9C, F56FA4, F56FB4 */
    const int32_t *icon_base; /* F571FC */
    int32_t *text_width; /* E20778, shared with text drawing */
    const int32_t *current_player; /* EAAC28 */
    const uint8_t *players; /* EA1870, stride 49D8 */
    const char *amount_suffix; /* 7027D4 */
    const char *number_suffix; /* 57C048 */
    const char *rate_suffix; /* 5E03EC */
    const char *money_suffix; /* 5F89CC */
    char *number_scratch; /* shared 256-byte formatter buffer */
    const int32_t *rate_values; /* 5D0320, 11 DWORDs */
    const int32_t *popup_right, *popup_left, *popup_side; /* F53F64, F53F60, F53F78 */
    const int32_t *popup_y, *submenu, *submenu_row, *submenu_count, *submenu_focus; /* 7056E8, 7056DC, 7056D0, 7056D8, 7056C4 */
    const int32_t *popup_labels, *submenu_labels; /* 5CF734, 5CF75C */
    const int32_t *submenu_arrow; /* F5690C */
    const int32_t *trade_resources; /* 705650, 16 entries */
    const int32_t *trade_object; /* 77591C */
    const PharaohEmpireObjectRecord *empire_objects; /* 77F748 */
    const int16_t *scenario_value; /* 7848D8 */
    const int32_t *editor_values[3]; /* D38360, D38364, D38368 */
    const uint8_t *editor_rects; /* 5C5E20, 3 records stride 1C */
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
