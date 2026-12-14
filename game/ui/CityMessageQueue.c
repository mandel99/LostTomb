#include "ui/CityMessageQueue.h"
#include "ui/WindowIds.h"
#include "core/StaticObjects.h"
#include "ui/WindowStateActions.h"
#include <stddef.h>

_Static_assert(sizeof(CityMessageMediaLayout) == 80 &&
    offsetof(CityMessageMediaLayout, mediaOffset) == 60 &&
    sizeof(MenuMessageRecord) == 48 &&
    offsetof(MenuMessageRecord, sequence) == 12,
    "native queued message layouts");

/* The 0x004C5BF0 dialog reads its layout row and the shown message itself. */
void CityMessageDialogShow(const CityMessageQueueContext *c,
    int32_t message,uint8_t templated)
{
    MessageDialogShow(c->dialog,message,0,templated);
}

void CityMessageQueueProcess(const CityMessageQueueContext *c)
{
    if (*c->windowId != WindowCity) return;
    if (*c->delay > 0) { --*c->delay; return; }
    uint32_t slot = 0;
    while (slot < 20 && c->queue[slot] == 0) ++slot;
    if (slot == 20) return;
    const int32_t sequence = c->queue[slot];
    c->queue[slot] = 0;
    if (sequence <= 0) return;
    uint32_t index = 0;
    /* Native exclusive end scans only the first999 records. */
    for (; index < 999; ++index) {
        if (c->messages[index].message == 0) return;
        if (c->messages[index].sequence == sequence) break;
    }
    if (index == 999) return;
    MenuMessageRecord *const event = &c->messages[index];
    *c->delay = 5;
    const int32_t message = event->message;
    CityMessageSetCategory((uint32_t)message, c->category);
    event->read = 1;
    const uint32_t first = event->first;
    *c->year = event->kind;
    const uint32_t month = event->source;
    const uint32_t second = event->second;
    *c->modalReset = 0;
    *c->shownIndex = (int32_t)index;
    *c->month = month;
    *c->first = first;
    *c->second = second;
    *c->currentMessage = message;
    TooltipInvalidate(*c->currentTick, c->tooltipId, c->tooltipTick);
    if (FileExistsWithMediaFallback(c->files,
            *c->strings + c->layouts[message].mediaOffset) == 0)
        /* Native passes6/7 to this verified RET-zero leaf. Its unused
           stack argument is outside the logical C interface. */
        (void)NativeReturnZero0047d350();
    else *c->showVideo = 1;
    *c->popup = 1;
    CityMessageDialogShow(c, *c->currentMessage,
        event->templateId >= 0);
    *c->popup = 0;
    *c->redraw = 1;
}
