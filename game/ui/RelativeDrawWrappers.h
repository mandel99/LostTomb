#pragma once
#include <stdint.h>
#include <stddef.h>
#include "ui/BitmapFont.h"
#include "runtime/TextLoading.h"
#include "ui/PanelBlocks.h"
#include "ui/SidebarBackground.h"
#include "rendering/CityRender.h"
#include "ui/MenuScreens.h"
#include "rendering/ImageDraw.h"

typedef struct RelativeDrawBindings {
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const BitmapFont *font;
    BitmapTextDrawState *drawState;
    TextSelection *selection;
    char *scratchText;
    const BitmapTextCenteredNativeContext *centered;
    const BitmapFont *(*selectFont)(int32_t fontId); /* adapter: native font table */
} RelativeDrawBindings;
typedef struct CityRedrawBindings {
    const SidebarBackgroundState *sidebar;
    const SidebarBackgroundOperations *sidebarOps;
    CityRenderContext *city;
    const uint8_t *redrawRequest; /* 0x00E38DCA */
    int32_t *overlayState; /* 0x00F53F30 */
    void (*redrawOverlay)(void); /* 0x005208F0 */
} CityRedrawBindings;
typedef struct LogoRedrawBindings {
    uint16_t *const *pixels;
    const uint32_t *width, *height;
    ImageDrawContext *drawing;
    const int32_t *image; /* 0x00F55C24 */
    const int32_t *x; /* 0x00E38DA8 */
    const int32_t *y; /* 0x00E38DA4 */
    int32_t *timer; /* 0x00F53F28 */
} LogoRedrawBindings;
typedef struct NetworkHintBindings {
    const int32_t *enabled; /* 0x00F53F68 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *fontId; /* 0x00F56F8C */
    const PanelBlocksContext *panel;
    const BitmapTextCenteredNativeContext *text;
    const uint8_t *label; /* 0x005F8F28 */
} NetworkHintBindings;

/* 0x004CD1F0 */
void BitmapDrawRelativeSelection(const RelativeDrawBindings *c,int32_t group,int32_t entry,const int16_t rect[2],int32_t fontId,uint16_t color,int32_t dx,int32_t dy);
/* 0x004CD340 */
void BitmapDrawRelativeYear(const RelativeDrawBindings *c,int32_t mode,int32_t year,const int16_t rect[2],int32_t fontId,uint16_t color,int32_t dx,int32_t dy);
/* 0x004CD390 */
void BitmapDrawRelativeText(const RelativeDrawBindings *c,const uint8_t *text,const int16_t rect[2],int32_t fontId,uint16_t color,int32_t dx,int32_t dy);
/* 0x004CD2E0 */
void BitmapDrawRelativeNumberCentered(const RelativeDrawBindings *c,int32_t value,char prefix,const char *suffix,const int16_t rect[3],int32_t fontId,uint16_t color,int32_t dx,int32_t dy);
/* 0x005208C0 */
void CityDrawWithOverlay(const CityRedrawBindings *c);
/* 0x00520B60 */
void LogoDrawAndResetTimer(const LogoRedrawBindings *c);
/* 0x00536620 */
void NetworkDrawHint(const NetworkHintBindings *c);
