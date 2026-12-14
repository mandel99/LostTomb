#pragma once

#include "runtime/FileList.h"

#include <stdint.h>

/* Complete typed C translations of native 0x00402980, 0x004029D0 and
   0x00532830.  The selection projection below is the bounds/index portion
   of local native callback 0x00402A80; its text-input reset remains host-owned. */
int32_t LoadDialogScroll(int32_t direction, int32_t fileCount,
    int32_t *firstVisible, uint8_t *errorCountdown);
int32_t LoadDialogDragScrollbar(int32_t pressActive,
    int32_t mouseX, int32_t mouseY, int32_t originX, int32_t originY,
    int32_t fileCount, int32_t *firstVisible);
int32_t LoadDialogSelectVisible(const FileList *files,
    int32_t firstVisible, int32_t visibleRow);
int32_t FileDialogScrollThumb(int32_t alternateMode,
    int32_t fileCount, int32_t firstVisible, int32_t *x, int32_t *y);
