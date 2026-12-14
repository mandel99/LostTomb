#pragma once

#include "rendering/ImageDraw.h"
#include "ui/PanelFrame.h"
#include "ui/ButtonLayout.h"

typedef struct ButtonBorderContext {
    ImageDrawContext *drawing;
    const int32_t *imageBase; /* 0x00F5698C */
    int32_t *tileX00d3b5e0; /* 0x00D3B5E0 */
    int32_t *tileY00d3b5dc; /* 0x00D3B5DC */
} ButtonBorderContext;

/* Complete native 0x00536C30. style has no effect in this executable. */
void ButtonBorderDraw(const ButtonBorderContext *,
    int32_t style, int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t flags);
/* Complete native 0x004D6050: draw a six-by-six panel at the origin. */
void UiLayoutClearHighlight(const PanelFrameNativeContext *);

typedef struct LayoutHighlightDrawing {
    PanelFrameNativeContext panel;
    ButtonBorderContext border;
} LayoutHighlightDrawing;

/* Binds actual C panel, border and image renderers. Drawing and all pointed
   state must outlive the highlight state. */
void UiLayoutBindHighlight(LayoutHighlightState *,
    LayoutHighlightDrawing *, ImageDrawContext *,
    const int32_t *panelImageBase, const int32_t *borderImageBase,
    uint32_t *currentImage, int32_t *tileX, int32_t *tileY);
