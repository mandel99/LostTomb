#include "ui/TitleMenuBackground.h"

#include "ui/MenuScreens.h"

enum {
    TitleMenuBackgroundProgressValue = 100
};

void TitleMenuBackgroundDraw(
    const TitleMenuBackgroundContext *context,
    int32_t skipSurfaceClear)
{
    if (skipSurfaceClear == 0) {
        VideoClearDisplayBuffer(
            (uint16_t *)(void *)context->assetState->screenPixelBuffer,
            context->screenWidth, context->screenHeight);
    }

    context->operations->drawSprite(context->operations->userData,
        context->backgroundImage, context->imageX, context->imageY);
    context->assetState->loadingProgressPercent =
        TitleMenuBackgroundProgressValue;
}

int32_t TitleMenuRedrawWindowZero(
    TitleMenuRedrawState *state, int32_t forceRedraw)
{
    if (forceRedraw == 0 && *state->redrawRequested == 0) {
        return 0;
    }

    if (forceRedraw != 0) {
        *state->redrawRequested = 1;
    }

    TitleMenuBackgroundDraw(state->background, 0);
    *state->redrawRequested = 0;
    return 1;
}
