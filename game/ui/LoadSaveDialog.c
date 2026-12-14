#include "ui/LoadSaveDialog.h"
#include "walker/WalkerMotionIds.h"

enum { LoadRows = 12, AlternateRows = 15 };

int32_t LoadDialogScroll(int32_t direction, int32_t fileCount,
    int32_t *firstVisible, uint8_t *errorCountdown)
{
    if (fileCount <= LoadRows) return 0;
    if (direction == WalkerDirectionTop) {
        if (*firstVisible <= 0) return 0;
        --*firstVisible;
    } else {
        if (direction != WalkerDirectionTopRight || *firstVisible + LoadRows >= fileCount) {
            if (direction != WalkerDirectionTopRight) *errorCountdown = 0;
            return 0;
        }
        ++*firstVisible;
    }
    *errorCountdown = 0;
    return 1;
}

int32_t LoadDialogDragScrollbar(int32_t pressActive,
    int32_t mouseX, int32_t mouseY, int32_t originX, int32_t originY,
    int32_t fileCount, int32_t *firstVisible)
{
    int32_t position;
    int32_t percentage;
    if (fileCount < 13 || pressActive == 0 ||
        mouseX < originX + 0x1d0 || mouseX > originX + 0x1f0 ||
        mouseY < originY + 0x91 || mouseY > originY + 300) {
        return 0;
    }
    position = mouseY - originY - 0x91;
    if (position > 0x82) position = 0x82;
    percentage = position * 100 / 0x82;
    *firstVisible = (fileCount - LoadRows) * percentage / 100;
    return 1;
}

int32_t LoadDialogSelectVisible(const FileList *files,
    int32_t firstVisible, int32_t visibleRow)
{
    const int32_t index = firstVisible + visibleRow;
    return visibleRow >= 0 && visibleRow < LoadRows &&
        FileListName(files, index) != NULL ? index : -1;
}

int32_t FileDialogScrollThumb(int32_t alternateMode,
    int32_t fileCount, int32_t firstVisible, int32_t *x, int32_t *y)
{
    const int32_t rows = alternateMode != 0 ? AlternateRows : LoadRows;
    const int32_t range = alternateMode != 0 ? 0xa4 : 0x82;
    int32_t percentage;
    if (fileCount <= rows) return 0;
    if (firstVisible < 1) percentage = 0;
    else if (firstVisible + rows >= fileCount) percentage = 100;
    else percentage = firstVisible * 100 / (fileCount - rows);
    *x = alternateMode != 0 ? 0x11c : 0x1d8;
    *y = (alternateMode != 0 ? 0xf5 : 0x91) +
        range * percentage / 100;
    return 1;
}
