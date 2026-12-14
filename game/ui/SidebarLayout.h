#pragma once

#include <stdint.h>

typedef struct SidebarClipPositions {
    uint32_t selectorOtherRightEdge;
    uint32_t selectorOneRightEdge;
} SidebarClipPositions;

void SidebarInitPositions(
    uint32_t logicalScreenWidth,
    SidebarClipPositions *positions);
