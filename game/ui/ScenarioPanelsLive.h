#pragma once
#include <stdint.h>
#include "ui/WindowStateActions.h"
#include "rendering/Primitives.h"
#include "ui/UiTextLayout.h"

typedef struct ScenarioPanelDrawLive {
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *focus; /* 0x007056C8 */
    const int32_t *normalFont; /* 0x00F56F8C */
    const int32_t *titleFont; /* 0x00F56FB4 */
    const int32_t *smallFont; /* 0x00F56F84 */
    const int32_t *disabledFont;
    void *user;
    void (*panel)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x00536820 */
    void (*language)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D62F0 */
    void (*centered)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6250 */
} ScenarioPanelDrawLive;
typedef struct ScenarioPermissionPanelLiveState {
    ScenarioPanelDrawLive draw;
    uint16_t *allowed; /* 0x00784CE0, resource/building permission table */
    const int32_t *displayIds; /* 0x005CF594 */
    const uint8_t *window; /* 0x00E38DDA */
    uint8_t *redraw; /* 0x00E38DCA */
    PopupWindowState *popup;
    GraphicsPrimitives *graphics;
    uint8_t (*prerequisite)(void *,int32_t); /* 0x00442870, AL */
} ScenarioPermissionPanelLiveState;
void ScenarioPermissionPanelLive(const ScenarioPermissionPanelLiveState *); /*00532FE0*/

typedef struct TradePricePair {int32_t buy,sell;} TradePricePair;
typedef struct TradePricePanelLive {
    ScenarioPanelDrawLive draw;
    const int32_t *displayIds; /* 0x005760C0, 33 dwords */
    const TradePricePair *prices; /* 0x005D2C48 */
    const int32_t *imageBase; /* 0x00F571FC */
    const char *suffix; /* 0x0057C048 */
    void (*sprite)(void *,int32_t,int32_t,int32_t); /* 0x0053E590 */
    void (*border)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D63D0 */
    int32_t (*anySells)(void *,int32_t); /* 0x00443A80 */
    int32_t (*anyBuys)(void *,int32_t); /* 0x00443AD0 */
    void (*numberCentered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*menuBorder)(void *,int32_t,const int16_t *,int32_t,int32_t,int32_t); /* 0x004CD1A0 */
    void (*languageRect)(void *,int32_t,int32_t,const int16_t *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004D6200 */
    const int16_t *finishRect; /* 0x005C3D80 */
} TradePricePanelLive;
void ScenarioTradePricePanelLive(const TradePricePanelLive *); /*00537CF0*/
