/* Icon row click selection. */
#include "ui/IconRowPick.h"

#include <stddef.h>

#include "core/StaticObjects.h"
#include "runtime/MouseUpdate.h"

_Static_assert(sizeof(IconRowRecord) == 0x40 &&
    offsetof(IconRowRecord, iconCount) == 0x38, "native icon row record");

void IconRowPick(const IconRowPickState *s)
{
    const int32_t row = *s->selectedRow;
    const IconRowRecord *r;
    const int32_t *icons;

    if (*s->leftWentUp == 0 || row < 0 || row >= *s->rowCount) {
        return;
    }
    r = &s->rows[row];
    icons = &r->icons[0][0];
    for (int32_t i = 0; i < r->iconCount; ++i) {
        if (MouseInsideRect(*s->mouseX, *s->mouseY, icons[i * 3] + *s->originX,
                icons[i * 3 + 1] + *s->originY, 0x2c, 0x2c) != 0) {
            *s->picked = (uint8_t)(i + 1);
            (void)NativeReturnZero0047d350();
            *s->redrawRequested = 1;
            return;
        }
    }
}
