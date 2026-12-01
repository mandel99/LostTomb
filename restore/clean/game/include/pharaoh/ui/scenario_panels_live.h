#ifndef PHARAOH_SCENARIO_PANELS_LIVE_H
#define PHARAOH_SCENARIO_PANELS_LIVE_H
#include <stdint.h>
#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/rendering/primitives.h"
#include "pharaoh/ui/ui_text_layout.h"

typedef struct PharaohScenarioPanelDrawLive {
    const int32_t *origin_x,*origin_y,*focus,*normal_font,*title_font,*small_font,*disabled_font;
    void *user;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t);
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t);
} PharaohScenarioPanelDrawLive;
typedef struct PharaohScenarioPermissionPanelLive {
    PharaohScenarioPanelDrawLive draw;
    uint16_t *allowed; /* 784CE0, resource/building permission table */
    const int32_t *display_ids; /* 5CF594 */
    const uint8_t *window;
    uint8_t *redraw;
    PharaohPopupWindowState *popup;
    PharaohGraphicsPrimitives *graphics;
    uint8_t (*prerequisite)(void *,int32_t); /* 00442870, AL */
} PharaohScenarioPermissionPanelLive;
void pharaoh_scenario_permission_panel_live(const PharaohScenarioPermissionPanelLive *); /*00532FE0*/

typedef struct PharaohTradePricePair {int32_t buy,sell;} PharaohTradePricePair;
typedef struct PharaohTradePricePanelLive {
    PharaohScenarioPanelDrawLive draw;
    const int32_t *display_ids; /* 5760C0, 33 dwords */
    const PharaohTradePricePair *prices; /* 5D2C48 */
    const int32_t *image_base;
    const char *suffix;
    void (*sprite)(void *,int32_t,int32_t,int32_t);
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
    int32_t (*any_sells)(void *,int32_t);
    int32_t (*any_buys)(void *,int32_t);
    void (*number_centered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t);
    void (*menu_border)(void *,int32_t,const int16_t *,int32_t,int32_t,int32_t);
    void (*language_rect)(void *,int32_t,int32_t,const int16_t *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
    const int16_t *finish_rect;
} PharaohTradePricePanelLive;
void pharaoh_scenario_trade_price_panel_live(const PharaohTradePricePanelLive *); /*00537CF0*/
#endif
