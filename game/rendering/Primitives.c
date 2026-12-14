#include "rendering/Primitives.h"

#include <stddef.h>
#include <string.h>

static int32_t AddCoordinate(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t SubtractCoordinate(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

/* Complete C translation of Pharaoh.exe 0x004CDAD0. */
void GraphicsClipSpriteHorizontal(SpriteClipState *state)
{
    const int32_t width = state->imageWidth;
    state->horizontalClip = 0;
    state->clippedLeft = 0;
    state->clippedRight = width;
    if (width < 1) {
        state->horizontalClip = 5;
        state->visibleWidth = 0;
    } else {
        if (state->drawX < state->clipXMin) {
            if (width + state->drawX <= state->clipXMin) {
                state->horizontalClip = 5;
                state->visibleWidth = 0;
                goto skips;
            }
            state->horizontalClip = 1;
            state->clippedLeft = state->clipXMin - state->drawX;
            state->drawX = state->clipXMin;
        } else if (state->clipXMax - width < state->drawX) {
            if (state->clipXMax <= state->drawX) {
                state->horizontalClip = 5;
                state->visibleWidth = 0;
                goto skips;
            }
            state->clippedRight = state->clipXMax - state->drawX;
            state->horizontalClip = 2;
        }
        state->visibleWidth = state->clippedRight - state->clippedLeft;
    }
skips:
    state->sourceRowSkip = (width - state->visibleWidth) * 2;
    state->destinationRowSkip =
        (state->windowWidth - state->visibleWidth) * 2;
}

/* Complete C translation of Pharaoh.exe 0x004CDB80. */
void GraphicsClipSpriteVertical(SpriteClipState *state)
{
    const int32_t originalY = state->drawY;
    int32_t clippedBottom = state->imageHeight;
    state->clippedBottom = clippedBottom;
    state->verticalClip = 0;
    state->clippedTop = 0;
    if (state->imageHeight < 1) goto invisible;
    if (state->drawY < state->clipYMin) {
        if (clippedBottom + state->drawY <= state->clipYMin)
            goto invisible;
        state->drawY = state->clipYMin;
        state->clippedTop = state->clipYMin - originalY;
        state->verticalClip = 3;
        clippedBottom = state->clipYMax - state->clipYMin +
            state->clippedTop;
        if (clippedBottom < state->clippedBottom)
            state->clippedBottom = clippedBottom;
    } else if (state->clipYMax - state->clippedBottom < state->drawY) {
        if (state->drawY >= state->clipYMax) goto invisible;
        state->verticalClip = 4;
        state->clippedBottom = state->clipYMax - state->drawY;
    }
    state->visibleHeight = state->clippedBottom - state->clippedTop;
    if (state->horizontalClip == 5) state->verticalClip = 5;
    return;
invisible:
    state->verticalClip = 5;
    state->visibleHeight = 0;
    if (state->horizontalClip == 5) state->verticalClip = 5;
}

void GraphicsDrawLineSetup(GraphicsPrimitives *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    int32_t startX = x1, startY = y1, endX = x2, endY = y2;
    c->lineYDirection = 1;
    c->lineXDirection = 1;
    c->lineDx = x1 > x2 ? SubtractCoordinate(x1, x2) : SubtractCoordinate(x2, x1);
    c->lineDy = y1 > y2 ? SubtractCoordinate(y1, y2) : SubtractCoordinate(y2, y1);
    if ((c->lineDy > c->lineDx && y1 > y2) ||
        (c->lineDy <= c->lineDx && x1 > x2)) {
        startX = x2; startY = y2; endX = x1; endY = y1;
    }
    c->lineStartY = startY; c->lineEndY = endY;
    c->lineStartX = startX; c->lineEndX = endX;
    if (endX < startX) c->lineXDirection = -1;
    if (endY < startY) c->lineYDirection = -1;
}

void GraphicsDrawLineStep(GraphicsPrimitives *c, int32_t walkY)
{
    int32_t add;
    if (walkY == 0) {
        add = c->lineDy;
        if (c->lineError >= 0) add = SubtractCoordinate(c->lineDy, c->lineDx);
    } else {
        add = c->lineDx;
        if (c->lineError >= 0) add = SubtractCoordinate(c->lineDx, c->lineDy);
    }
    c->lineError = AddCoordinate(c->lineError, AddCoordinate(add, add));
}

/* Complete C translation of Pharaoh.exe 0x004CD4E0. */
void GraphicsDrawPixelClipped(GraphicsPrimitives *c,
    int32_t x, int32_t y, int32_t color)
{
    if (x >= 0 && x < c->displayWidth &&
        y >= 0 && y < c->screenHeight)
        c->writePixel(c->userData, x, y, color);
}

void GraphicsDrawLine(GraphicsPrimitives *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t color)
{
    int32_t x, y;
    GraphicsDrawLineSetup(c, x1, y1, x2, y2);
    if (x1 == x2) {
        for (y = c->lineStartY; y <= c->lineEndY; y = AddCoordinate(y, 1))
            GraphicsDrawPixelClipped(c, x1, y, color);
        return;
    }
    if (y1 == y2) {
        for (x = c->lineStartX; x <= c->lineEndX; x = AddCoordinate(x, 1))
            GraphicsDrawPixelClipped(c, x, y1, color);
        return;
    }
    if (c->lineDx < c->lineDy) {
        c->lineError = SubtractCoordinate(AddCoordinate(c->lineDx, c->lineDx), c->lineDy);
        x = c->lineStartX;
        for (y = c->lineStartY; y <= c->lineEndY; y = AddCoordinate(y, 1)) {
            GraphicsDrawPixelClipped(c, x, y, color);
            GraphicsDrawLineStep(c, 1);
            c->lineDy = AddCoordinate(c->lineDy, -1);
            if (c->lineError >= 1) {
                c->lineDx = AddCoordinate(c->lineDx, -1);
                x = AddCoordinate(x, c->lineXDirection);
            }
        }
        return;
    }
    c->lineError = SubtractCoordinate(AddCoordinate(c->lineDy, c->lineDy), c->lineDx);
    y = c->lineStartY;
    for (x = c->lineStartX; x <= c->lineEndX; x = AddCoordinate(x, 1)) {
        GraphicsDrawPixelClipped(c, x, y, color);
        GraphicsDrawLineStep(c, 0);
        c->lineDx = AddCoordinate(c->lineDx, -1);
        if (c->lineError >= 1) {
            c->lineDy = AddCoordinate(c->lineDy, -1);
            y = AddCoordinate(y, c->lineYDirection);
        }
    }
}

static void ClampRect(const GraphicsPrimitives *c,
    int32_t *x, int32_t *y, int32_t *width, int32_t *height)
{
    if (*x <= 0) *x = 0;
    if (AddCoordinate(*x, *width) >= c->displayWidth)
        *width = SubtractCoordinate(c->displayWidth, *x);
    if (*y <= 0) *y = 0;
    if (AddCoordinate(*y, *height) >= c->screenHeight)
        *height = SubtractCoordinate(c->screenHeight, *y);
}

void GraphicsFillRect(GraphicsPrimitives *c, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t color)
{
    int32_t row, bottom;
    if (width <= 0 || height <= 0) return;
    ClampRect(c, &x, &y, &width, &height);
    bottom = AddCoordinate(y, height);
    for (row = y; row < bottom; row = AddCoordinate(row, 1))
        GraphicsDrawLine(c, x, row,
            AddCoordinate(AddCoordinate(x, width), -1), row, color);
}

void GraphicsDrawRect(GraphicsPrimitives *c, int32_t x,
    int32_t y, int32_t width, int32_t height, int32_t color)
{
    int32_t right, bottom;
    ClampRect(c, &x, &y, &width, &height);
    right = AddCoordinate(AddCoordinate(x, width), -1);
    bottom = AddCoordinate(AddCoordinate(y, height), -1);
    GraphicsDrawLine(c, x, y, right, y, color);
    GraphicsDrawLine(c, x, bottom, right, bottom, color);
    GraphicsDrawLine(c, x, y, x, bottom, color);
    GraphicsDrawLine(c, right, y, right, bottom, color);
}

static int32_t NextDashColor(int32_t color)
{
    if (color == PrimitiveColorRed) return PrimitiveColorBlack;
    return color != PrimitiveColorBlack ?
        PrimitiveColorRed : PrimitiveColorWhite;
}

void GraphicsDashBlink(GraphicsPrimitives *c)
{
    c->dashBlinkFrame = AddCoordinate(c->dashBlinkFrame, 1);
    if (c->dashBlinkFrame >= PrimitiveDashBlinkFrames) {
        c->dashBlinkFrame = 0;
        c->dashBaseColor = NextDashColor(c->dashBaseColor);
    }
}

void GraphicsDashStep(GraphicsPrimitives *c)
{
    c->dashStep = AddCoordinate(c->dashStep, 1);
    if (c->dashStep >= PrimitiveDashLength) {
        c->dashStep = 0;
        c->dashColor = NextDashColor(c->dashColor);
    }
}

int32_t GraphicsPointInClip(const GraphicsPrimitives *c,
    int32_t x, int32_t y)
{
    if (x < c->clipX0 || x > c->clipX1 || y < c->clipY0) return 0;
    return y <= c->clipY1;
}

/* Complete C translation of Pharaoh.exe 0x005370D0. */
void GraphicsResetClipRectangle(GraphicsPrimitives *c)
{
    c->clipX1 = c->clipScreenWidth;
    c->clipX0 = 0;
    c->clipY0 = 0;
    c->clipY1 = c->clipScreenHeight;
}

/* Complete C translation of Pharaoh.exe 0x0040FAA0. MOV AX preserves the
 * row product's upper word before the full-DWORD mask is applied. */
uint32_t GraphicsReadPixelMasked(const uint8_t *pixels,
    int32_t pitchBytes, int32_t x, uint32_t y, uint32_t mask,
    uint32_t *scratchValue)
{
    uint16_t pixel;
    const uint32_t row = y * (uint32_t)pitchBytes;
    uint32_t value;
    memcpy(&pixel, pixels + (uint32_t)x * 2u + row, sizeof(pixel));
    value = (row & UINT32_C(0xffff0000)) | pixel;
    *scratchValue = value & mask;
    return *scratchValue;
}

static uint16_t *RawPixel(GraphicsPrimitives *c, int32_t x, int32_t y)
{
    const uintptr_t address = (uintptr_t)c->rgb565Pixels +
        (uintptr_t)((uint32_t)x * 2u +
        (uint32_t)y * (uint32_t)c->rgb565PitchBytes);
    return (uint16_t *)(void *)address;
}

/* Complete C translation of Pharaoh.exe 0x0040FA40. */
void GraphicsSetPixelRaw(GraphicsPrimitives *c,
    int32_t x, int32_t y, uint16_t color)
{
    *RawPixel(c, x, y) = color;
}

/* Complete C translation of Pharaoh.exe 0x0040FA70. */
void GraphicsAndPixelRaw(GraphicsPrimitives *c,
    int32_t x, int32_t y, uint16_t mask)
{
    uint16_t *pixel = RawPixel(c, x, y);
    *pixel = (uint16_t)(*pixel & mask);
}

/* Complete C translation of Pharaoh.exe 0x004CDA40. */
void GraphicsAndRect(GraphicsPrimitives *c, int32_t x,
    int32_t y, int32_t width, int32_t height, uint16_t mask)
{
    int32_t bottom;
    int32_t right;

    if (width <= 0 || height <= 0) {
        return;
    }
    ClampRect(c, &x, &y, &width, &height);
    bottom = AddCoordinate(y, height);
    right = AddCoordinate(x, width);
    for (; y < bottom; y = AddCoordinate(y, 1)) {
        int32_t column;
        for (column = x; column < right; column = AddCoordinate(column, 1)) {
            GraphicsAndPixelRaw(c, column, y, mask);
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0040FAE0. */
void GraphicsOrPixelRaw(GraphicsPrimitives *c,
    int32_t x, int32_t y, uint16_t mask)
{
    uint16_t *pixel = RawPixel(c, x, y);
    *pixel = (uint16_t)(*pixel | mask);
}

/* Complete C translation of Pharaoh.exe 0x0040FBE0. */
void GraphicsCopyPixelPairRaw(GraphicsPrimitives *c,
    int32_t x, int32_t y, const uint16_t colors[2])
{
    memcpy(RawPixel(c, x, y), colors, sizeof(uint32_t));
}

/* Complete C translation of Pharaoh.exe 0x0040FC10. */
void GraphicsSetPixelPairRaw(GraphicsPrimitives *c,
    int32_t x, int32_t y, uint32_t colors)
{
    memcpy(RawPixel(c, x, y), &colors, sizeof(colors));
}

/* Complete C translation of Pharaoh.exe 0x00410F70. */
void GraphicsBlitLPixelRaw(GraphicsPrimitives *c,
    int32_t x, int32_t y, const uint16_t colors[2])
{
    uint16_t *destination = RawPixel(c, x, y);
    memcpy(destination, colors, sizeof(uint32_t));
    memcpy((uint8_t *)(void *)destination + c->rgb565PitchBytes,
        &colors[1], sizeof(uint16_t));
}

/* Complete C translation of Pharaoh.exe 0x0040FB10. */
void GraphicsDrawDashPixel(
    GraphicsPrimitives *c, int32_t x, int32_t y)
{
    if (x >= 0 && x < c->displayWidth && y >= 0 &&
        y < AddCoordinate(c->screenHeight, -PrimitiveDashBottomMargin)) {
        const uintptr_t address = (uintptr_t)c->rgb565Pixels +
            (uintptr_t)((uint32_t)x * 2u +
            (uint32_t)y * (uint32_t)c->rgb565PitchBytes);
        uint16_t *const pixel = (uint16_t *)(void *)address;
        *pixel = (uint16_t)c->dashColor;
    }
}

static void DrawDashIfInClip(GraphicsPrimitives *c,
    int32_t testX, int32_t x, int32_t y)
{
    if (GraphicsPointInClip(c, testX, y))
        GraphicsDrawDashPixel(c, x, y);
    GraphicsDashStep(c);
}

void GraphicsDrawDashedRect(GraphicsPrimitives *c,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t column, bottomColumn, row, xEnd, yEnd, bottom, rightTestX;
    c->dashStep = 0;
    xEnd = AddCoordinate(x, width);
    c->dashColor = c->dashBaseColor;
    for (column = x; column < xEnd; column = AddCoordinate(column, 1))
        DrawDashIfInClip(c, column, column, y);
    bottomColumn = x;
    bottom = AddCoordinate(AddCoordinate(y, height), -1);
    for (; bottomColumn < xEnd; bottomColumn = AddCoordinate(bottomColumn, 1))
        DrawDashIfInClip(c, bottomColumn, bottomColumn, bottom);
    yEnd = AddCoordinate(y, height);
    for (row = y; row < yEnd; row = AddCoordinate(row, 1))
        DrawDashIfInClip(c, x, x, row);
    rightTestX = AddCoordinate(AddCoordinate(width, bottomColumn), -1);
    for (row = y; row < yEnd; row = AddCoordinate(row, 1))
        DrawDashIfInClip(c, rightTestX, AddCoordinate(xEnd, -1), row);
}

static void DrawFrame(GraphicsPrimitives *c, int32_t x, int32_t y,
    int32_t width, int32_t height, int32_t topLeft, int32_t bottomRight)
{
    int32_t right, bottom;
    if (x < 1) x = 0;
    else if (AddCoordinate(x, width) >= c->displayWidth)
        width = SubtractCoordinate(c->displayWidth, x);
    if (y < 1) y = 0;
    else if (AddCoordinate(y, height) >= c->screenHeight)
        height = SubtractCoordinate(c->screenHeight, y);
    right = AddCoordinate(AddCoordinate(x, width), -1);
    GraphicsDrawLine(c, x, y, right, y, topLeft);
    bottom = AddCoordinate(AddCoordinate(y, height), -1);
    GraphicsDrawLine(c, right, y, right, bottom, bottomRight);
    GraphicsDrawLine(c, x, bottom, right, bottom, bottomRight);
    GraphicsDrawLine(c, x, y, x, bottom, topLeft);
}

void GraphicsDrawInsetRect(GraphicsPrimitives *c,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    DrawFrame(c, x, y, width, height,
        PrimitiveColorGrey, PrimitiveColorWhite);
}

void GraphicsDrawRaisedRect(GraphicsPrimitives *c,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    DrawFrame(c, x, y, width, height,
        PrimitiveColorWhite, PrimitiveColorGrey);
}
