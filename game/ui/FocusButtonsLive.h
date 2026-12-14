#pragma once
#include "ui/BuildingInfoDrawLive.h"
#include "ui/MainMenu.h"

typedef struct LiveTwoButtonFocus {
    const int32_t *focus; /* 0x007056C8 */
    int32_t *previousFocus; /* 0x005F825C */
    const int32_t *panelX; /* 0x00F53F0C */
    const int32_t *panelY; /* 0x00F53F08 */
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const InfoLayoutDrawContext *layout;
} LiveTwoButtonFocus;
void UiTwoButtonFocusRefresh(const LiveTwoButtonFocus *); /* 0x005271F0 */

typedef struct LiveActionPosition {
    int16_t x,y;
    uint8_t reserved[0x4c];
} LiveActionPosition;
_Static_assert(sizeof(LiveActionPosition)==0x50,"native position stride");

typedef struct LiveActionButtons {
    const uint8_t *enabledMask; /* 0x00D3B186 */
    const int32_t *selectedPosition; /* 0x00D3B124 */
    const LiveActionPosition *positions; /* 0x00E209BE, stride 0x50 */
    const int32_t *font; /* 0x00F56F8C */
    const int32_t *focus; /* 0x007056C8 */
    const MenuRect *rect1; /* 0x005E02C0 */
    const MenuRect *rect2; /* 0x005E02DC */
    const MenuRect *rect3; /* 0x005E02F8 */
    const MenuRenderer *renderer;
} LiveActionButtons;
void UiActionButtonsDraw(const LiveActionButtons *); /* 0x004C5CE0 */
