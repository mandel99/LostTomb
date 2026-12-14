#pragma once

#include <stdint.h>

/* The native callers pass the whole colour DWORD to 0x0040FA40. */
typedef void (*PrimitivePixelWriter)(void *userData, int32_t x,
    int32_t y, int32_t color);

typedef struct GraphicsPrimitives {
    int32_t displayWidth;                       /* 0x00E38D9C */
    int32_t screenHeight;                       /* 0x00E38D98 */
    /* The clip reset (0x005370D0) reads the screen size globals instead. */
    int32_t clipScreenWidth, clipScreenHeight; /* 0x00E38DB0/AC */
    int32_t clipX0, clipX1, clipY0, clipY1;  /* 0x00D3B55C/58/54/50 */
    int32_t lineError, lineEndX, lineEndY;  /* 0x00D3B4BC/C0/C4 */
    int32_t lineStartX, lineStartY, lineDx, lineDy; /* 0x00D3B4C8/CC/D0/D4 */
    int32_t lineXDirection, lineYDirection; /* 0x00D3B4D8/DC */
    int32_t dashBlinkFrame;                    /* 0x00E36C84 */
    int32_t dashStep, dashColor, dashBaseColor; /* 0x00D3B4E8/F0/F4 */
    uint16_t *rgb565Pixels;                     /* value of DWORD 0x00E92E18 */
    int32_t rgb565PitchBytes;                  /* 0x00E38D94 */
    PrimitivePixelWriter writePixel;     /* 0x0040FA40 */
    void *userData;
} GraphicsPrimitives;

/* Native sprite clip globals; widths are WORDs and clip sides BYTEs there. */
typedef struct SpriteClipState {
    int16_t imageWidth;            /* 0x00D3B5BE */
    int16_t imageHeight;           /* 0x00D3B5BC */
    int32_t drawX;                 /* 0x00D3B5E0 */
    int32_t drawY;                 /* 0x00D3B5DC */
    int32_t clipXMin;             /* 0x00D3B55C */
    int32_t clipXMax;             /* 0x00D3B558 */
    int32_t clipYMin;             /* 0x00D3B554 */
    int32_t clipYMax;             /* 0x00D3B550 */
    int32_t windowWidth;           /* 0x00E38D9C */
    uint8_t horizontalClip;        /* 0x00D3B531 */
    uint8_t verticalClip;          /* 0x00D3B530 */
    int32_t clippedLeft;           /* 0x00D3B54C */
    int32_t clippedTop;            /* 0x00D3B538 */
    int32_t clippedRight;          /* 0x00D3B548 */
    int32_t clippedBottom;         /* 0x00D3B534 */
    int32_t visibleWidth;          /* 0x00D3B544 */
    int32_t visibleHeight;         /* 0x00D3B5D4 */
    int32_t sourceRowSkip;        /* 0x00D3B540 */
    int32_t destinationRowSkip;   /* 0x00D3B53C */
} SpriteClipState;

enum {
    PrimitiveDashLength = 4,
    PrimitiveDashBlinkFrames = 20,
    PrimitiveDashBottomMargin = 32,
    PrimitiveColorBlack = 0,
    PrimitiveColorGrey = 0x8410,
    PrimitiveColorRed = 0xf800,
    PrimitiveColorWhite = 0xffff
};

void GraphicsDrawLineSetup(GraphicsPrimitives *,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void GraphicsDrawLineStep(GraphicsPrimitives *, int32_t walkY);
void GraphicsDrawPixelClipped(GraphicsPrimitives *,
    int32_t x, int32_t y, int32_t color);
void GraphicsDrawLine(GraphicsPrimitives *, int32_t x1,
    int32_t y1, int32_t x2, int32_t y2, int32_t color);
void GraphicsDrawRect(GraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t color);
void GraphicsDrawDashedRect(GraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height);
void GraphicsDashBlink(GraphicsPrimitives *);
void GraphicsDashStep(GraphicsPrimitives *);
void GraphicsDrawDashPixel(
    GraphicsPrimitives *, int32_t x, int32_t y);
void GraphicsDrawInsetRect(GraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height);
void GraphicsDrawRaisedRect(GraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height);
void GraphicsFillRect(GraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t color);
int32_t GraphicsPointInClip(const GraphicsPrimitives *,
    int32_t x, int32_t y);
void GraphicsSetPixelRaw(GraphicsPrimitives *,
    int32_t x, int32_t y, uint16_t color);
void GraphicsAndPixelRaw(GraphicsPrimitives *,
    int32_t x, int32_t y, uint16_t mask);
void GraphicsAndRect(GraphicsPrimitives *, int32_t x,
    int32_t y, int32_t width, int32_t height, uint16_t mask);
void GraphicsOrPixelRaw(GraphicsPrimitives *,
    int32_t x, int32_t y, uint16_t mask);
void GraphicsCopyPixelPairRaw(GraphicsPrimitives *,
    int32_t x, int32_t y, const uint16_t colors[2]);
void GraphicsSetPixelPairRaw(GraphicsPrimitives *,
    int32_t x, int32_t y, uint32_t colors);
void GraphicsBlitLPixelRaw(GraphicsPrimitives *,
    int32_t x, int32_t y, const uint16_t colors[2]);
void GraphicsResetClipRectangle(GraphicsPrimitives *);
uint32_t GraphicsReadPixelMasked(const uint8_t *pixels,
    int32_t pitchBytes, int32_t x, uint32_t y, uint32_t mask,
    uint32_t *scratchValue);
void GraphicsClipSpriteHorizontal(SpriteClipState *state);
void GraphicsClipSpriteVertical(SpriteClipState *state);
