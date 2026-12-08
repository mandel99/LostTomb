#ifndef PHARAOH_SCENARIO_PANELS_LIVE_H
#define PHARAOH_SCENARIO_PANELS_LIVE_H
#include <stdint.h>
#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/ui/ui_text_layout.h"

typedef struct PharaohScenarioPanelDrawLive {
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    const int32_t *focus; /* 0x007056C8 */
    const int32_t *normal_font; /* 0x00F56F8C */
    const int32_t *title_font; /* 0x00F56FB4 */
    const int32_t *small_font; /* 0x00F56F84 */
    const int32_t *disabled_font;
    void *user;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
} PharaohScenarioPanelDrawLive;
typedef struct PharaohScenarioPermissionPanelLive {
    PharaohScenarioPanelDrawLive draw;
    uint16_t *allowed; /* 0x00784CE0, resource/building permission table */
    const int32_t *display_ids; /* 0x005CF594 */
    const uint8_t *window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    PharaohPopupWindowState *popup;
    PharaohGraphicsPrimitives *graphics;
    uint8_t (*prerequisite)(void *,int32_t); /* 0x00442870, AL */
} PharaohScenarioPermissionPanelLive;
void pharaoh_scenario_permission_panel_live(const PharaohScenarioPermissionPanelLive *); /*00532FE0*/

typedef struct PharaohTradePricePair {int32_t buy,sell;} PharaohTradePricePair;
typedef struct PharaohTradePricePanelLive {
    PharaohScenarioPanelDrawLive draw;
    const int32_t *display_ids; /* 0x005760C0, 33 dwords */
    const PharaohTradePricePair *prices; /* 0x005D2C48 */
    const int32_t *image_base; /* 0x00F571FC */
    const char *suffix; /* 0x0057C048 */
    void (*sprite)(void *,int32_t,int32_t,int32_t); /* 0x0053E590 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
    int32_t (*any_sells)(void *,int32_t); /* 0x00443A80 */
    int32_t (*any_buys)(void *,int32_t); /* 0x00443AD0 */
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*menu_border)(void *,int32_t,const int16_t *,int32_t,int32_t,int32_t); /* 0x004CD1A0 */
    void (*language_rect)(void *,int32_t,int32_t,const int16_t *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D6200 */
    const int16_t *finish_rect; /* 0x005C3D80 */
} PharaohTradePricePanelLive;
void pharaoh_scenario_trade_price_panel_live(const PharaohTradePricePanelLive *); /*00537CF0*/
#endif
