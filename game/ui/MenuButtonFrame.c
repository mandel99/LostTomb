#include "ui/MenuButtonFrame.h"

enum { ButtonFrameTileSize = 16, ButtonFrameSelectedOffset = 8 };

static int32_t TileCount(int32_t pixels)
{
    return pixels / ButtonFrameTileSize +
        (pixels % ButtonFrameTileSize != 0);
}

void MenuButtonFrameDraw(
    const MenuButtonFrameOperations *operations, int32_t baseImage,
    int32_t x, int32_t y, int32_t width, int32_t height, int32_t selected)
{
    int32_t columns;
    int32_t rows;
    int32_t rightCrop;
    int32_t bottomCrop;

    if (operations == NULL || operations->drawSprite == NULL ||
        width <= 0 || height <= 0) {
        return;
    }
    if (selected != 0) baseImage += ButtonFrameSelectedOffset;
    columns = TileCount(width);
    rows = TileCount(height);
    rightCrop = columns * ButtonFrameTileSize - width;
    bottomCrop = rows * ButtonFrameTileSize - height;

    for (int32_t row = 0; row < rows; ++row) {
        for (int32_t column = 0; column < columns; ++column) {
            int32_t image;
            int32_t imageX = x + column * ButtonFrameTileSize;
            int32_t imageY = y + row * ButtonFrameTileSize;

            if (row == 0) {
                if (column == 0) image = baseImage;
                else if (column < columns - 1) image = baseImage + 1;
                else {
                    image = baseImage + 2;
                    imageX -= rightCrop;
                }
            } else if (row < rows - 1) {
                if (column == 0) image = baseImage + 7;
                else if (column == columns - 1) {
                    image = baseImage + 3;
                    imageX -= rightCrop;
                } else {
                    continue;
                }
            } else {
                imageY -= bottomCrop;
                if (column == 0) image = baseImage + 6;
                else if (column < columns - 1) image = baseImage + 5;
                else {
                    image = baseImage + 4;
                    imageX -= rightCrop;
                }
            }
            operations->drawSprite(operations->userData, image,
                imageX, imageY);
        }
    }
}
