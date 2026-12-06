#ifndef PHARAOH_MENU_PANELS_LIVE_H
#define PHARAOH_MENU_PANELS_LIVE_H
#include "pharaoh/ui/panel_frame.h"
#include "pharaoh/ui/building_info_draw_live.h"
#include "pharaoh/ui/ui_text_layout.h"
#include "pharaoh/ui/label_text.h"
#include "pharaoh/ui/main_menu.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/rendering/image_draw.h"
_Static_assert(sizeof(PharaohEmpireCityRecord)==106,"city stride");
_Static_assert(offsetof(PharaohEmpireCityRecord,is_sea_trade)==0x58,"route kind offset");
typedef struct PharaohBurialGoodsPlayer {
    uint8_t reserved[0x297c];
    int32_t burial_resource;
    uint8_t tail[0x49d8-0x2980];
} PharaohBurialGoodsPlayer;
_Static_assert(offsetof(PharaohBurialGoodsPlayer,burial_resource)==0x297c,"burial resource offset");
_Static_assert(sizeof(PharaohBurialGoodsPlayer)==0x49d8,"player stride");
typedef struct PharaohLiveMenuRect {
    union { PharaohMenuRect bounds; int16_t rect[4]; };
    uint8_t reserved[20];
} PharaohLiveMenuRect;
_Static_assert(sizeof(PharaohLiveMenuRect)==28,"native button stride");
typedef struct PharaohLiveMenuPanels {
    const int32_t *origin_x,*origin_y; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *normal_font,*title_font; /* 0x00F56F8C, 0x00F56FB4 */
    const PharaohBitmapFont *normal_font_view,*title_font_view;
    const PharaohPanelFrameNativeContext *frame;
    const PharaohUiTextLayoutContext *text;
    const PharaohInfoLayoutDrawContext *layout;
    const PharaohBitmapTextCatalogWrappedNativeContext *wrapped;
} PharaohLiveMenuPanels;
typedef struct PharaohBurialGoodsPanel {
    PharaohLiveMenuPanels ui;
    const PharaohBurialGoodsPlayer *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *panel_x,*panel_y; /* 0x00F53F0C, 0x00F53F08 */
    const int32_t *resource_image_base; /* 0x00F571FC */
    PharaohImageDrawContext *drawing;
} PharaohBurialGoodsPanel;
typedef struct PharaohLiveMenuList {
    PharaohLiveMenuPanels ui;
    const int32_t *display_mode; /* 0x00E38E68 */
    const int32_t *focused,*selected; /* 0x007056C8, 0x006059FC */
    const int32_t *focused_font,*selected_font; /* 0x00F56FAC, 0x00F56FA4 */
    const PharaohLiveMenuRect *buttons; /* 0x005C4358, 43 records */
    const PharaohLabelRenderer *labels;
    const PharaohMenuRenderer *menu;
} PharaohLiveMenuList;
void MonumentsOverseerBurialGoodsDrawBackground(const PharaohBurialGoodsPanel *c); /* 0x00537940 */
void pharaoh_ui_menu_list_draw(const PharaohLiveMenuList *c); /* 0x00520D00 */
void pharaoh_ui_trade_route_panel_draw(const PharaohLiveMenuPanels *c,const PharaohEmpireCityRecord *cities,const int32_t *city_index); /* 0x00525B90; cities 0x0077DE00, index 0x00784F18 */
#endif
