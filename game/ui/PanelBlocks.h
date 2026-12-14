#pragma once
#include "rendering/ImageDraw.h"

typedef struct PanelOpeningFrame {
    int32_t image, x, y;
} PanelOpeningFrame;
_Static_assert(sizeof(PanelOpeningFrame) == 12, "native opening frame stride");

typedef struct PanelBlocksContext {
    const int32_t *animations; /* 0x00F53F10 */
    const int32_t *imageBase; /* 0x00F56494 */
    const PanelOpeningFrame *openingFrames; /* ten native rows 0x005F81E4 */
    int32_t *drawX; /* 0x00D3B5E0 */
    int32_t *drawY; /* 0x00D3B5DC */
    uint32_t *currentImage; /* 0x00D3B5C0 */
    ImageDrawContext *drawing;
} PanelBlocksContext;

/* Complete native00536DC0; opening frames preserve currentImage as native. */
void PanelBlocksDraw(const PanelBlocksContext *, int32_t kind,
    int32_t x, int32_t y, int32_t width, int32_t height, int32_t style);
