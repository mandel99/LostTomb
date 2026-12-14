#pragma once
#include <stdint.h>
#include <stddef.h>
#include "rendering/ImageDraw.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "ui/BuildingInfoDrawLive.h"
#include "ui/MenuScreens.h"

typedef struct StripDrawBindings {
    ImageDrawContext *drawing;
    int32_t *x; /* 0x00D3B5E0 */
    int32_t *y; /* 0x00D3B5DC */
    int32_t *image; /* 0x00D3B5C0 */
    const int32_t *base; /* 0x00F56844 */
} StripDrawBindings;
typedef struct SliderDrawBindings {
    ImageDrawContext *drawing;
    const int32_t *maximum,*value; /* 0x00D3B134, 0x00D3B130 */
    const int32_t *heightBlocks,*widthBlocks; /* 0x00D3B148, 0x00D3B14C */
    const int32_t *overrideEnabled,*overrideOffset; /* 0x00D3B12C, 0x00D3B128 */
    const int32_t *originX,*originY; /* 0x00D3B154, 0x00D3B150 */
    const int32_t *base; /* 0x00F56494 */
} SliderDrawBindings;
typedef struct DialogPanelBindings {
    const int32_t *originX,*originY; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *titleFont,*bodyFont; /* 0x00F56F84, 0x00F56F8C */
    const int32_t *selected; /* 0x007056C8 */
    const PanelFrameNativeContext *panel;
    const UiTextLayoutContext *text;
    const InfoLayoutDrawContext *layout;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
    const BitmapFont *(*font)(int32_t id);
    uint16_t *const *pixels;
    const uint32_t *width,*height;
} DialogPanelBindings;
/* 0x00536BA0 */
void UiDrawHorizontalStrip(const StripDrawBindings *c,int32_t x,int32_t y,int32_t count);
/* 0x004C72B0 */
void UiDrawSliderThumb(const SliderDrawBindings *c);
/* 0x005344C0 */
void UiDrawDialogHeader(const DialogPanelBindings *c,int32_t entry);
/* 0x00534540 */
void UiDrawMessage92(const DialogPanelBindings *c);
/* 0x005345A0 */
void UiDrawDialogOption(const DialogPanelBindings *c);
