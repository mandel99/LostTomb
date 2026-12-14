#include "ui/PanelFrame.h"

void PanelFrameDraw(const PanelFrameOperations *operations,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks)
{
    int32_t verticalOffset = 0;
    int32_t verticalStep = 0;

    for (int32_t row = 0; row < heightBlocks; ++row) {
        int32_t columnOffset = 0;
        for (int32_t column = 0; column < widthBlocks; ++column) {
            int32_t image;
            if (row == 0) {
                if (column == 0) {
                    image = operations->panelImageBase;
                } else if (column < widthBlocks - 1) {
                    image = operations->panelImageBase + 1 + columnOffset;
                    ++columnOffset;
                } else {
                    image = operations->panelImageBase + 0x0b;
                }
                verticalStep = 0;
            } else if (row < heightBlocks - 1) {
                if (column == 0) {
                    image = operations->panelImageBase + 0x0c +
                        verticalOffset;
                } else if (column < widthBlocks - 1) {
                    image = operations->panelImageBase + columnOffset +
                        0x0d + verticalOffset;
                    ++columnOffset;
                } else {
                    image = operations->panelImageBase + 0x17 +
                        verticalOffset;
                }
                verticalStep = 0x0c;
            } else if (column == 0) {
                image = operations->panelImageBase + 0x84;
                verticalStep = 0;
            } else if (column < widthBlocks - 1) {
                image = operations->panelImageBase + 0x85 + columnOffset;
                ++columnOffset;
                verticalStep = 0;
            } else {
                image = operations->panelImageBase + 0x8f;
                verticalStep = 0;
            }

            operations->drawSprite(operations->userData, image,
                (int32_t)((uint32_t)x + (uint32_t)column * 16u),
                (int32_t)((uint32_t)y + (uint32_t)row * 16u));
            if (columnOffset > 9) columnOffset = 0;
        }
        verticalOffset += verticalStep;
        if (verticalOffset > 0x77) verticalOffset = 0;
    }
}

void InnerPanelFrameDraw(
    const PanelFrameOperations *operations,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks)
{
    int32_t verticalOffset = 0;
    int32_t verticalStep = 0;

    for (int32_t row = 0; row < heightBlocks; ++row) {
        int32_t columnOffset = 0;
        for (int32_t column = 0; column < widthBlocks; ++column) {
            int32_t image;
            if (row == 0) {
                if (column == 0) {
                    image = operations->innerPanelImageBase;
                } else if (column < widthBlocks - 1) {
                    image = operations->innerPanelImageBase + 1 +
                        columnOffset;
                    ++columnOffset;
                } else {
                    image = operations->innerPanelImageBase + 6;
                }
                verticalStep = 0;
            } else if (row < heightBlocks - 1) {
                if (column == 0) {
                    image = operations->innerPanelImageBase + 7 +
                        verticalOffset;
                } else if (column < widthBlocks - 1) {
                    image = operations->innerPanelImageBase + columnOffset +
                        8 + verticalOffset;
                    ++columnOffset;
                } else {
                    image = operations->innerPanelImageBase + 0x0d +
                        verticalOffset;
                }
                verticalStep = 7;
            } else if (column == 0) {
                image = operations->innerPanelImageBase + 0x2a;
                verticalStep = 0;
            } else if (column < widthBlocks - 1) {
                image = operations->innerPanelImageBase + 0x2b +
                    columnOffset;
                ++columnOffset;
                verticalStep = 0;
            } else {
                image = operations->innerPanelImageBase + 0x30;
                verticalStep = 0;
            }

            operations->drawSprite(operations->userData, image,
                (int32_t)((uint32_t)x + (uint32_t)column * 16u),
                (int32_t)((uint32_t)y + (uint32_t)row * 16u));
            if (columnOffset > 4) columnOffset = 0;
        }
        verticalOffset += verticalStep;
        if (verticalOffset > 0x22) verticalOffset = 0;
    }
}

static void NativeFrameImage(void *data, int32_t offset, int32_t x, int32_t y)
{
    const PanelFrameNativeContext *const context = data;
    *context->tileX00d3b5e0 = x;
    *context->tileY00d3b5dc = y;
    const int32_t image = (int32_t)((uint32_t)*context->imageBase +
        (uint32_t)offset);
    *context->currentImage00d3b5c0 = (uint32_t)image;
    (void)ImageDraw(context->drawing, image, x, y);
}

void PanelFrameDrawNative(const PanelFrameNativeContext *context,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks)
{
    /* Zero selects relative sprite offsets in the shared pattern core.
       The provider reads the actual live native image base on every tile. */
    const PanelFrameOperations offsets = {
        (void *)context, NativeFrameImage, 0, 0
    };
    PanelFrameDraw(&offsets, x, y, widthBlocks, heightBlocks);
}

void InnerPanelFrameDrawNative(const PanelFrameNativeContext *context,
    int32_t x, int32_t y, int32_t widthBlocks, int32_t heightBlocks)
{
    const PanelFrameOperations offsets = {
        (void *)context, NativeFrameImage, 0, 0
    };
    InnerPanelFrameDraw(&offsets, x, y, widthBlocks, heightBlocks);
}

/* Reused complete mixed Unit02446; no unaff_ESI is an API input. */
void PanelPatternFillNative(const PanelFrameNativeContext *c,
    int32_t x,int32_t y,int32_t width,int32_t height)
{
    uint32_t rowPhase=0,rowStep=0,py=(uint32_t)y;
    int32_t rows=height;
    if(rows<=0) return;
    do {
        uint32_t columnPhase=0,px=(uint32_t)x;
        int32_t columns=width;
        if(columns>0) {
            rowStep=12;
            do {
                NativeFrameImage((void *)c,(int32_t)(columnPhase+rowPhase+13u),
                    (int32_t)px,(int32_t)py);
                ++columnPhase;
                if(columnPhase>=10) columnPhase=0;
                px+=16u;
            } while(--columns!=0);
        }
        rowPhase+=rowStep;
        if(rowPhase>=120) rowPhase=0;
        py+=16u;
    } while(--rows!=0);
}
