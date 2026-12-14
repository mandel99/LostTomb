#pragma once
#include "rendering/Minimap.h"

typedef struct MinimapImage {
    const uint8_t *const *imagePixels;
    const int32_t *imageCount;
    const uint8_t **sourceCursor;
    int32_t *drawX,*drawY;
    GraphicsPrimitives *target;
} MinimapImage;

/* Native0053F4A0 is a raw two-pixel copy, not the general SG3 draw path.
 * Source pixel pointers and target must already be loaded in native format. */
void MinimapDrawImage(MinimapImage *,int32_t image,int32_t x,int32_t y);
void MinimapBindImages(Minimap *,MinimapImage *);
