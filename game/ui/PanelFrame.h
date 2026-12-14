#pragma once

#include <stdint.h>
#include "rendering/ImageDraw.h"

typedef struct PanelFrameOperations {
    void *userData;
    void (*drawSprite)(void *userData, int32_t image, int32_t x, int32_t y);
    int32_t panelImageBase;
    int32_t innerPanelImageBase;
} PanelFrameOperations;

/* Shared sprite-pattern cores. Native owners below also preserve globals. */
void PanelFrameDraw(const PanelFrameOperations *operations,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks);
void InnerPanelFrameDraw(
    const PanelFrameOperations *operations,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks);

typedef struct PanelFrameNativeContext {
    ImageDrawContext *drawing;
    const int32_t *imageBase;
    uint32_t *activeImage; /* 0x00D3B5C0 */
    int32_t *drawX; /* 0x00D3B5E0 */
    int32_t *drawY; /* 0x00D3B5DC */
} PanelFrameNativeContext;

/* Complete native 0x00536820/0x00536A30, with their shared image/glyph
   DWORD and scratch coordinates written before every real image draw. */
void PanelFrameDrawNative(const PanelFrameNativeContext *,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks);
void InnerPanelFrameDrawNative(const PanelFrameNativeContext *,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks);

/* Complete00536990 interior texture:10 columns, row step12, reset120. */
void PanelPatternFillNative(const PanelFrameNativeContext *,
    int32_t x,int32_t y,int32_t width,int32_t height);
