#pragma once

#include <stdint.h>

#include "ui/PanelBlocks.h"

/* Native label strips draw 16-pixel blocks of the panel button group: the
   large strip opens through the ten frames of 0x005F81E4 (animation values
   5..14) and then grows one block per value from 15 on; the small strip
   grows from value 20 and uses the images 40 further on. */
typedef struct LabelRenderer {
    int32_t originX;                    /* 0x00E38DA8 */
    int32_t originY;                    /* 0x00E38DA4 */
    const int32_t *animations;           /* 0x00F53F10 */
    const PanelOpeningFrame *openingFrames; /* 0x005F81E4 */
    int32_t panelButtonImages;         /* 0x00F56494 */
    int32_t *drawX;                     /* 0x00D3B5E0 */
    int32_t *drawY;                     /* 0x00D3B5DC */
    int32_t *currentImage;              /* 0x00D3B5C0 */
    void (*drawNumber)(void *, int32_t, int32_t, const char *, int32_t,
        int32_t, int32_t, int32_t);      /* 0x004CCE00 */
    void (*drawLanguage)(void *, int32_t, int32_t, int32_t, int32_t,
        int32_t, int32_t, int32_t, int32_t); /* 0x004D62F0 */
    void (*drawImage)(void *, int32_t, int32_t, int32_t); /* 0x0053E590, receiver 0x00F55BB0 */
    void *userData;
} LabelRenderer;

/* The opening frames of the native table 0x005F81E4. */
extern const PanelOpeningFrame labelOpeningFrames[10];

int32_t LabelAnimationClick(int32_t *animations, int32_t style);
void TextDrawNumberRect(const LabelRenderer *renderer,
    int32_t value, int32_t prefix, const char *postfix, const int16_t rect[4],
    int32_t font, int32_t color, int32_t dx, int32_t dy);
void TextDrawLanguageRect(const LabelRenderer *renderer,
    int32_t group, int32_t index, const int16_t rect[4], int32_t font,
    int32_t color, int32_t dx, int32_t dy, int32_t offsetX,
    int32_t offsetY);
/* Native animated label strip 0x00537000. */
void LabelDrawAnimated(const LabelRenderer *renderer,
    int32_t id, int32_t x, int32_t y, int32_t widthBlocks,
    int32_t force, int32_t type);
/* Native large animated label strip 0x00536710. */
void LargeLabelDrawAnimated(const LabelRenderer *renderer,
    int32_t id, int32_t x, int32_t y, int32_t widthBlocks, int32_t type);
