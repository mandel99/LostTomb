#pragma once
#include "ui/PlayerSelection.h"
#include "ui/GenericButtonFocus.h"
#include "ui/MenuScreens.h"
#include "ui/BitmapFont.h"

typedef struct ProfileDrawLive {
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *focused; /* 0x007056C8 */
    const int32_t *fontNormal; /* 0x00F56F8C */
    const int32_t *fontAlt; /* 0x00F56F94 */
    const int32_t *fontWhite; /* 0x00F56F9C */
    const int32_t *fontTitle; /* 0x00F56FB4 */
    const int32_t *first; /* 0x00EADFC8 */
    const int32_t *count; /* 0x00EADFB0 */
    const int32_t *selected; /* 0x00EADFCC */
    const int32_t *const *offsets; /* 0x00EADFAC */
    const char *const *strings; /* 0x00EADFB8 */
    const uint8_t *rowButtons; /* 0x005F7F28: 12 records, stride 1C */
    const uint8_t *actionButtons; /* 0x005F8078: 4 records, stride 1C */
    const MenuRenderer *menu;
    void (*drawNameRect)(void *,const char *,const MenuRect *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD390 */
    void *userData;
    const uint8_t *redraw; /* 0x00E38DCA */
    uint8_t *uiRedraw; /* 0x00E38DC9 */
    uint16_t *const *screenPixels; /* 0x00E92E18 */
    const uint32_t *screenWidth; /* 0x00E38DB0 */
    const uint32_t *screenHeight; /* 0x00E38DAC */
    const int32_t *backgroundImage; /* 0x00F55C9C */
    const int32_t *scrollbarBase; /* 0x00F56494 */
    ImageDrawContext *image;
    const PanelFrameNativeContext *panel,*inner;
    ImageButtonRecord *imageButtons; /* 0x005F7EE0 */
    ImageButtonDrawState *buttonState;
    const BitmapTextCatalogCenteredNativeContext *catalog;
    const BitmapFont *(*resolveFont)(void *,int32_t);
} ProfileDrawLive;
void UiProfileRowsDrawLive(const ProfileDrawLive *); /* 00516720 */
void UiProfileScreenDrawLive(const ProfileDrawLive *); /* 00516630 */
