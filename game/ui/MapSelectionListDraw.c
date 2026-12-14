/* Map selection list panel. */
#include "ui/MapSelectionListDraw.h"
#include "ui/MenuModeIds.h"

#include <stddef.h>

void MapSelectionListDraw(const MapSelectionListDrawContext *c,
    const MapSelectionListDrawOperations *o)
{
    const CustomMapSelectionState *s = c->state;
    const int32_t campaign = s->mapList == MapSelectionListCampaignMissions;
    const int32_t rows = campaign ? 0x0d : 0x0f;
    const int32_t yShift = campaign ? 0 : -0x20;

    o->innerPanel(o->userData, *c->originX + 0x0f, *c->originY + (campaign ? 0xfc : 0xdc) - 0x0f,
        0x10, rows + 1);
    for (int32_t row = 1; row <= rows; ++row) {
        const int32_t index = s->firstVisibleFile + row - 1;
        const char *name = MapSelectionEntryName(s, index);
        int32_t color;

        if (name == NULL) {
            continue;
        }
        color = *c->colorNormal;
        if (*c->focusRow == row || (*c->focusRow == 0 && index == s->selectedFile)) {
            color = *c->colorSelected;
        } else if (MapSelectionEntryKind(s, index) == 2) {
            color = *c->colorCampaign;
        }
        o->drawText(o->userData, name, *c->originX + 0x18,
            *c->originY + row * 0x10 + 0xec + yShift, color, 0);
    }
    if (!campaign) {
        return;
    }
    for (int32_t i = 0; i < 2; ++i) {
        static const int32_t texts[2] = { 0x26, 0x27 };
        const int32_t button = rows + i;
        /* Native 0x0041F220 fetches the button table again for each draw. */
        o->drawBorder(o->userData, 0,
            MapSelectionButtons(c->layout, s->mapList) + button,
            i == 0 || *c->focusRow == button + 1, 0, 0);
        o->drawCentered(o->userData, 0x126, texts[i],
            MapSelectionButtons(c->layout, s->mapList) + button,
            *c->font, 0, 4, 7);
    }
    if (s->files->count == 0) {
        o->drawWrapped(o->userData, 0x126, 0x28, *c->originX + 0x18, *c->originY + 0xfc,
            0xeb, *c->colorNormal, 0);
    }
    o->drawBorder(o->userData, 0, MapSelectionToggleButtons(c->layout),
        *c->toggleFocus != 0, 0x15e, 0x19a);
}
