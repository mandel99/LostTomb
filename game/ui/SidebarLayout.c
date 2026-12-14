#include "ui/SidebarLayout.h"

enum {
    LogicalWidth640 = 640,
    LogicalWidth800 = 800,
    LogicalWidth1024 = 1024,
    SelectorOtherRightEdge640 = 478,
    SelectorOneRightEdge640 = 598,
    SelectorOtherRightEdge800 = 598,
    SelectorOneRightEdge800 = 718,
    SelectorOtherRightEdge1024 = 838,
    SelectorOneRightEdge1024 = 958
};

void SidebarInitPositions(
    uint32_t logicalScreenWidth,
    SidebarClipPositions *positions)
{
    if (logicalScreenWidth == LogicalWidth640) {
        positions->selectorOtherRightEdge =
            SelectorOtherRightEdge640;
        positions->selectorOneRightEdge =
            SelectorOneRightEdge640;
        return;
    }

    if (logicalScreenWidth == LogicalWidth800) {
        positions->selectorOtherRightEdge =
            SelectorOtherRightEdge800;
        positions->selectorOneRightEdge =
            SelectorOneRightEdge800;
        return;
    }

    if (logicalScreenWidth == LogicalWidth1024) {
        positions->selectorOtherRightEdge =
            SelectorOtherRightEdge1024;
        positions->selectorOneRightEdge =
            SelectorOneRightEdge1024;
    }
}
