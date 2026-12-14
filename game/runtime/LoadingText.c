#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "runtime/LoadingText.h"
#include "core/TextLength.h"

enum {
    LoadingTextOuterXMargin = 26,
    LoadingTextOuterYMargin = 11,
    LoadingTextInnerXMargin = 25,
    LoadingTextInnerYMargin = 10,
    LoadingTextDesktopYAdjustment = 24,
    LoadingTextVerticalOffsetPercent = 50,
    LoadingTextPercentDivisor = 100,
    LoadingTextBackgroundColor = 0x00ffffff
};

/* 004cf7b0 draws the measured text over two nested native fill rectangles. */
void LoadingTextDraw(const char *text,
    const GraphicsStartupState *graphics,
    GraphicsPrimitives *primitives)
{
    const int32_t characterCount = TextLength(text);
    HDC deviceContext;
    SIZE textExtent;

    if (characterCount <= 0) {
        return;
    }

    deviceContext = GetDC(NULL);
    if (deviceContext == NULL) {
        return;
    }

    (void)GetTextExtentPointA(deviceContext, text, characterCount,
        &textExtent);

    const int32_t textCenterX =
        (graphics->screenWidth - textExtent.cx) / 2;
    const int32_t halfScreenY =
        (graphics->screenHeight - textExtent.cy) / 2;
    const int32_t verticalTextOffset =
        (halfScreenY * LoadingTextVerticalOffsetPercent) /
            LoadingTextPercentDivisor;
    int32_t textTop = halfScreenY + verticalTextOffset;
    const int32_t desktopTextX =
        (graphics->desktopWidth - textExtent.cx) / 2;
    const int32_t desktopTextY =
        (graphics->desktopHeight - textExtent.cy) / 2 +
            verticalTextOffset;

    if (graphics->desktopHeight != graphics->screenHeight) {
        textTop -= LoadingTextDesktopYAdjustment;
    }

    GraphicsFillRect(primitives,
        textCenterX - LoadingTextOuterXMargin,
        textTop - LoadingTextOuterYMargin,
        textExtent.cx + 2 * LoadingTextOuterXMargin,
        textExtent.cy + 2 * LoadingTextOuterYMargin, 0);
    GraphicsFillRect(primitives,
        textCenterX - LoadingTextInnerXMargin,
        textTop - LoadingTextInnerYMargin,
        textExtent.cx + 2 * LoadingTextInnerXMargin,
        textExtent.cy + 2 * LoadingTextInnerYMargin, 0xffff);
    (void)SetBkColor(deviceContext, LoadingTextBackgroundColor);
    (void)TextOutA(deviceContext, desktopTextX, desktopTextY,
        text, characterCount);
    (void)ReleaseDC(NULL, deviceContext);
}
