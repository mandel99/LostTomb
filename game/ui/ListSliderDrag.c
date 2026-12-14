/* List scrollbar dragging. */
#include "ui/ListSliderDrag.h"

#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"

int32_t ListSliderDrag(const ListSliderDragState *s)
{
    int32_t offset;

    if (*s->itemCount < 0x0d || *s->leftDown == 0) {
        return 0;
    }
    if (*s->mouseX < *s->originX + 0x1d0 || *s->mouseX > *s->originX + 0x1f0 ||
            *s->mouseY < *s->originY + 0x91 || *s->mouseY > *s->originY + 300) {
        return 0;
    }
    offset = *s->mouseY - *s->originY - 0x91;
    if (offset > 0x82) {
        offset = 0x82;
    }
    *s->scroll = AdjustByPercentage(*s->itemCount - 0x0c,
        ScaleValueToPercent(offset, 0x82).value);
    *s->redrawRequested = 1;
    return 1;
}
